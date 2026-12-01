// krn_sql_baseline — the SQL baseline for B2 (ENC-1751): B2's graph written as
// ClickHouse window functions, timed over the native protocol.
//
// Design: encultured-workspace specs/2026-12-01-chart-fill/SPEC.md §2 D-d;
//         krn specs/2026-10-14-krn-data-layer/SPEC.md D1, D2, D13.
//
// BENCH ONLY. This executable and the .sql files under data/bench/sql_baseline/
// measure what the D1 rule (ClickHouse selects, krn computes) costs in speed. They
// are not a code path: no library target links this file, nothing under data/src
// or data/include names the .sql files, and nothing it produces feeds a chart. A
// deviation from krn's values is evidence FOR D1, not a defect to reconcile.
//
// WHAT IS TIMED: one query, from `Client::Select` being called to the last block
// having been consumed (every value of every column folded into a per-column hash,
// nothing kept). The server's sort, window evaluation and the native transport are
// all inside it; connection setup is not (one persistent connection, as B1). The
// time to the first non-empty block is recorded beside it. Rows/s is input trades
// rows / that time, the same rows B2 drives through krn.
//
// CORRECTNESS, untimed, before any timing:
//   - the D13 caps are READ BACK from the server and must be in force:
//     max_server_memory_usage configured (below the ratio x RAM default the server
//     reports when it has none), max_memory_usage non-zero and BINDING (a client
//     raising it, and a client setting it to 0 = unlimited, must both be refused
//     with SETTING_CONSTRAINT_VIOLATION). Otherwise exit 1 and run nothing.
//   - a reference pass: the column names and types are checked (ts_ns Int64, the
//     rest Float64), the row count must equal a plain count() of the day, and each
//     column's hash is recorded. `--dump-dir` writes the reference columns as raw
//     little-endian files for compare_sql_krn.py.
//   - every timed run must reproduce the reference hashes, or exit 1: a fast run
//     that delivered different values cannot post a number.
//
// CACHE STATE (D13), as B1: warm = untimed warm-up runs then timed runs; cold =
// before EVERY timed run ClickHouse's caches are dropped and the OS page cache of
// every krn.trades data file is evicted (posix_fadvise DONTNEED) and READ BACK
// with mincore() as zero resident pages, or the run aborts.
//
// Exit: 0 ran, 1 a finding (a cap not in force, values changed between runs, a
// cold run that was not cold, a row-count mismatch), 2 could not run.

#include "krn/data/Schema.hpp"

#include <clickhouse/client.h>

#include <fcntl.h>
#include <sched.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

constexpr int kRan = 0;
constexpr int kFinding = 1;
constexpr int kCouldNotRun = 2;

struct Finding : std::runtime_error { using std::runtime_error::runtime_error; };
struct CouldNotRun : std::runtime_error { using std::runtime_error::runtime_error; };

using Clock = std::chrono::steady_clock;

struct Args {
  std::string host = "127.0.0.1";
  int nativePort = 0;
  std::string database{krn::data::kL1Database};
  std::string sqlFile;
  std::string day;          // YYYY-MM-DD
  std::string symbol = "NVDA";
  std::string label;
  std::vector<std::string> caches{"cold", "warm"};
  int warmIters = 7;
  int coldIters = 5;
  int warmupIters = 1;
  std::string hostDataDir;
  std::string serverDataDir = "/var/lib/clickhouse/";
  std::string dumpDir;
  std::string csvOut;
};

int parseInt(const std::string& flag, const std::string& v) {
  std::size_t pos = 0;
  long n = 0;
  try { n = std::stol(v, &pos); } catch (...) { pos = 0; }
  if (pos != v.size() || n < 0 || n > 1000000)
    throw CouldNotRun(flag + " needs a non-negative integer (got '" + v + "')");
  return static_cast<int>(n);
}

std::vector<std::string> splitList(const std::string& s) {
  std::vector<std::string> out;
  std::stringstream ss(s);
  std::string tok;
  while (std::getline(ss, tok, ',')) if (!tok.empty()) out.push_back(tok);
  return out;
}

void usage() {
  std::cout <<
      "usage: krn_sql_baseline --sql <file.sql> --day YYYY-MM-DD [options]\n"
      "  --symbol <s>           the symbol the day's count() is taken for (default NVDA)\n"
      "  --label <s>            names the row (default: the .sql file's stem)\n"
      "  --native-port <p>      default 9000 + STACK_PORT_OFFSET\n"
      "  --caches <..>          cold,warm (default both)\n"
      "  --cold-iters <n>       timed cold runs (default 5)\n"
      "  --warm-iters <n>       timed warm runs (default 7)\n"
      "  --warmup-iters <n>     untimed runs before the warm runs (default 1)\n"
      "  --host-data-dir <p>    host path bind-mounted at /var/lib/clickhouse; REQUIRED for cold\n"
      "  --dump-dir <d>         write the reference pass's columns to <d> (untimed)\n"
      "  --csv <file>           append every timed run as a CSV row\n"
      "exit: 0 ran, 1 a finding, 2 could not run\n";
}

Args parseArgs(int argc, char** argv) {
  Args a;
  int offset = 0;
  if (const char* o = std::getenv("STACK_PORT_OFFSET"); o && *o) offset = parseInt("STACK_PORT_OFFSET", o);
  a.nativePort = 9000 + offset;
  for (int i = 1; i < argc; ++i) {
    const std::string f = argv[i];
    auto next = [&]() -> std::string {
      if (i + 1 >= argc) throw CouldNotRun(f + " needs a value");
      return argv[++i];
    };
    if (f == "--sql") a.sqlFile = next();
    else if (f == "--day") a.day = next();
    else if (f == "--symbol") a.symbol = next();
    else if (f == "--label") a.label = next();
    else if (f == "--native-port") a.nativePort = parseInt(f, next());
    else if (f == "--caches") a.caches = splitList(next());
    else if (f == "--cold-iters") a.coldIters = parseInt(f, next());
    else if (f == "--warm-iters") a.warmIters = parseInt(f, next());
    else if (f == "--warmup-iters") a.warmupIters = parseInt(f, next());
    else if (f == "--host-data-dir") a.hostDataDir = next();
    else if (f == "--dump-dir") a.dumpDir = next();
    else if (f == "--csv") a.csvOut = next();
    else if (f == "-h" || f == "--help") { usage(); std::exit(kRan); }
    else throw CouldNotRun("unknown flag " + f + " (see --help)");
  }
  if (a.sqlFile.empty()) throw CouldNotRun("--sql is required");
  if (!std::regex_match(a.day, std::regex(R"(\d{4}-\d{2}-\d{2})")))
    throw CouldNotRun("--day needs YYYY-MM-DD (got '" + a.day + "')");
  if (!std::regex_match(a.symbol, std::regex(R"([A-Za-z0-9._-]+)")))
    throw CouldNotRun("--symbol: unexpected characters");
  for (const auto& c : a.caches)
    if (c != "cold" && c != "warm") throw CouldNotRun("unknown cache state " + c);
  if (a.caches.empty()) throw CouldNotRun("no cache state: nothing would be timed");
  for (const auto& c : a.caches) {
    const int n = c == "cold" ? a.coldIters : a.warmIters;
    if (n < 3) throw CouldNotRun("--" + c + "-iters must be at least 3 (p10–p90 of fewer is noise)");
  }
  if (std::find(a.caches.begin(), a.caches.end(), "cold") != a.caches.end() && a.hostDataDir.empty())
    throw CouldNotRun("cold runs need --host-data-dir: without it nothing is evicted, and a "
                      "'cold' number would be a warm one under another name");
  if (a.label.empty()) a.label = std::filesystem::path(a.sqlFile).stem().string();
  return a;
}

std::string loadSql(const Args& a) {
  std::ifstream f(a.sqlFile);
  if (!f) throw CouldNotRun("cannot read " + a.sqlFile);
  std::stringstream ss;
  ss << f.rdbuf();
  std::string sql = ss.str();
  const std::string ph = "{day:Date}";
  const std::string val = "toDate('" + a.day + "')";
  std::size_t n = 0;
  for (std::size_t p = sql.find(ph); p != std::string::npos; p = sql.find(ph, p + val.size())) {
    sql.replace(p, ph.size(), val);
    ++n;
  }
  if (n == 0) throw CouldNotRun(a.sqlFile + " has no {day:Date} placeholder: it would not select one day");
  return sql;
}

clickhouse::ClientOptions nativeOptions(const Args& a) {
  clickhouse::ClientOptions o;
  o.SetHost(a.host)
      .SetPort(static_cast<std::uint16_t>(a.nativePort))
      .SetUser("default")
      .SetCompressionMethod(clickhouse::CompressionMethod::None)
      .SetPingBeforeQuery(false)
      .SetDefaultDatabase(a.database);
  return o;
}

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

// ---------------------------------------------------------------------------
// D13: the caps, read back, and proven binding. Throws Finding if not in force.
// ---------------------------------------------------------------------------
void requireCaps(clickhouse::Client& ctl) {
  const auto serverMem = std::stoull(selectOne(
      ctl, "SELECT value FROM system.server_settings WHERE name = 'max_server_memory_usage'"));
  const auto queryMem = std::stoull(selectOne(
      ctl, "SELECT value FROM system.settings WHERE name = 'max_memory_usage'"));
  // server_settings reports the EFFECTIVE server cap: an unconfigured server shows
  // max_server_memory_usage_to_ram_ratio x RAM (0.9 by default), never 0. So "is
  // there a server cap" means "is it below what the ratio alone would give".
  const double ratio = std::stod(selectOne(
      ctl, "SELECT value FROM system.server_settings WHERE name = 'max_server_memory_usage_to_ram_ratio'"));
  const double ram = std::stod(selectOne(
      ctl, "SELECT toString(value) FROM system.asynchronous_metrics WHERE metric = 'OSMemoryTotal'"));
  const double derived = ratio * ram;
  std::cout << "caps (read back): max_server_memory_usage=" << serverMem
            << " max_memory_usage=" << queryMem << " (ratio-derived server default "
            << static_cast<unsigned long long>(derived) << " = " << ratio << " x OSMemoryTotal "
            << static_cast<unsigned long long>(ram) << ")\n";
  if (serverMem == 0 || queryMem == 0)
    throw Finding("a ClickHouse memory cap is 0 (unlimited); SPEC D13 refuses the run. "
                  "Use a server from `tools/stack.sh up clickhouse` (doctor shows the caps)");
  if (static_cast<double>(serverMem) >= 0.99 * derived)
    throw Finding("max_server_memory_usage is the ratio-derived default (" +
                  std::to_string(serverMem) + " ~ " + std::to_string(ratio) +
                  " x RAM), i.e. no server cap is configured; SPEC D13 refuses the run. "
                  "Use a server from `tools/stack.sh up clickhouse` (doctor shows the caps)");
  // A cap a client can lift is not a cap. Both evasions must be refused.
  const std::vector<std::pair<std::string, std::string>> probes = {
      {"a raise above the cap", std::to_string(queryMem * 2)},
      {"0 (unlimited)", "0"},
  };
  for (const auto& [what, v] : probes) {
    // Only SETTING_CONSTRAINT_VIOLATION (452) counts as "refused by the cap"; any
    // other server error means the probe proved nothing.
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
                    ") was accepted, so the per-query cap is not in force (SPEC D13)");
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
  std::cout << "cache-drop statements accepted: " << ok.size() << " of " << kDropStatements.size() << "\n";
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
        ::munmap(m, static_cast<size_t>(st.st_size)); ::close(fd);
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

std::vector<std::filesystem::path> tableFiles(clickhouse::Client& ctl, const Args& a) {
  const auto paths = selectStrings(
      ctl, "SELECT arrayJoin(data_paths) FROM system.tables WHERE database = '" + a.database +
               "' AND name = 'trades'");
  if (paths.empty()) throw CouldNotRun("no data_paths for " + a.database + ".trades");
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
  if (out.empty()) throw CouldNotRun("no files under trades' data path");
  return out;
}

// ---------------------------------------------------------------------------
// Consuming a result: each column's values folded, in row order, into its own
// 64-bit hash (FNV-1a over 8-byte words), so the hash does not depend on where
// the server cut its blocks. Optionally kept, for the dump.
// ---------------------------------------------------------------------------
constexpr std::uint64_t kFnvBasis = 1469598103934665603ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;

struct Result {
  std::vector<std::string>   names;
  std::vector<std::uint64_t> hashes;
  std::uint64_t              rows = 0;
  std::uint64_t              blocks = 0;
  std::int64_t               ns = 0;
  std::int64_t               firstBlockNs = -1;
  std::vector<std::vector<std::uint64_t>> kept;  // dump only: raw 8-byte words
};

Result runQuery(clickhouse::Client& c, const std::string& sql, bool keep) {
  Result r;
  const auto t0 = Clock::now();
  c.Select(sql, [&](const clickhouse::Block& b) {
    const std::size_t n = b.GetRowCount();
    if (!n) return;
    if (r.firstBlockNs < 0)
      r.firstBlockNs = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count();
    const std::size_t cols = b.GetColumnCount();
    if (r.names.empty()) {
      for (std::size_t i = 0; i < cols; ++i) r.names.push_back(b.GetColumnName(i));
      r.hashes.assign(cols, kFnvBasis);
      if (keep) r.kept.resize(cols);
    } else if (cols != r.names.size()) {
      throw Finding("blocks of one result disagree on their column count");
    }
    for (std::size_t i = 0; i < cols; ++i) {
      std::uint64_t h = r.hashes[i];
      if (i == 0) {
        auto col = b[i]->As<clickhouse::ColumnInt64>();
        if (!col || r.names[0] != "ts_ns") throw Finding("column 0 must be ts_ns Int64");
        for (std::size_t k = 0; k < n; ++k) {
          const auto w = static_cast<std::uint64_t>(col->At(k));
          h = (h ^ w) * kFnvPrime;
          if (keep) r.kept[i].push_back(w);
        }
      } else {
        auto col = b[i]->As<clickhouse::ColumnFloat64>();
        if (!col) throw Finding("column " + r.names[i] + " is not Float64");
        for (std::size_t k = 0; k < n; ++k) {
          const double d = col->At(k);
          std::uint64_t w;
          std::memcpy(&w, &d, sizeof w);
          h = (h ^ w) * kFnvPrime;
          if (keep) r.kept[i].push_back(w);
        }
      }
      r.hashes[i] = h;
    }
    r.rows += n;
    ++r.blocks;
  });
  r.ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - t0).count();
  return r;
}

void dump(const Args& a, const Result& ref) {
  std::filesystem::create_directories(a.dumpDir);
  std::ofstream man(a.dumpDir + "/MANIFEST.tsv");
  man << "column\tfile\trows\tfnv1a64_words\n";
  for (std::size_t i = 0; i < ref.names.size(); ++i) {
    const std::string file = ref.names[i] + (i == 0 ? ".i64" : ".f64");
    std::ofstream f(a.dumpDir + "/" + file, std::ios::binary);
    f.write(reinterpret_cast<const char*>(ref.kept[i].data()),
            static_cast<std::streamsize>(ref.kept[i].size() * sizeof(std::uint64_t)));
    if (!f) throw CouldNotRun("cannot write " + a.dumpDir + "/" + file);
    man << ref.names[i] << '\t' << file << '\t' << ref.kept[i].size() << '\t' << std::hex
        << ref.hashes[i] << std::dec << '\n';
  }
  if (!man) throw CouldNotRun("cannot write " + a.dumpDir + "/MANIFEST.tsv");
}

double pct(std::vector<double> v, double p) {
  std::sort(v.begin(), v.end());
  const double idx = p * static_cast<double>(v.size() - 1);
  const auto lo = static_cast<std::size_t>(idx);
  const auto hi = std::min(lo + 1, v.size() - 1);
  return v[lo] + (v[hi] - v[lo]) * (idx - static_cast<double>(lo));
}

std::string loadAvg() {
  std::ifstream f("/proc/loadavg");
  std::string a, b, c;
  if (!(f >> a >> b >> c)) return "?";
  return a + " " + b + " " + c;
}

std::string cpuList() {
  cpu_set_t set;
  CPU_ZERO(&set);
  if (sched_getaffinity(0, sizeof(set), &set) != 0) return "?";
  std::string out;
  for (int i = 0; i < CPU_SETSIZE; ++i)
    if (CPU_ISSET(i, &set)) out += (out.empty() ? "" : ",") + std::to_string(i);
  return out;
}

int run(int argc, char** argv) {
  const Args a = parseArgs(argc, argv);
  const std::string sql = loadSql(a);

  std::cout << "=== krn_sql_baseline (ENC-1751): " << a.label << ", " << a.symbol << " " << a.day
            << " ===\n"
            << "sql:     " << a.sqlFile << "\n"
            << "native:  " << a.host << ":" << a.nativePort << "   client CPUs: " << cpuList() << "\n";

  clickhouse::Client ctl(nativeOptions(a));
  std::cout << "server:  " << selectOne(ctl, "SELECT version()") << "   max_threads="
            << selectOne(ctl, "SELECT value FROM system.settings WHERE name = 'max_threads'") << "\n";

  requireCaps(ctl);  // throws Finding: nothing below runs without the caps

  const std::string dayWhere =
      "symbol = '" + a.symbol + "' AND ts_event >= toDateTime64(toDate('" + a.day +
      "'), 9, 'UTC') AND ts_event < toDateTime64(toDate('" + a.day + "') + 1, 9, 'UTC')";
  const auto expected = std::stoull(selectOne(
      ctl, "SELECT toString(count()) FROM " + a.database + ".trades WHERE " + dayWhere));
  if (expected == 0) throw CouldNotRun("no " + a.symbol + " trades on " + a.day + ": ingest first");

  // ---- the reference pass, untimed ----
  clickhouse::Client nat(nativeOptions(a));
  const auto ref = runQuery(nat, sql, !a.dumpDir.empty());
  std::cout << "reference: " << ref.rows << " rows (count() of the day: " << expected << "), "
            << ref.names.size() << " columns:";
  for (const auto& n : ref.names) std::cout << " " << n;
  std::cout << "\n";
  if (ref.rows != expected)
    throw Finding("the query returned " + std::to_string(ref.rows) + " rows for " +
                  std::to_string(expected) + " input trades");
  if (!a.dumpDir.empty()) {
    dump(a, ref);
    std::cout << "dumped:  reference columns to " << a.dumpDir << " (MANIFEST.tsv)\n";
  }

  std::vector<std::filesystem::path> files;
  std::vector<std::string> drops;
  const bool anyCold = std::find(a.caches.begin(), a.caches.end(), "cold") != a.caches.end();
  if (anyCold) {
    drops = probeDrops(ctl);
    files = tableFiles(ctl, a);
    const auto r = residency(files);
    std::cout << "trades data files: " << r.files << ", " << r.pages << " pages (" << r.resident
              << " resident now)\n";
  }

  std::ofstream csv;
  if (!a.csvOut.empty()) {
    const bool fresh = !std::filesystem::exists(a.csvOut);
    csv.open(a.csvOut, std::ios::app);
    if (!csv) throw CouldNotRun("cannot write " + a.csvOut);
    if (fresh) csv << "label,day,cache,iter,ns,first_block_ns,rows,blocks,load1\n";
  }

  struct Cell { std::string cache; std::vector<Result> runs; std::string loadStart, loadEnd; };
  std::vector<Cell> cells;
  for (const auto& cache : a.caches) {
    Cell c{cache, {}, loadAvg(), {}};
    const bool cold = cache == "cold";
    if (!cold) for (int i = 0; i < a.warmupIters; ++i) (void)runQuery(nat, sql, false);
    const int iters = cold ? a.coldIters : a.warmIters;
    for (int i = 0; i < iters; ++i) {
      if (cold) {
        for (const auto& s : drops) ctl.Execute(s);
        evict(files);
        const auto r = residency(files);
        if (r.resident != 0)
          throw Finding("cold run not cold: " + std::to_string(r.resident) +
                        " page(s) of trades still resident after eviction");
      }
      Result r = runQuery(nat, sql, false);
      if (r.rows != ref.rows || r.hashes != ref.hashes)
        throw Finding(cache + " run " + std::to_string(i) + " did not reproduce the reference values "
                      "(rows " + std::to_string(r.rows) + " vs " + std::to_string(ref.rows) + ")");
      if (csv) csv << a.label << "," << a.day << "," << cache << "," << i << "," << r.ns << ","
                   << r.firstBlockNs << "," << r.rows << "," << r.blocks << "," << loadAvg().substr(0, loadAvg().find(' ')) << "\n";
      c.runs.push_back(std::move(r));
    }
    c.loadEnd = loadAvg();
    cells.push_back(std::move(c));
  }

  std::cout << "\n| graph | day | cache | rows | runs | rows/s median | rows/s p10–p90 | s/query median"
               " | first block ms median | blocks | load start | load end |\n"
               "|---|---|---|---:|---:|---:|---|---:|---:|---:|---|---|\n";
  for (const auto& c : cells) {
    std::vector<double> rps, sec, fb;
    for (const auto& r : c.runs) {
      const double s = static_cast<double>(r.ns) / 1e9;
      rps.push_back(static_cast<double>(r.rows) / s);
      sec.push_back(s);
      fb.push_back(static_cast<double>(r.firstBlockNs) / 1e6);
    }
    std::cout << "| " << a.label << " | " << a.day << " | " << c.cache << " | " << ref.rows << " | "
              << c.runs.size() << " | " << std::fixed << std::setprecision(0) << pct(rps, 0.5)
              << " | " << pct(rps, 0.1) << "–" << pct(rps, 0.9) << " | " << std::setprecision(3)
              << pct(sec, 0.5) << " | " << std::setprecision(1) << pct(fb, 0.5) << " | "
              << c.runs.front().blocks << " | " << c.loadStart << " | " << c.loadEnd << " |\n";
  }
  std::cout << "\nevery timed run reproduced the reference column hashes (" << ref.rows << " rows)\n";
  return kRan;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    return run(argc, argv);
  } catch (const Finding& e) {
    std::cerr << "krn_sql_baseline: FINDING: " << e.what() << "\n";
    return kFinding;
  } catch (const CouldNotRun& e) {
    std::cerr << "krn_sql_baseline: COULD NOT RUN: " << e.what() << "\n";
    return kCouldNotRun;
  } catch (const std::exception& e) {
    std::cerr << "krn_sql_baseline: COULD NOT RUN: " << e.what() << "\n";
    return kCouldNotRun;
  }
}
