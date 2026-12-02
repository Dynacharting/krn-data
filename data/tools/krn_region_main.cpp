// krn_region — evaluate one region of one tree out of ClickHouse L1 with the
// region evaluator, twice, and compare the answers byte for byte (ENC-1774).
//
//   krn_region --symbol S --day YYYYMMDD [--lo NS] [--hi NS] [--tree JSON]
//              [--native HOST:PORT]
//
// The default tree is a 1-minute TumblingWindow max of lastPrice on S. The
// default region is the UTC day's 14:30:30 to 15:30:00 (a straddling lower
// edge on purpose); --lo / --hi are inclusive event-time ns. The process
// enters the fill process first, as krn_fill will.
//
// Exit: 0 both evaluations identical and something returned; 1 a finding
// (they differ, nothing came back, the tree is unfillable); 2 could not run.

#include "krn/data/FillProcess.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/RegionEvaluator.hpp"
#include "krn/data/ReplayCapture.hpp"
#include "krn/data/Verdict.hpp"

#include <rapidjson/document.h>

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <optional>
#include <set>
#include <string>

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
  std::cerr << "usage: krn_region --symbol S --day YYYYMMDD [--lo NS] [--hi NS] [--tree JSON]\n"
               "                  [--native HOST:PORT]\n";
}

// The UTC day's start in ns. Calendar arithmetic only; no clock.
std::optional<std::int64_t> utcDayStart(std::uint32_t yyyymmdd) {
  using namespace std::chrono;
  const year_month_day ymd{year{static_cast<int>(yyyymmdd / 10000)},
                           month{(yyyymmdd / 100) % 100}, day{yyyymmdd % 100}};
  if (!ymd.ok()) return std::nullopt;
  return duration_cast<nanoseconds>(sys_days{ymd}.time_since_epoch()).count();
}

// The answer as exact bytes: every record through ReplayCapture's encoding
// (symbol, bucket, event time, value), its key and watermark in the request
// key slot, then the not-ingested ranges.
std::string bytesOf(const krn::data::RegionResult& r) {
  krn::data::ReplayCapture cap;
  for (const auto& rec : r.records) {
    cap.append(krn::server::RequestKey{std::to_string(rec.key.at(0).i64) + "@" +
                                       std::to_string(rec.value.watermarkNs)},
               rec.value);
  }
  std::string out = cap.bytes();
  for (const auto& n : r.notIngested) {
    out += "|" + std::to_string(n.lo) + "," + std::to_string(n.hi);
  }
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace krn::data;
  // First, before anything registers a plugin (FillProcess.hpp).
  if (auto st = enterFillProcess(); !st.ok()) {
    std::cerr << "krn_region: " << st.ToString() << "\n";
    return kCouldNotRun;
  }
  std::optional<std::string> native;
  std::string symbol, treeJson;
  std::optional<std::uint32_t> day;
  std::optional<std::int64_t> lo, hi;
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    const char* v = (i + 1 < argc) ? argv[i + 1] : nullptr;
    if (a == "--symbol" && v) { symbol = v; ++i; }
    else if (a == "--native" && v) { native = v; ++i; }
    else if (a == "--tree" && v) { treeJson = v; ++i; }
    else if (a == "--day" && v) {
      std::uint32_t d = 0;
      if (!parseNum(v, d)) { usage(); return kCouldNotRun; }
      day = d; ++i;
    } else if ((a == "--lo" || a == "--hi") && v) {
      std::int64_t n = 0;
      if (!parseNum(v, n)) { usage(); return kCouldNotRun; }
      (a == "--lo" ? lo : hi) = n; ++i;
    } else { usage(); return kCouldNotRun; }
  }
  if (symbol.empty() || !day) { usage(); return kCouldNotRun; }
  const auto d0 = utcDayStart(*day);
  if (!d0) { std::cerr << "krn_region: not a date: " << *day << "\n"; return kCouldNotRun; }
  constexpr std::int64_t kS = 1'000'000'000LL;
  if (!lo) lo = *d0 + (14 * 3600 + 30 * 60 + 30) * kS;
  if (!hi) hi = *d0 + (15 * 3600 + 30 * 60) * kS;
  if (treeJson.empty()) {
    treeJson = R"({"streamKey":")" + symbol +
               R"(","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})";
  }
  rapidjson::Document tree;
  tree.Parse(treeJson.c_str());
  if (tree.HasParseError()) { std::cerr << "krn_region: --tree is not JSON\n"; return kCouldNotRun; }

  auto cfg = resolveNativeConfig(native);
  if (!cfg.ok()) {
    std::cerr << "krn_region: " << cfg.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cout << "server: " << cfg->host << ":" << cfg->port << " (" << cfg->how << ")\n";
  ClickHouseL1Store l1(*cfg);

  RegionRequest req;
  req.tree = &tree;
  req.ranges = {RegionKeyRange{"time", krn::OutputKeyScalar::ofInt64(*lo),
                               krn::OutputKeyScalar::ofInt64(*hi)}};
  std::string first;
  for (int run = 1; run <= 2; ++run) {
    auto r = evaluateRegion(l1, req, RegionEvaluatorOptions{});
    if (!r.ok()) {
      std::cerr << "krn_region: run " << run << ": " << r.status().ToString() << "\n";
      return exitCodeFor(r.status());
    }
    if (r->unfillable) {
      std::cout << "FINDING: unfillable:";
      for (const auto& s : r->refusals) std::cout << "\n  " << s;
      std::cout << "\n";
      return kFinding;
    }
    std::set<std::int64_t> buckets;
    for (const auto& rec : r->records) buckets.insert(rec.key.at(0).i64);
    std::printf("run %d: records=%zu buckets=%zu first=%lld last=%lld notIngested=%zu "
                "engines=%llu widenings=%llu rows=%llu\n",
                run, r->records.size(), buckets.size(),
                buckets.empty() ? 0LL : (long long)*buckets.begin(),
                buckets.empty() ? 0LL : (long long)*buckets.rbegin(), r->notIngested.size(),
                (unsigned long long)r->stats.engines, (unsigned long long)r->stats.widenings,
                (unsigned long long)r->stats.rows);
    for (const auto& n : r->notIngested) {
      std::printf("  not ingested: [%lld, %lld]\n", (long long)n.lo, (long long)n.hi);
    }
    if (r->records.empty()) {
      std::cout << "FINDING: nothing came back; a vacuous run proves nothing\n";
      return kFinding;
    }
    const std::string b = bytesOf(*r);
    if (run == 1) {
      first = b;
    } else if (b != first) {
      std::cout << "FINDING: run 2 differs from run 1\n";
      return kFinding;
    }
  }
  std::cout << "identical: 2 evaluations, " << first.size() << " bytes each\n";
  return kClean;
}
