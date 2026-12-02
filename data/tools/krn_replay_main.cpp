// krn_replay — replay one (symbol, kind, day) out of L1 twice through
// ReplaySource and compare what the trees emit, byte for byte (ENC-1773).
//
//   krn_replay --symbol S --kind trades|book_events --day YYYYMMDD
//              [--native HOST:PORT] [--runs N]
//
// Each run is a FRESH engine (store, pool-less Dispatcher, market plugin
// registerWith'd, never started) with the same gate trees built on it; the
// day's rows are read from ClickHouse L1 (completeness read rule applied) and
// streamed through krn-common's RecordAdapter. Every value reaching a
// Responder is captured as exact bytes (ReplayCapture). After each run the
// plugins' io_context is polled: anything pending is an armed timer.
//
// Exit: 0 every run identical and no timer armed; 1 a finding (runs differ, a
// timer armed, L1 not complete, rows out of order, nothing emitted); 2 could
// not run (no server, bad arguments).

#include "krn/TreeBuilder.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/ReplayCapture.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/data/Verdict.hpp"
#include "krn/nodes/Responder.hpp"

#include <rapidjson/document.h>

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

namespace {

constexpr int kClean = 0;
constexpr int kFinding = 1;
constexpr int kCouldNotRun = 2;

template <typename T>
bool parseNum(const char* s, T& out) {
  const auto* end = s + std::strlen(s);
  auto [p, ec] = std::from_chars(s, end, out);
  return ec == std::errc{} && p == end && end != s;
}

void usage() {
  std::cerr << "usage: krn_replay --symbol S --kind trades|book_events --day YYYYMMDD\n"
               "                  [--native HOST:PORT] [--runs N]\n";
}

// The UTC day as a half-open ns range. Calendar arithmetic only; no clock.
std::optional<krn::data::TimeRange> utcDay(std::uint32_t yyyymmdd) {
  using namespace std::chrono;
  const year_month_day ymd{year{static_cast<int>(yyyymmdd / 10000)},
                           month{(yyyymmdd / 100) % 100}, day{yyyymmdd % 100}};
  if (!ymd.ok()) return std::nullopt;
  const auto d = sys_days{ymd}.time_since_epoch();
  const std::int64_t from = duration_cast<nanoseconds>(d).count();
  return krn::data::TimeRange{from, from + 86'400'000'000'000LL};
}

// Keep in step with tests/replay/ReplaySourceTest.cpp: raw fields, event-time
// windows, a data-clocked atomic read, and values the market plugin's tick
// computer derives (macd_line raw, so a duplicated computer shows; sma_5 windowed).
std::vector<std::string> gateRequests(const std::string& sym, bool book) {
  std::vector<std::string> r = {
      R"({"key":1,"streamKey":")" + sym + R"(","field":"lastPrice"})",
      R"({"key":6,"streamKey":")" + sym + R"(","field":"macd_line"})",
      R"({"key":7,"streamKey":")" + sym +
          R"(","field":"sma_5","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})",
      R"({"key":2,"streamKey":")" + sym +
          R"(","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})",
      R"({"key":3,"streamKey":")" + sym +
          R"(","field":"volume","pipeline":[{"type":"TumblingWindow","periodMs":300000},{"type":"VectorReducer","fn":"sum"}]})",
      R"({"key":4,"streamKey":")" + sym +
          R"(","field":"lastPrice","node":{"type":"BucketTime","ms":60000,"child":{"type":"AtomicAccessor","streamKey":")" +
          sym + R"(","field":"volume"}}})",
  };
  if (book) {
    r.push_back(R"({"key":5,"streamKey":")" + sym +
                R"(","field":"lastPrice","node":{"type":"BucketTime","ms":1000,"child":{"type":"AtomicAccessor","streamKey":")" +
                sym + R"(","field":"ob.best.bid.price"}}})");
  }
  return r;
}

// FNV-1a 64, for the printout only: the verdict compares the bytes themselves.
std::uint64_t fnv1a(const std::string& s) {
  std::uint64_t h = 1469598103934665603ULL;
  for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
  return h;
}

struct Run {
  std::string bytes;
  std::uint64_t values = 0;
  krn::data::ReplayStats stats;
  krn::data::ReplaySource::IoWork io;
};

arrow::Result<Run> runOnce(const krn::data::IL1Store& l1, const krn::data::Selection& sel) {
  using namespace krn;
  Run out;
  data::ReplayCapture cap;
  data::ReplaySource src(data::ReplaySource::Options{});
  std::vector<tree::BuiltChain> chains;
  for (const auto& json : gateRequests(sel.symbols.front(),
                                       sel.kind == data::RecordKind::BookEvent)) {
    rapidjson::Document d;
    d.Parse(json.c_str());
    if (d.HasParseError()) return arrow::Status::Invalid("bad gate request ", json);
    auto responder = std::make_shared<nodes::Responder>(cap.sendFn(),
                                                        server::RequestKey{d["key"].GetInt()});
    chains.push_back(tree::buildForRequest(d, src.deps(), responder));
  }
  auto st = src.replay(l1, sel);
  out.io = src.pendingIoWork();
  for (auto& c : chains) {
    for (auto& n : c.keepAlive) if (n) n->shutdown();
    if (c.head) c.head->shutdown();
  }
  ARROW_RETURN_NOT_OK(st.status());
  out.stats  = *st;
  out.bytes  = cap.bytes();
  out.values = cap.values();
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace krn::data;
  std::optional<std::string> native;
  std::string symbol, kind;
  std::optional<std::uint32_t> day;
  int runs = 2;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    const char* v = (i + 1 < argc) ? argv[i + 1] : nullptr;
    if (a == "--symbol" && v) { symbol = v; ++i; }
    else if (a == "--kind" && v) { kind = v; ++i; }
    else if (a == "--native" && v) { native = v; ++i; }
    else if (a == "--day" && v) {
      std::uint32_t d = 0;
      if (!parseNum(v, d)) { usage(); return kCouldNotRun; }
      day = d; ++i;
    } else if (a == "--runs" && v) {
      if (!parseNum(v, runs) || runs < 2) { usage(); return kCouldNotRun; }
      ++i;
    } else { usage(); return kCouldNotRun; }
  }
  if (symbol.empty() || !day || (kind != "trades" && kind != "book_events")) {
    usage();
    return kCouldNotRun;
  }
  const auto range = utcDay(*day);
  if (!range) { std::cerr << "krn_replay: not a date: " << *day << "\n"; return kCouldNotRun; }

  auto cfg = resolveNativeConfig(native);
  if (!cfg.ok()) {
    std::cerr << "krn_replay: " << cfg.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cout << "server: " << cfg->host << ":" << cfg->port << " (" << cfg->how << ")\n";
  ClickHouseL1Store l1(*cfg);

  Selection sel;
  sel.symbols = {symbol};
  sel.range   = *range;
  sel.kind    = kind == "trades" ? RecordKind::Trade : RecordKind::BookEvent;

  std::vector<Run> done;
  int verdict = kClean;
  for (int r = 0; r < runs; ++r) {
    auto run = runOnce(l1, sel);
    if (!run.ok()) {
      std::cerr << "krn_replay: run " << r + 1 << ": " << run.status().ToString() << "\n";
      return exitCodeFor(run.status());
    }
    const auto& x = *run;
    std::printf("run %d: rows=%llu batches=%llu trades=%llu refused(noSide=%llu noPrice=%llu "
                "unknownSymbol=%llu) values=%llu bytes=%zu fnv1a=%016llx ts=[%lld, %lld] "
                "io(handlersRun=%zu pending=%d)\n",
                r + 1, (unsigned long long)x.stats.rows, (unsigned long long)x.stats.batches,
                (unsigned long long)x.stats.adapter.trades,
                (unsigned long long)x.stats.adapter.refusedNoSide,
                (unsigned long long)x.stats.adapter.refusedNoPrice,
                (unsigned long long)x.stats.adapter.unknownSymbol,
                (unsigned long long)x.values, x.bytes.size(),
                (unsigned long long)fnv1a(x.bytes), (long long)x.stats.firstTsEventNs,
                (long long)x.stats.lastTsEventNs, x.io.handlersRun, x.io.pending ? 1 : 0);
    if (x.io.any()) {
      std::cout << "FINDING: run " << r + 1 << " left work on the plugins' io_context "
                   "(a timer armed or work posted)\n";
      verdict = kFinding;
    }
    if (x.stats.rows == 0 || x.values == 0) {
      std::cout << "FINDING: run " << r + 1 << " replayed " << x.stats.rows
                << " rows and captured " << x.values << " values; a vacuous run proves nothing\n";
      verdict = kFinding;
    }
    done.push_back(std::move(*run));
  }
  for (std::size_t r = 1; r < done.size(); ++r) {
    if (done[r].bytes != done[0].bytes) {
      std::cout << "FINDING: run " << r + 1 << " differs from run 1\n";
      verdict = kFinding;
    }
  }
  if (verdict == kClean) {
    std::cout << "identical: " << done.size() << " runs, " << done[0].bytes.size()
              << " bytes each; no timer armed\n";
  }
  return verdict;
}
