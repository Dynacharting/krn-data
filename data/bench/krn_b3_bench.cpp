// krn_b3_bench — B3 (ENC-1778; chart fill SPEC D-y, §2.5): fill latency, end to
// end through a running `krn_fill`, cold and warm, under the D13 caps.
//
//   krn_b3_bench --fill HOST:PORT --symbol S --lo NS --hi NS --tree JSON [--tree JSON …]
//                --name NAME [--native-port P] [--host-data-dir DIR]
//                [--cold-iters N] [--warm-iters N] [--warmup-iters N] [--csv PATH]
//
// BENCH ONLY. A client of krn_fill's wire (FillServer.hpp) and nothing else: it
// names no node type, field or chart. A CELL is one region [lo, hi] (event-time
// ns, inclusive) and the trees a view asks for it; several `--tree`s are sent
// together on one connection, as a view sends them (an OHLC view is four), and
// the cell's latency is from the first request written to the LAST region-end
// read. krn_fill answers one evaluation at a time (SPEC §2.4 item 3), so a
// four-tree view waits for four evaluations in turn: that is what a chart sees.
//
// MEASURED PER RUN: total latency, time to the first `region-records` frame,
// records received (which must equal every RegionEnd.count, the lossless check),
// not-ingested sub-ranges, bytes on the wire, and a hash of every frame. The hash
// must be the same on every run of a cell (the fill is deterministic: SPEC D-o),
// else a finding. A region-error is a finding.
//
// THE CLOCK. This client reads a steady clock to time the reply. That is the
// measurement, outside the fill path; krn_fill itself reads none (D-f).
//
// CACHE STATE (D13, as B1 and the SQL baseline): warm = untimed warm-up runs,
// then timed runs. Cold = before EVERY timed run ClickHouse's caches are dropped
// and the OS page cache of every file of the tables the planner reads (trades and
// book_events, listed afresh each run so a merge cannot hide a part) is evicted
// (posix_fadvise DONTNEED) and READ BACK: a cold run with any page still
// resident after eviction is a finding, not a number. The VIEW starts cold: in a
// several-tree cell the first evaluation reads cold storage and the later ones
// read what it paged in, which is what a chart opening cold sees. krn_fill keeps
// no cache (D-q), so cold and warm differ in the storage path only.
//
// THE GATE (D-y): "seconds, not minutes". A cell whose p99, cold or warm, is
// --gate-ms (default 60000) or more is a finding, after its numbers are printed.
//
// CAPS (D13): read back before anything runs, as krn_sql_baseline: a cap of 0,
// a server cap that is only the ratio-derived default, or a per-query cap a
// client can raise or zero, is a finding, and nothing is timed.
//
// p50 / p99 are nearest-rank over the timed runs. With fewer than 100 runs p99
// is the slowest run; the output says n.
//
// Exit: 0 ran, 1 a finding, 2 could not run.

#include "krn/data/Schema.hpp"

#include <clickhouse/client.h>

#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <rapidjson/document.h>

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace net = boost::asio;
namespace beast = boost::beast;
namespace websocket = boost::beast::websocket;

struct Finding : std::runtime_error { using std::runtime_error::runtime_error; };
struct CouldNotRun : std::runtime_error { using std::runtime_error::runtime_error; };

using Clock = std::chrono::steady_clock;

constexpr int kRan = 0;
constexpr int kFinding = 1;
constexpr int kCouldNotRun = 2;

template <typename T>
T parseNum(const std::string& what, const std::string& s) {
  T v{};
  auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
  if (ec != std::errc{} || p != s.data() + s.size() || s.empty())
    throw CouldNotRun(what + ": not a number: " + s);
  return v;
}

struct Args {
  std::string              name;
  std::string              fillHost = "127.0.0.1";
  std::string              fillPort;
  std::string              symbol;
  std::int64_t             lo = 0, hi = 0;
  bool                     haveLo = false, haveHi = false;
  std::vector<std::string> trees;
  std::string              host = "127.0.0.1";
  int                      nativePort = 9000;
  std::string              database{krn::data::kL1Database};
  std::string              hostDataDir;
  std::string              serverDataDir = "/var/lib/clickhouse/";
  int                      coldIters = 3;
  int                      warmIters = 5;
  int                      warmupIters = 1;
  double                   gateMs = 60000;
  std::string              csv;
};

void usage() {
  std::cerr
      << "usage: krn_b3_bench --fill HOST:PORT --name NAME --symbol S --lo NS --hi NS\n"
         "                    --tree JSON [--tree JSON ...]\n"
         "  --native-port <p>      ClickHouse native port for the caps and cache drops\n"
         "                         (default 9000 + STACK_PORT_OFFSET)\n"
         "  --host-data-dir <p>    host path bind-mounted at /var/lib/clickhouse; REQUIRED for cold\n"
         "  --cold-iters <n>       timed cold runs (default 3; 0 skips cold)\n"
         "  --warm-iters <n>       timed warm runs (default 5; 0 skips warm)\n"
         "  --warmup-iters <n>     untimed runs before the warm runs (default 1)\n"
         "  --gate-ms <ms>         D-y: a p99 at or above this is a finding (default 60000)\n"
         "  --csv <path>           append one line per timed run\n";
}

Args parseArgs(int argc, char** argv) {
  Args a;
  if (const char* o = std::getenv("STACK_PORT_OFFSET"); o && *o)
    a.nativePort += parseNum<int>("STACK_PORT_OFFSET", o);
  for (int i = 1; i < argc; ++i) {
    const std::string f = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) throw CouldNotRun(f + " needs a value");
      return argv[++i];
    };
    if (f == "--name") a.name = next();
    else if (f == "--fill") {
      const std::string v = next();
      const auto c = v.rfind(':');
      if (c == std::string::npos) throw CouldNotRun("--fill wants HOST:PORT");
      a.fillHost = v.substr(0, c);
      a.fillPort = v.substr(c + 1);
    } else if (f == "--symbol") a.symbol = next();
    else if (f == "--lo") { a.lo = parseNum<std::int64_t>(f, next()); a.haveLo = true; }
    else if (f == "--hi") { a.hi = parseNum<std::int64_t>(f, next()); a.haveHi = true; }
    else if (f == "--tree") a.trees.push_back(next());
    else if (f == "--native-port") a.nativePort = parseNum<int>(f, next());
    else if (f == "--host-data-dir") a.hostDataDir = next();
    else if (f == "--cold-iters") a.coldIters = parseNum<int>(f, next());
    else if (f == "--warm-iters") a.warmIters = parseNum<int>(f, next());
    else if (f == "--warmup-iters") a.warmupIters = parseNum<int>(f, next());
    else if (f == "--gate-ms") a.gateMs = parseNum<double>(f, next());
    else if (f == "--csv") a.csv = next();
    else { usage(); throw CouldNotRun("unknown argument " + f); }
  }
  if (a.name.empty() || a.fillPort.empty() || a.symbol.empty() || !a.haveLo || !a.haveHi ||
      a.trees.empty()) {
    usage();
    throw CouldNotRun("--name, --fill, --symbol, --lo, --hi and at least one --tree are required");
  }
  if (a.lo > a.hi) throw CouldNotRun("--lo is after --hi");
  if (a.coldIters < 0 || a.warmIters < 0 || a.warmupIters < 0)
    throw CouldNotRun("iteration counts are >= 0");
  if (a.coldIters > 0 && a.hostDataDir.empty())
    throw CouldNotRun("cold runs need --host-data-dir: without it nothing is evicted, and a "
                      "'cold' number would be a warm one under another name");
  for (const auto& t : a.trees) {
    rapidjson::Document d;
    d.Parse(t.c_str());
    if (d.HasParseError() || !d.IsObject()) throw CouldNotRun("--tree is not a JSON object: " + t);
  }
  return a;
}

// ---------------------------------------------------------------------------
// ClickHouse: the D13 caps (as krn_sql_baseline), the cache drops, eviction.
// ---------------------------------------------------------------------------
std::vector<std::string> selectStrings(clickhouse::Client& c, const std::string& sql) {
  std::vector<std::string> out;
  c.Select(sql, [&](const clickhouse::Block& b) {
    if (!b.GetRowCount()) return;
    auto col = b[0]->As<clickhouse::ColumnString>();
    if (!col) throw CouldNotRun("expected a String column from: " + sql);
    for (std::size_t r = 0; r < b.GetRowCount(); ++r) out.emplace_back(col->At(r));
  });
  return out;
}

std::string selectOne(clickhouse::Client& c, const std::string& sql) {
  auto v = selectStrings(c, sql);
  if (v.size() != 1) throw CouldNotRun("expected one row from: " + sql);
  return v[0];
}

void requireCaps(clickhouse::Client& ctl) {
  const auto serverMem = std::stoull(selectOne(
      ctl, "SELECT value FROM system.server_settings WHERE name = 'max_server_memory_usage'"));
  const auto queryMem = std::stoull(selectOne(
      ctl, "SELECT value FROM system.settings WHERE name = 'max_memory_usage'"));
  const double ratio = std::stod(selectOne(
      ctl, "SELECT value FROM system.server_settings WHERE name = 'max_server_memory_usage_to_ram_ratio'"));
  const double ram = std::stod(selectOne(
      ctl, "SELECT toString(value) FROM system.asynchronous_metrics WHERE metric = 'OSMemoryTotal'"));
  const double derived = ratio * ram;
  std::cout << "caps (read back): max_server_memory_usage=" << serverMem
            << " max_memory_usage=" << queryMem << " (ratio-derived server default "
            << static_cast<unsigned long long>(derived) << ")\n";
  if (serverMem == 0 || queryMem == 0)
    throw Finding("a ClickHouse memory cap is 0 (unlimited); SPEC D13 refuses the run");
  if (static_cast<double>(serverMem) >= 0.99 * derived)
    throw Finding("max_server_memory_usage is the ratio-derived default: no server cap is "
                  "configured; SPEC D13 refuses the run");
  const std::vector<std::pair<std::string, std::string>> probes = {
      {"a raise above the cap", std::to_string(queryMem * 2)},
      {"0 (unlimited)", "0"},
  };
  for (const auto& [what, v] : probes) {
    constexpr int kSettingConstraintViolation = 452;
    bool refused = false;
    try {
      selectStrings(ctl, "SELECT toString(1) SETTINGS max_memory_usage = " + v);
    } catch (const clickhouse::ServerException& e) {
      if (e.GetCode() != kSettingConstraintViolation)
        throw CouldNotRun("the max_memory_usage = " + v + " probe failed with server error " +
                          std::to_string(e.GetCode()) + ", not 452: " + e.what());
      refused = true;
    }
    std::cout << "  max_memory_usage = " << v << " (" << what << "): "
              << (refused ? "refused — binding" : "ACCEPTED") << "\n";
    if (!refused)
      throw Finding("max_memory_usage is not binding: a client setting it to " + v + " (" + what +
                    ") was accepted (SPEC D13)");
  }
}

const std::vector<std::string> kDropStatements = {
    "SYSTEM DROP MARK CACHE",
    "SYSTEM DROP UNCOMPRESSED CACHE",
    "SYSTEM DROP QUERY CACHE",
    "SYSTEM DROP MMAP CACHE",
};

std::vector<std::string> probeDrops(clickhouse::Client& c) {
  std::vector<std::string> ok;
  for (const auto& s : kDropStatements) {
    try { c.Execute(s); ok.push_back(s); }
    catch (const std::exception& e) {
      std::cout << "  [refused] " << s << " — " << std::string(e.what()).substr(0, 120) << "\n";
    }
  }
  std::cout << "cache-drop statements accepted: " << ok.size() << " of " << kDropStatements.size()
            << "\n";
  return ok;
}

struct Residency { std::uint64_t files = 0, pages = 0, resident = 0; };

Residency residency(const std::vector<std::filesystem::path>& files) {
  Residency r;
  const long pg = sysconf(_SC_PAGESIZE);
  for (const auto& f : files) {
    const int fd = ::open(f.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) throw CouldNotRun("cannot open " + f.string() + ": " + std::strerror(errno));
    struct stat st{};
    ::fstat(fd, &st);
    ++r.files;
    if (st.st_size > 0) {
      void* m = ::mmap(nullptr, static_cast<size_t>(st.st_size), PROT_READ, MAP_SHARED, fd, 0);
      if (m == MAP_FAILED) { ::close(fd); throw CouldNotRun("mmap " + f.string()); }
      const std::size_t n = static_cast<std::size_t>((st.st_size + pg - 1) / pg);
      std::vector<unsigned char> vec(n);
      if (::mincore(m, static_cast<size_t>(st.st_size), vec.data()) != 0) {
        ::munmap(m, static_cast<size_t>(st.st_size));
        ::close(fd);
        throw CouldNotRun("mincore " + f.string());
      }
      r.pages += n;
      for (auto v : vec) r.resident += (v & 1u);
      ::munmap(m, static_cast<size_t>(st.st_size));
    }
    ::close(fd);
  }
  return r;
}

void evict(const std::vector<std::filesystem::path>& files) {
  for (const auto& f : files) {
    const int fd = ::open(f.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) throw CouldNotRun("cannot open " + f.string() + ": " + std::strerror(errno));
    const int rc = ::posix_fadvise(fd, 0, 0, POSIX_FADV_DONTNEED);
    ::close(fd);
    if (rc != 0) throw CouldNotRun("posix_fadvise " + f.string() + ": " + std::strerror(rc));
  }
}

// Every file of the tables the planner selects from (L1Planner: trades, or
// book_events when a declared source is MBO). Both, so a cold run is cold
// whichever the tree reads.
std::vector<std::filesystem::path> tableFiles(clickhouse::Client& ctl, const Args& a) {
  const auto paths = selectStrings(
      ctl, "SELECT arrayJoin(data_paths) FROM system.tables WHERE database = '" + a.database +
               "' AND name IN ('trades', 'book_events', 'ingest_windows')");
  if (paths.empty()) throw CouldNotRun("no data_paths for " + a.database + " trades/book_events");
  std::vector<std::filesystem::path> out;
  for (const auto& p : paths) {
    if (p.rfind(a.serverDataDir, 0) != 0)
      throw CouldNotRun("data path " + p + " is not under " + a.serverDataDir);
    const auto host = std::filesystem::path(a.hostDataDir) / p.substr(a.serverDataDir.size());
    if (!std::filesystem::is_directory(host))
      throw CouldNotRun("host data path " + host.string() + " does not exist");
    for (const auto& e : std::filesystem::recursive_directory_iterator(host))
      if (e.is_regular_file()) out.push_back(e.path());
  }
  if (out.empty()) throw CouldNotRun("no files under the L1 tables' data paths");
  return out;
}

// ---------------------------------------------------------------------------
// The krn_fill client: one connection per run, every tree's request written,
// then frames read until each request has its region-end.
// ---------------------------------------------------------------------------
std::string requestFrame(const Args& a, std::size_t i) {
  return R"({"type":"region-request","reqId":"b3-)" + std::to_string(i) + R"(","symbol":")" +
         a.symbol + R"(","tree":)" + a.trees[i] +
         R"(,"ranges":[{"key":"time","lo":{"int64Value":")" + std::to_string(a.lo) +
         R"("},"hi":{"int64Value":")" + std::to_string(a.hi) + R"("}}]})";
}

constexpr std::uint64_t kFnvBasis = 1469598103934665603ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;

struct Run {
  double        totalMs = 0;
  double        firstRecordsMs = -1;
  std::uint64_t records = 0;
  std::uint64_t notIngested = 0;
  std::uint64_t bytes = 0;
  std::uint64_t frames = 0;
  std::uint64_t hash = kFnvBasis;
};

std::uint64_t asU64(const rapidjson::Value& v) {
  if (v.IsUint64()) return v.GetUint64();
  if (v.IsString()) return parseNum<std::uint64_t>("count", v.GetString());
  throw Finding("RegionEnd.count is neither a number nor a decimal string");
}

Run runOnce(const Args& a) {
  net::io_context ioc;
  websocket::stream<net::ip::tcp::socket> ws(ioc);
  net::ip::tcp::resolver res(ioc);
  try {
    net::connect(ws.next_layer(), res.resolve(a.fillHost, a.fillPort));
    ws.handshake(a.fillHost, "/");
  } catch (const std::exception& e) {
    throw CouldNotRun("cannot reach krn_fill at " + a.fillHost + ":" + a.fillPort + ": " + e.what());
  }
  ws.read_message_max(0);
  ws.text(true);

  Run r;
  std::map<std::string, std::uint64_t> received;   // reqId -> records so far
  std::size_t ended = 0;
  const auto t0 = Clock::now();
  for (std::size_t i = 0; i < a.trees.size(); ++i) ws.write(net::buffer(requestFrame(a, i)));
  while (ended < a.trees.size()) {
    beast::flat_buffer b;
    ws.read(b);
    const std::string text = beast::buffers_to_string(b.data());
    ++r.frames;
    r.bytes += text.size();
    for (unsigned char c : text) r.hash = (r.hash ^ c) * kFnvPrime;
    rapidjson::Document d;
    d.Parse(text.c_str());
    if (d.HasParseError() || !d.IsObject() || !d.HasMember("type") || !d["type"].IsString())
      throw Finding("a frame from krn_fill is not a typed JSON object");
    const std::string type = d["type"].GetString();
    if (type == "region-error") {
      throw Finding("region-error: " + text.substr(0, 400));
    } else if (type == "region") {
      continue;
    } else if (type == "region-records") {
      if (r.firstRecordsMs < 0)
        r.firstRecordsMs =
            std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
      if (!d.HasMember("reqId") || !d["reqId"].IsString() || !d.HasMember("records") ||
          !d["records"].IsArray())
        throw Finding("a region-records frame without reqId or records");
      if (std::string(d["reqId"].GetString()) != "b3-" + std::to_string(ended))
        throw Finding("region-records out of order: expected b3-" + std::to_string(ended));
      received[d["reqId"].GetString()] += d["records"].Size();
      r.records += d["records"].Size();
    } else if (type == "region-end") {
      if (!d.HasMember("end") || !d["end"].IsObject()) throw Finding("region-end without end");
      const auto& end = d["end"];
      // protojson omits a zero count.
      const std::uint64_t count = end.HasMember("count") ? asU64(end["count"]) : 0;
      // Replies never interleave on one connection and requests are served
      // in order (FillServer.hpp), so this end closes request number `ended`;
      // its own reqId must say so.
      const std::string id = "b3-" + std::to_string(ended);
      if (!end.HasMember("reqId") || !end["reqId"].IsString() || id != end["reqId"].GetString())
        throw Finding("region-end out of order: expected " + id);
      if (received[id] != count)
        throw Finding("lossless check: " + id + " received " + std::to_string(received[id]) +
                      " records, RegionEnd.count " + std::to_string(count));
      if (end.HasMember("notIngested") && end["notIngested"].IsArray())
        r.notIngested += end["notIngested"].Size();
      ++ended;
    } else {
      throw Finding("unexpected frame type " + type);
    }
  }
  r.totalMs = std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
  beast::error_code ec;
  ws.close(websocket::close_code::normal, ec);
  return r;
}

double nearestRank(std::vector<double> v, double p) {
  std::sort(v.begin(), v.end());
  const auto n = v.size();
  auto k = static_cast<std::size_t>(std::ceil(p / 100.0 * static_cast<double>(n)));
  if (k < 1) k = 1;
  return v[k - 1];
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const Args a = parseArgs(argc, argv);
    clickhouse::ClientOptions o;
    o.SetHost(a.host)
        .SetPort(static_cast<std::uint16_t>(a.nativePort))
        .SetUser("default")
        .SetPingBeforeQuery(false)
        .SetDefaultDatabase(a.database);
    std::unique_ptr<clickhouse::Client> ctl;
    try {
      ctl = std::make_unique<clickhouse::Client>(o);
    } catch (const std::exception& e) {
      throw CouldNotRun("cannot reach ClickHouse at " + a.host + ":" +
                        std::to_string(a.nativePort) + ": " + e.what());
    }
    requireCaps(*ctl);  // a Finding: nothing is timed without the caps

    std::vector<std::string> drops;
    if (a.coldIters > 0) drops = probeDrops(*ctl);

    std::cout << "cell " << a.name << ": " << a.symbol << " [" << a.lo << ", " << a.hi << "], "
              << a.trees.size() << " tree(s) on one connection\n";
    std::ofstream csv;
    if (!a.csv.empty()) {
      const bool fresh = !std::filesystem::exists(a.csv);
      csv.open(a.csv, std::ios::app);
      if (!csv) throw CouldNotRun("cannot open " + a.csv);
      if (fresh)
        csv << "cell,cache,iter,total_ms,first_records_ms,records,not_ingested,frames,bytes\n";
    }

    bool haveHash = false;
    std::uint64_t hash0 = 0;
    auto check = [&](const Run& r, const char* what) {
      if (!haveHash) { hash0 = r.hash; haveHash = true; }
      else if (r.hash != hash0)
        throw Finding(std::string(what) + " run's frames differ from the first run's: the fill "
                      "is not deterministic");
    };

    std::map<std::string, std::vector<double>> totals, firsts;
    Run last;
    for (const std::string cache : {"cold", "warm"}) {
      const bool cold = cache == "cold";
      const int iters = cold ? a.coldIters : a.warmIters;
      if (iters == 0) continue;
      if (!cold)
        for (int i = 0; i < a.warmupIters; ++i) check(runOnce(a), "a warm-up");
      for (int i = 0; i < iters; ++i) {
        std::string resid;
        if (cold) {
          for (const auto& s : drops) ctl->Execute(s);
          const auto files = tableFiles(*ctl, a);
          evict(files);
          const auto rs = residency(files);
          if (rs.resident > 0)
            throw Finding("cold run not cold: " + std::to_string(rs.resident) + " of " +
                          std::to_string(rs.pages) + " pages still resident after eviction");
          resid = " resident " + std::to_string(rs.resident) + "/" + std::to_string(rs.pages);
        }
        const Run r = runOnce(a);
        check(r, cache.c_str());
        totals[cache].push_back(r.totalMs);
        if (r.firstRecordsMs >= 0) firsts[cache].push_back(r.firstRecordsMs);
        last = r;
        // hash: FNV-1a over every frame's text in order, so two krn_fill
        // builds can be compared byte for byte (ENC-1897).
        std::printf("  %s %d: %.1f ms (first records %.1f ms) records=%llu notIngested=%llu "
                    "frames=%llu bytes=%llu hash=%016llx%s\n",
                    cache.c_str(), i + 1, r.totalMs, r.firstRecordsMs,
                    (unsigned long long)r.records, (unsigned long long)r.notIngested,
                    (unsigned long long)r.frames, (unsigned long long)r.bytes,
                    (unsigned long long)r.hash, resid.c_str());
        std::fflush(stdout);
        if (csv)
          csv << a.name << "," << cache << "," << (i + 1) << "," << r.totalMs << ","
              << r.firstRecordsMs << "," << r.records << "," << r.notIngested << "," << r.frames
              << "," << r.bytes << "\n";
      }
    }
    if (last.records == 0)
      throw Finding("nothing came back: a vacuous region measures nothing");
    std::string over;
    for (const auto& [cache, v] : totals) {
      const double p99 = nearestRank(v, 99);
      std::printf("RESULT %s %s n=%zu p50=%.1f ms p99=%.1f ms first-records p50=%.1f ms "
                  "records=%llu notIngested=%llu bytes=%llu\n",
                  a.name.c_str(), cache.c_str(), v.size(), nearestRank(v, 50), p99,
                  firsts[cache].empty() ? -1.0 : nearestRank(firsts[cache], 50),
                  (unsigned long long)last.records, (unsigned long long)last.notIngested,
                  (unsigned long long)last.bytes);
      if (p99 >= a.gateMs) over += " " + cache + " p99 " + std::to_string(p99 / 1000.0) + " s;";
    }
    if (!over.empty())
      throw Finding("D-y gate: " + a.name + " takes minutes, not seconds (gate " +
                    std::to_string(a.gateMs / 1000.0) + " s):" + over);
    std::printf("GATE %s: seconds, not minutes (every p99 under %.0f s)\n", a.name.c_str(),
                a.gateMs / 1000.0);
    return kRan;
  } catch (const Finding& e) {
    std::cout << "FINDING: " << e.what() << "\n";
    return kFinding;
  } catch (const CouldNotRun& e) {
    std::cerr << "krn_b3_bench: could not run: " << e.what() << "\n";
    return kCouldNotRun;
  } catch (const std::exception& e) {
    std::cerr << "krn_b3_bench: could not run: " << e.what() << "\n";
    return kCouldNotRun;
  }
}
