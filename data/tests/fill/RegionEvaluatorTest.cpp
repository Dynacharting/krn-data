// The region evaluator (ENC-1774). Chart fill SPEC D-l, D-o, D-p, §2.4, M4.
//
// Acceptance, as on the ticket (the (H) two-key price case is ENC-1876, below):
//   * a tree filtered to an event-time sub-range returns exactly the buckets
//     in range;
//   * a bucket straddling the lower edge is kept (ruling on ENC-1774, 1);
//   * an unfillable tree answers `unfillable`.
// And the warm-up contract (M4): widening by whole ingested windows for a
// planned count and for a reporting node, per-bucket no data when the data
// runs out, `unreported` is unfillable, and the widened answer equals one
// computed from all the history.
#include "fill/FillTestSupport.hpp"

#include <gtest/gtest.h>
#include <rapidjson/document.h>

#include <algorithm>
#include <chrono>
#include <functional>
#include <iostream>
#include <cstdint>
#include <limits>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

#include "krn/data/FillProcess.hpp"
#include "krn/data/FillServer.hpp"
#include "krn/data/RegionEvaluator.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/data/Verdict.hpp"

using namespace krn;
using namespace krn::data;
using namespace krn::data::filltest;

namespace {

constexpr std::int64_t kI64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kI64Max = std::numeric_limits<std::int64_t>::max();

std::int64_t at(std::int64_t minutes) { return kT0 + minutes * kMinNs; }

class RegionEvaluatorTest : public ::testing::Test {
protected:
  void SetUp() override {
    // As krn_fill's main does, before anything registers a plugin.
    ASSERT_TRUE(enterFillProcess().ok());
    registerFillTestNodeTypes();
    opts.engine.taHistoryMax = 1;
  }

  // A fresh store: the recorded `windows` (minutes after kT0), with one trade
  // a second inside each of them and none outside.
  WindowedL1Store& store(const std::vector<std::pair<std::int64_t, std::int64_t>>& windows) {
    l1_ = std::make_unique<WindowedL1Store>(syms_, venues_);
    for (const auto& [f, t] : windows) {
      l1_->windows.push_back(Interval{at(f), at(t)});
      l1_->addTrades(tradesEverySecond(syms_, venues_, "FILL", at(f), at(t)));
    }
    return *l1_;
  }

  arrow::Result<RegionResult> eval(const std::string& treeJson, std::vector<RegionKeyRange> ranges) {
    doc_.Parse(treeJson.c_str());
    EXPECT_FALSE(doc_.HasParseError()) << treeJson;
    RegionRequest req;
    req.tree   = &doc_;
    req.ranges = std::move(ranges);
    return evaluateRegion(*l1_, req, opts);
  }

  static RegionKeyRange time(std::int64_t lo, std::int64_t hi) {
    return RegionKeyRange{"time", OutputKeyScalar::ofInt64(lo), OutputKeyScalar::ofInt64(hi)};
  }

  // The distinct bucket keys of the records, as minutes after kT0.
  static std::set<std::int64_t> minutes(const RegionResult& r) {
    std::set<std::int64_t> out;
    for (const auto& rec : r.records) out.insert((rec.key.at(0).i64 - kT0) / kMinNs);
    return out;
  }

  // The last value of each bucket, by minute.
  static std::map<std::int64_t, double> lastByMinute(const RegionResult& r) {
    std::map<std::int64_t, double> out;
    for (const auto& rec : r.records) {
      const double* v = std::get_if<double>(&rec.value.value);
      EXPECT_NE(v, nullptr);
      if (v) out[(rec.key.at(0).i64 - kT0) / kMinNs] = *v;
    }
    return out;
  }

  RegionEvaluatorOptions opts;

  SymbolTable& syms() { return syms_; }
  SymbolTable& venues() { return venues_; }
  WindowedL1Store& l1() { return *l1_; }

private:
  SymbolTable syms_, venues_;
  std::unique_ptr<WindowedL1Store> l1_;
  rapidjson::Document doc_;
};

std::string windowMax(const std::string& field = "lastPrice") {
  return R"({"streamKey":"FILL","field":")" + field +
         R"(","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})";
}
std::string testBucket(const char* type, std::uint64_t warm) {
  return std::string(R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":")") + type +
         R"(","periodMs":60000,"warmValues":)" + std::to_string(warm) + "}]}";
}

}  // namespace

// ---------------------------------------------------------------------------
// The filter
// ---------------------------------------------------------------------------

TEST_F(RegionEvaluatorTest, AnEventTimeSubRangeReturnsExactlyTheBucketsInRange) {
  store({{0, 30}});
  auto r = eval(windowMax(), {time(at(10), at(15) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable);
  ASSERT_EQ(r->keys.size(), 1u);
  EXPECT_TRUE(r->keys[0].eventTime);
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10, 11, 12, 13, 14}));
  EXPECT_TRUE(r->notIngested.empty());
  // A TumblingWindow hands each bucket on once; its max is the bucket's last
  // trade, price n + 1 for the n-th second.
  ASSERT_EQ(r->records.size(), 5u);
  for (const auto& [m, v] : lastByMinute(*r)) EXPECT_DOUBLE_EQ(v, double(m * 60 + 60)) << m;
  for (const auto& rec : r->records) EXPECT_GT(rec.value.watermarkNs, 0);
}

TEST_F(RegionEvaluatorTest, ABucketStraddlingTheLowerEdgeIsKept) {
  store({{0, 30}});
  // lo inside minute 10 and hi inside minute 12: both edge buckets overlap.
  const std::int64_t lo = at(10) + 30 * kSecNs;
  auto r = eval(windowMax(), {time(lo, at(12) + 30 * kSecNs)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10, 11, 12}));
  // The straddling bucket is keyed below lo, as the ruling allows (ENC-1877).
  EXPECT_EQ(r->records.front().key[0].i64, at(10));
  EXPECT_LT(r->records.front().key[0].i64, lo);
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, ABucketThatEndsAtTheLowerEdgeIsNotKept) {
  store({{0, 30}});
  // lo exactly at minute 10: minute 9 ends at lo - 1ns + 1, so it does not
  // overlap, and minute 10 is the first bucket.
  auto r = eval(windowMax(), {time(at(10), at(10))});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10}));
}

TEST_F(RegionEvaluatorTest, EveryEmissionOfAnInRangeBucketIsReturnedWithRisingWatermarks) {
  store({{0, 30}});
  auto r = eval(testBucket("FillTestBucket", 0), {time(at(5), at(6) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{5}));
  ASSERT_EQ(r->records.size(), 60u) << "one emission per value, none coalesced";
  for (std::size_t i = 1; i < r->records.size(); ++i) {
    EXPECT_GT(r->records[i].value.watermarkNs, r->records[i - 1].value.watermarkNs);
  }
}

TEST_F(RegionEvaluatorTest, AHoleInCoverageIsNotIngestedAndTheRestIsAnswered) {
  // Ingested [0, 10m) and [20m, 30m); nothing between.
  store({{0, 10}, {20, 30}});
  auto r = eval(windowMax(), {time(at(5), at(25) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  // Run 1 answers minutes 5..8; minute 9 is never handed on (the next value
  // is after the hole), so it is no data, not empty. Run 2's first minute
  // has no warm-up (one window period) inside its run.
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{5, 6, 7, 8, 21, 22, 23, 24}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(9), at(21) - 1}));
  // Records win: no record lies in a marker.
  for (const auto& rec : r->records) {
    EXPECT_FALSE(rec.key[0].i64 >= r->notIngested[0].lo && rec.key[0].i64 <= r->notIngested[0].hi);
  }
}

TEST_F(RegionEvaluatorTest, IngestedBucketsWithNoOutputAreAnsweredEmptyNotNoData) {
  // Recorded [0, 30m), with no trade in minutes 12..13: they are ingested and
  // computed, and emit nothing. (Until ENC-1839 this was a Filter dropping
  // them; ENC-1839 refused it, and krn ENC-1902 allows it again, below.)
  WindowedL1Store& s = store({});
  s.windows = {Interval{at(0), at(30)}};
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(12)));
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(14), at(30)));
  auto r = eval(windowMax(), {time(at(10), at(15) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10, 11, 14}));
  EXPECT_TRUE(r->notIngested.empty()) << "minutes 12..13 were ingested: empty, not no data";
  EXPECT_LT(l1().selects, 10u) << "the tail is one bounded read, not a bucket at a time";
}

TEST_F(RegionEvaluatorTest, AFilterOverAWindowIsFillable) {
  // krn ENC-1902 (until then refused, ENC-1839): a Filter marks the silence a
  // dropped cold value leaves, on its next pass or in the warm-up ledger read
  // after the last record (ENC-1914), so it is fillable over a window.
  //
  // Conservative, never wrong: replayed from 9m, minute 10 goes out cold (the
  // window's first bucket, minute 9, was cold and dropped), so the start
  // widens to the run's start, 0. There the window's first bucket (minute 0,
  // max 60) is cold and dropped, and the Filter drops every max up to minute
  // 9's 600: its silence is pending at the lower edge (10m) and is marked on
  // its first pass, minute 10 (closed in minute 11). So the ledger is first
  // satisfied at 12m, and minutes 10 and 11 are no data.
  store({{0, 30}});
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"},{"type":"Filter","when":{"op":"gt","args":[{"ref":"value"},600]}}]})",
      {time(at(10), at(15) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{12, 13, 14}));
  for (const auto& [m, v] : lastByMinute(*r)) EXPECT_DOUBLE_EQ(v, double(m * 60 + 60)) << m;
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(10), at(12) - 1}));
  EXPECT_EQ(r->stats.widenings, 1u);
}

TEST_F(RegionEvaluatorTest, BucketsAfterTheLastDataOfARunAreNoData) {
  // The window is recorded through 30m, but the trades stop at 12m.
  WindowedL1Store& s = store({});
  s.windows = {Interval{at(0), at(30)}};
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(12)));
  auto r = eval(windowMax(), {time(at(9), at(15) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  // Minute 11 is never handed on (no later trade), and nothing after the
  // last trade shows quiet from not handed on.
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{9, 10}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(11), at(15) - 1}));
}

// ENC-1906 (history = live): a bucket's answer must not depend on how wide the
// request is. The shape of NVDA's Friday close: the day's last trades, a
// recorded window with no trades at all (the weekend), and the next session's
// trades in a later window of the same run. Live closes the day's last bucket
// on the next session's first trade, so the fill reads forward to it.
TEST_F(RegionEvaluatorTest, ABucketBeforeADataGapClosesOnTheNextTradeWhateverTheRequestWidth) {
  auto gapStore = [&]() {
    WindowedL1Store& s = store({});
    // Three recorded windows, one run: [0, 30m) trades to 12m, [30m, 90m)
    // none, [90m, 120m) trades throughout.
    s.windows = {Interval{at(0), at(30)}, Interval{at(30), at(90)}, Interval{at(90), at(120)}};
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(12)));
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(90), at(120)));
    return &s;
  };

  // Narrow: the region ends inside the quiet window.
  gapStore();
  auto narrow = eval(windowMax(), {time(at(9), at(15) - 1)});
  ASSERT_TRUE(narrow.ok()) << narrow.status().ToString();
  EXPECT_EQ(minutes(*narrow), (std::set<std::int64_t>{9, 10, 11}))
      << "minute 11 closes on the trade at 90m, as live closes it";
  EXPECT_TRUE(narrow->notIngested.empty())
      << "minutes 12..14 were ingested and quiet: empty, not no data";
  EXPECT_LT(l1().selects, 10u) << "the read forward is one read, not a bucket at a time";
  // It stops at the hand-on (the output keyed 90m, emitted on the first trade
  // of 91m): 8m..12m warm-up and region, then 61 trades. Reading the next
  // session to the run's end would be 1800 more.
  EXPECT_LT(narrow->stats.rows, 400u);

  // Wide: the region reaches into the next session.
  gapStore();
  auto wide = eval(windowMax(), {time(at(9), at(95) - 1)});
  ASSERT_TRUE(wide.ok()) << wide.status().ToString();
  EXPECT_EQ(minutes(*wide), (std::set<std::int64_t>{9, 10, 11, 90, 91, 92, 93, 94}));
  EXPECT_TRUE(wide->notIngested.empty());

  // The narrow answer is exactly the wide one's records below 15m: value,
  // event time and the watermark the Responder stamped.
  using Rec = std::tuple<std::int64_t, double, std::int64_t, std::int64_t>;
  auto rec = [](const RegionRecord& r) {
    const double* v = std::get_if<double>(&r.value.value);
    EXPECT_NE(v, nullptr);
    return Rec{r.key[0].i64, v ? *v : 0.0, r.value.eventTimeNs, r.value.watermarkNs};
  };
  std::vector<Rec> a, b;
  for (const auto& r : narrow->records) a.push_back(rec(r));
  for (const auto& r : wide->records) {
    if (r.key[0].i64 < at(15)) b.push_back(rec(r));
  }
  ASSERT_EQ(a.size(), 3u);
  EXPECT_EQ(a, b);
}

// The same across a CHAIN of windows (1m then 5m). A window stamps a closed
// bucket with its own last value's time, so after the gap the first row hands
// the 1m bucket on but not the 5m one: that takes a later 1m bucket. Whatever
// minute the next session's trades start at, the narrow answer is the wide
// one, never "computed and empty" (review of ENC-1906).
TEST_F(RegionEvaluatorTest, AChainOfWindowsAcrossADataGapGivesTheWideAnswer) {
  const char* chain =
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"},{"type":"TumblingWindow","periodMs":300000},{"type":"VectorReducer","fn":"max"}]})";
  for (const std::int64_t startSec : {100 * 60 + 30, 100 * 60 + 59, 95 * 60, 101 * 60}) {
    auto gapStore = [&]() {
      WindowedL1Store& s = store({});
      s.windows = {Interval{at(0), at(30)}, Interval{at(30), at(90)}, Interval{at(90), at(200)}};
      s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(12)));
      s.addTrades(tradesEverySecond(syms(), venues(), "FILL", kT0 + startSec * kSecNs, at(130)));
    };
    gapStore();
    auto narrow = eval(chain, {time(at(10), at(15) - 1)});
    ASSERT_TRUE(narrow.ok()) << narrow.status().ToString();
    gapStore();
    auto wide = eval(chain, {time(at(10), at(120) - 1)});
    ASSERT_TRUE(wide.ok()) << wide.status().ToString();

    EXPECT_EQ(minutes(*narrow), (std::set<std::int64_t>{10})) << "post-gap from " << startSec << "s";
    EXPECT_TRUE(narrow->notIngested.empty()) << "post-gap from " << startSec << "s";
    std::vector<std::tuple<std::int64_t, double, std::int64_t>> a, b;
    for (const auto& r : narrow->records) {
      a.emplace_back(r.key[0].i64, std::get<double>(r.value.value), r.value.watermarkNs);
    }
    for (const auto& r : wide->records) {
      if (r.key[0].i64 < at(15)) {
        b.emplace_back(r.key[0].i64, std::get<double>(r.value.value), r.value.watermarkNs);
      }
    }
    EXPECT_EQ(a, b) << "post-gap from " << startSec << "s";
  }
}

// When the run ends before the chain's hand-on (one post-gap minute of trades,
// then no more ingested), the region bucket was never handed on: it is no
// data, never "computed and empty", narrow and wide alike (review of
// ENC-1906; a row's time past bEnd + span is not a hand-on).
TEST_F(RegionEvaluatorTest, AChainNeverHandedOnBeforeTheRunEndsIsNotIngested) {
  const char* chain =
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"},{"type":"TumblingWindow","periodMs":300000},{"type":"VectorReducer","fn":"max"}]})";
  auto runEndStore = [&]() {
    WindowedL1Store& s = store({});
    s.windows = {Interval{at(0), at(30)}, Interval{at(30), at(90)}, Interval{at(90), at(101)}};
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(12)));
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(100) + 30 * kSecNs, at(101)));
  };
  runEndStore();
  auto narrow = eval(chain, {time(at(10), at(15) - 1)});
  ASSERT_TRUE(narrow.ok()) << narrow.status().ToString();
  EXPECT_TRUE(narrow->records.empty());
  ASSERT_EQ(narrow->notIngested.size(), 1u);
  EXPECT_EQ(narrow->notIngested[0], (EventTimeRange{at(10), at(15) - 1}));

  runEndStore();
  auto wide = eval(chain, {time(at(10), at(101) - 1)});
  ASSERT_TRUE(wide.ok()) << wide.status().ToString();
  EXPECT_TRUE(wide->records.empty());
  ASSERT_EQ(wide->notIngested.size(), 1u);
  EXPECT_EQ(wide->notIngested[0], (EventTimeRange{at(10), at(101) - 1}));
}

TEST_F(RegionEvaluatorTest, ARegionWithNoIngestedDataIsAllNotIngested) {
  store({{0, 10}});
  auto r = eval(windowMax(), {time(at(40), at(50) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_FALSE(r->unfillable);
  EXPECT_TRUE(r->records.empty());
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(40), at(50) - 1}));
}

TEST_F(RegionEvaluatorTest, AnUnboundedRegionIsBoundedByWhatL1Holds) {
  store({{0, 10}});
  auto r = eval(windowMax(), {});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  // Minute 0 has no warm-up inside the run; minute 9 is never handed on.
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{1, 2, 3, 4, 5, 6, 7, 8}));
  ASSERT_EQ(r->notIngested.size(), 2u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{kI64Min, at(1) - 1}));
  EXPECT_EQ(r->notIngested[1], (EventTimeRange{at(9), kI64Max}));
}

// ---------------------------------------------------------------------------
// Warm-up (M4)
// ---------------------------------------------------------------------------

TEST_F(RegionEvaluatorTest, APlannedCountWidensByWholeIngestedWindows) {
  store({{0, 10}, {10, 20}, {20, 30}});
  opts.engine.taHistoryMax = 300;   // the tick computer needs 299 records (H - 1)
  // Start = 25m - one window period = 24m: 60 records, cold. Back to the
  // window holding 24m, which starts at 20m: 300 records, warm.
  auto r = eval(windowMax("macd_line"), {time(at(25), at(27) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{25, 26}));
  EXPECT_EQ(r->stats.widenings, 1u);
  EXPECT_EQ(r->stats.engines, 2u);
  EXPECT_TRUE(r->notIngested.empty());
  const auto widened = lastByMinute(*r);

  // The same region over the same trades with ALL the history in one window:
  // the widened answer is the one live would have (history = live, D-g).
  store({{0, 30}});
  auto full = eval(windowMax("macd_line"), {time(at(25), at(27) - 1)});
  ASSERT_TRUE(full.ok()) << full.status().ToString();
  EXPECT_EQ(lastByMinute(*full), widened);
}

TEST_F(RegionEvaluatorTest, WhenTheDataRunsOutTheColdBucketsAreNoData) {
  store({{0, 10}});
  opts.engine.taHistoryMax = 300;
  // Back to the run's start (0) is 120 records before minute 2: cold. A
  // bucket at a time: 300 records are reached at the 5-minute boundary.
  auto r = eval(windowMax("macd_line"), {time(at(2), at(8) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{5, 6, 7}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(2), at(5) - 1}));
}

TEST_F(RegionEvaluatorTest, AReportingNodeWidensUntilTheLedgerIsSatisfied) {
  store({{0, 10}, {10, 20}, {20, 30}});
  // Needs 420 values; no span, so the replay starts at 25m with none, then
  // 20m (300), then 10m (900).
  auto r = eval(testBucket("FillTestBucket", 420), {time(at(25), at(26) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{25}));
  EXPECT_EQ(r->records.size(), 60u);
  EXPECT_EQ(r->stats.widenings, 2u);
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, AReportingNodeColdToTheRunStartAnswersPerBucket) {
  store({{0, 10}});
  auto r = eval(testBucket("FillTestBucket", 420), {time(at(3), at(9) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  // 420 values are seen at the 7-minute boundary.
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{7, 8}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(3), at(7) - 1}));
}

// ---------------------------------------------------------------------------
// The warm/cold bit (ENC-1901, krn ENC-1839, M4)
// ---------------------------------------------------------------------------
//
// Only the bit can see these buckets: FillTestColdFirst emits its first
// `warmValues` outputs cold and neither reports nor declares history, so the
// ledger at the lower edge is satisfied as soon as the planned record count is.
std::string coldFirst(std::uint64_t n, std::uint64_t from = 0) {
  return R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":)" +
         std::to_string(n) + R"(,"coldFrom":)" + std::to_string(from) + "}]}";
}

TEST_F(RegionEvaluatorTest, AColdRegionBucketWidensByAWholeWindowUntilWarm) {
  store({{0, 10}, {10, 20}, {20, 30}});
  // No span: the replay starts at 25m, where the ledger is already satisfied
  // (a raw lastPrice needs no records, krn-common ENC-1905), but minute 25's
  // outputs are values 1..60, cold: the start moves back to 20m (300 values),
  // where minute 25's outputs are values 301..360, still cold (the first 400
  // are), and then to 10m (900 values), warm.
  auto r = eval(coldFirst(400), {time(at(25), at(26) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{25}));
  EXPECT_EQ(r->records.size(), 60u);
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  EXPECT_EQ(r->stats.widenings, 2u) << "both for the cold bucket";
  EXPECT_EQ(r->stats.engines, 3u);
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, ABucketStillColdWhenTheDataRunsOutIsNotIngested) {
  store({{0, 10}});
  // Widened to the run's start (0), the node has seen 180 values before
  // minute 3, and its 400th is in minute 6: minutes 3..6 hold cold outputs
  // and nothing earlier is ingested. They are no data (D-p), never empty,
  // and none of their outputs is returned, the warm ones in minute 6
  // included. Minutes 7 and 8 are answered.
  auto r = eval(coldFirst(400), {time(at(3), at(9) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{7, 8}));
  EXPECT_EQ(r->records.size(), 120u);
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(3), at(7) - 1}));
  EXPECT_EQ(r->stats.widenings, 1u) << "the cold bucket; then out of data";
}

TEST_F(RegionEvaluatorTest, AColdBucketInsideTheRegionSplitsTheComputedSpan) {
  // The tail of the region warm, the head cold: records 7..8, and the marker
  // ends exactly where the first warm bucket starts.
  store({{0, 10}});
  auto r = eval(coldFirst(400), {time(at(5), at(9) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{7, 8}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(5), at(7) - 1}));
}

TEST_F(RegionEvaluatorTest, ColdBucketsBetweenWarmOnesAreCutOutOfTheComputedSpan) {
  // Values 301..399 cold: minutes 5 and 6 (values 301..420) hold cold
  // outputs, minutes 3, 4, 7 and 8 do not. Widened to the run's start, they
  // stay cold: one marker exactly over them, records on both sides.
  store({{0, 10}});
  auto r = eval(coldFirst(400, 300), {time(at(3), at(9) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{3, 4, 7, 8}));
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(5), at(7) - 1}));
}

// ---------------------------------------------------------------------------
// The second ledger read, after the replay's last record (ENC-1914, krn
// ENC-1902 option A)
// ---------------------------------------------------------------------------
//
// coldFirst(50, 40) under a Filter `value < cut`: the node's outputs 41..49 of
// the replay are cold, and the n-th second after kT0 trades at n + 1. Over the
// region's one minute, the Filter passes the first 30 values (all warm) and
// drops the rest, the cold ones among them, with nothing passed after: no
// output carries the silence, every returned output is warm, and only the
// ledger read after the last record shows it.
std::string coldDroppedLast(std::int64_t minute) {
  const std::int64_t cut = minute * 60 + 31;   // passes prices minute*60+1 .. +30
  return R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":50,"coldFrom":40},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},)" +
         std::to_string(cut) + "]}}]}";
}

TEST_F(RegionEvaluatorTest, AFilterSilenceSeenOnlyAfterTheLastRecordWidens) {
  // Three windows; the region is minute 25. Replayed from 25m (no span), the
  // lower-edge read is satisfied and the cold drops come after it: the end
  // read is pending, so the start moves to 20m. There the cold outputs are
  // minute 20's, passed (prices below the cut), and both reads are satisfied.
  store({{0, 10}, {10, 20}, {20, 30}});
  auto r = eval(coldDroppedLast(25), {time(at(25), at(26) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{25}));
  EXPECT_EQ(r->records.size(), 30u);
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  EXPECT_EQ(r->stats.widenings, 1u) << "the end read, not the bit, widened it";
  EXPECT_EQ(r->stats.engines, 2u);
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, AFilterSilenceStillPendingWhenTheDataRunsOutIsNotIngested) {
  // The run starts at 20m, the region's own minute: nothing to widen to, and
  // the end read is still pending. The region is no data (D-p, D-s (ii)),
  // never the 30 warm-looking outputs the Filter passed before the silence.
  store({{20, 30}});
  auto r = eval(coldDroppedLast(20), {time(at(20), at(21) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_TRUE(r->records.empty());
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(20), at(21) - 1}));
  EXPECT_EQ(r->stats.widenings, 0u);
}

// ENC-1933: what one request answers for each minute of [lo, hi] (minutes
// after kT0): "no data" when a not-ingested range covers it, else every
// emission's value, warm bit, event time and watermark, in order ("" when
// computed and empty).
std::map<std::int64_t, std::string> answerByMinute(const RegionResult& r, std::int64_t lo,
                                                   std::int64_t hi) {
  std::map<std::int64_t, std::string> out;
  for (std::int64_t m = lo; m <= hi; ++m) {
    const std::int64_t b = at(m);
    const bool none = std::any_of(r.notIngested.begin(), r.notIngested.end(),
                                  [&](const EventTimeRange& n) { return n.lo <= b && b <= n.hi; });
    out[m] = none ? "no data" : "";
  }
  for (const auto& rec : r.records) {
    const std::int64_t m = (rec.key.at(0).i64 - kT0) / kMinNs;
    if (m < lo || m > hi) continue;
    const double* v = std::get_if<double>(&rec.value.value);
    out[m] += std::to_string(v ? *v : -1.0) + (rec.value.warm ? "w" : "c") + "@" +
              std::to_string(rec.value.eventTimeNs) + "/" +
              std::to_string(rec.value.watermarkNs) + ";";
  }
  return out;
}

// The upper-edge case ENC-1914 documented (RegionEvaluator.hpp 5b). One run
// from 20m; the node's outputs 181..189 are cold (prices 1381..1389, minute
// 23), and the Filter passes prices below 1381 only, so the silence is never
// marked on a pass and only the ledger shows it.
const char* kSilenceAtMinute23 =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":190,"coldFrom":180},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},1381]}}]})";

TEST_F(RegionEvaluatorTest, AnEndSilenceIsPinnedToItsBucketWhateverTheRequestWidth) {
  // Before ENC-1933 the wide request read the silence and answered its whole
  // segment no data, while the narrow one answered minute 20. Now the ledger
  // is read before every message: the first cold drop (23:00) fails the next
  // check, so the silence is in minute 23, and a value dropped there may
  // belong to minute 22 (the last key emitted before it). Minutes 20 and 21
  // keep their answers.
  store({{20, 30}});
  auto narrow = eval(kSilenceAtMinute23, {time(at(20), at(21) - 1)});
  ASSERT_TRUE(narrow.ok()) << narrow.status().ToString();
  EXPECT_EQ(minutes(*narrow), (std::set<std::int64_t>{20})) << "replayed to 22m: no silence";
  EXPECT_TRUE(narrow->notIngested.empty());

  store({{20, 30}});
  auto wide = eval(kSilenceAtMinute23, {time(at(20), at(25) - 1)});
  ASSERT_TRUE(wide.ok()) << wide.status().ToString();
  ASSERT_FALSE(wide->unfillable);
  EXPECT_EQ(minutes(*wide), (std::set<std::int64_t>{20, 21}));
  for (const auto& rec : wide->records) EXPECT_TRUE(rec.value.warm);
  ASSERT_EQ(wide->notIngested.size(), 1u);
  EXPECT_EQ(wide->notIngested[0], (EventTimeRange{at(22), at(25) - 1}));
  EXPECT_EQ(answerByMinute(*wide, 20, 20), answerByMinute(*narrow, 20, 20))
      << "the shared bucket, byte for byte";
}

TEST_F(RegionEvaluatorTest, EveryRequestFromTheRunStartAgreesOnEverySharedBucket) {
  // The acceptance sweep for the upper edge: [20m, h] for every h from 20m to
  // 24m. Each pair of requests answers each minute they share identically.
  std::vector<std::map<std::int64_t, std::string>> answers;
  for (std::int64_t h = 20; h <= 24; ++h) {
    store({{20, 30}});
    auto r = eval(kSilenceAtMinute23, {time(at(20), at(h + 1) - 1)});
    ASSERT_TRUE(r.ok()) << r.status().ToString();
    answers.push_back(answerByMinute(*r, 20, h));
  }
  for (std::size_t i = 0; i < answers.size(); ++i) {
    for (std::size_t j = i + 1; j < answers.size(); ++j) {
      for (const auto& [m, a] : answers[i]) {
        EXPECT_EQ(answers[j].at(m), a) << "minute " << m << ": [20, " << 20 + i << "] vs [20, "
                                       << 20 + j << "]";
      }
    }
  }
  EXPECT_NE(answers.back().at(21), "no data");
  EXPECT_EQ(answers.back().at(22), "no data");
}

TEST_F(RegionEvaluatorTest, ASilenceAfterADataGapIsPinnedToTheMessageThatRaisedIt) {
  // From the ENC-1933 review. One run [20m, 40m) with trades only in [20m,
  // 22m) and [30m, 40m). The node's outputs 122..124 are cold (30:01-30:03,
  // prices 1802..1804) and the Filter passes prices below 1802: at 30:00 it
  // passes 1801 (warm, key 30), then drops the cold ones. A narrow request
  // hands its last bucket on at 30:00 and stops before the drops; a wide one
  // reads them. Read only at bucket boundaries, the last key before the
  // failing check was minute 21's (before the gap), and the wide answers made
  // minutes 21..29 no data where the narrow ones answered. Read before every
  // message, the last key before the drop is 30's: every request agrees.
  const char* tree =
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":125,"coldFrom":121},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},1802]}}]})";
  auto gapStore = [&] {
    WindowedL1Store& s = store({});
    s.windows = {Interval{at(20), at(40)}};
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(20), at(22)));
    s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(30), at(40)));
  };
  std::map<std::int64_t, std::map<std::int64_t, std::string>> answers;
  for (const std::int64_t h : {21, 25, 29, 30, 35}) {
    gapStore();
    auto r = eval(tree, {time(at(20), at(h + 1) - 1)});
    ASSERT_TRUE(r.ok()) << r.status().ToString();
    ASSERT_FALSE(r->unfillable);
    answers[h] = answerByMinute(*r, 20, h);
  }
  for (const auto& [h1, a1] : answers) {
    for (const auto& [h2, a2] : answers) {
      if (h2 <= h1) continue;
      for (const auto& [m, a] : a1) {
        EXPECT_EQ(a2.at(m), a) << "minute " << m << ": [20, " << h1 << "] vs [20, " << h2 << "]";
      }
    }
  }
  EXPECT_NE(answers.at(35).at(21), "no data");
  EXPECT_EQ(answers.at(35).at(25), "") << "ingested and quiet: empty";
  EXPECT_EQ(answers.at(35).at(30), "no data");
}

// The lower-edge case: a split's child is built on the first value, after
// a lower-edge read at the run's start.
const char* kChildBuiltAtTheRunStart =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}}]})";

TEST_F(RegionEvaluatorTest, ALowerEdgeSilenceIsPinnedToItsBucketWhateverTheRequestWidth) {
  // Starting at 25m the region widens to 20m and the child is built before its
  // edge. Starting at 20m there is nothing to widen to: before ENC-1933 the
  // whole region was no data. Now the check at 21m fails, so minute 20 is no
  // data and the rest (21m on) is evaluated as a region of its own, which
  // widens to 20m exactly as the narrow request did.
  store({{20, 30}});
  auto narrow = eval(kChildBuiltAtTheRunStart, {time(at(25), at(26) - 1)});
  ASSERT_TRUE(narrow.ok()) << narrow.status().ToString();
  EXPECT_EQ(minutes(*narrow), (std::set<std::int64_t>{25}));
  EXPECT_EQ(narrow->stats.widenings, 1u);
  EXPECT_TRUE(narrow->notIngested.empty());

  store({{20, 30}});
  auto wide = eval(kChildBuiltAtTheRunStart, {time(at(20), at(26) - 1)});
  ASSERT_TRUE(wide.ok()) << wide.status().ToString();
  ASSERT_FALSE(wide->unfillable);
  EXPECT_EQ(minutes(*wide), (std::set<std::int64_t>{21, 22, 23, 24, 25}));
  ASSERT_EQ(wide->notIngested.size(), 1u);
  EXPECT_EQ(wide->notIngested[0], (EventTimeRange{at(20), at(21) - 1}));
  EXPECT_EQ(answerByMinute(*wide, 25, 25), answerByMinute(*narrow, 25, 25))
      << "the shared bucket, byte for byte";
}

TEST_F(RegionEvaluatorTest, EveryRequestAgreesOnEverySharedBucketAtTheLowerEdge) {
  // The acceptance sweep for the lower edge: every [l, h] inside 20m..25m.
  std::map<std::pair<std::int64_t, std::int64_t>, std::map<std::int64_t, std::string>> answers;
  for (std::int64_t l = 20; l <= 25; ++l) {
    for (std::int64_t h = l; h <= 25; ++h) {
      store({{20, 30}});
      auto r = eval(kChildBuiltAtTheRunStart, {time(at(l), at(h + 1) - 1)});
      ASSERT_TRUE(r.ok()) << r.status().ToString();
      answers[{l, h}] = answerByMinute(*r, l, h);
    }
  }
  // Each minute's answer equals the one-minute request's.
  for (const auto& [range, ans] : answers) {
    for (const auto& [m, a] : ans) {
      EXPECT_EQ(a, answers.at({m, m}).at(m))
          << "minute " << m << " of [" << range.first << ", " << range.second << "]";
    }
  }
  EXPECT_EQ(answers.at({20, 20}).at(20), "no data");
  for (std::int64_t m = 21; m <= 25; ++m) EXPECT_NE(answers.at({m, m}).at(m), "no data") << m;
}

TEST_F(RegionEvaluatorTest, AFilterSilenceMarkedOnALaterPassNeedsNoEndRead) {
  // Control: the same cold band, but the Filter passes the values above 1230
  // instead, the cold ones (1241..1249) among them. A cold value it passes is
  // carried by the bit (ENC-1901), not left as a silence for the end read.
  store({{20, 30}});
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":50,"coldFrom":40},{"type":"Filter","when":{"op":"gt","args":[{"ref":"value"},1230]}}]})",
      {time(at(20), at(21) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  // Prices 1241..1249 are cold and passed: minute 20 is cold, and with no
  // data before it, no data.
  EXPECT_TRUE(r->records.empty());
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(20), at(21) - 1}));
}

TEST_F(RegionEvaluatorTest, AGroupSplitChildBuiltAfterTheLowerEdgeWidens) {
  // No span: replayed from 25m, the split builds its child on minute 25's
  // first value, after the lower-edge read answered satisfied. Only the end
  // read sees it; widened to 20m the child is built before the edge.
  store({{0, 10}, {10, 20}, {20, 30}});
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}}]})",
      {time(at(25), at(26) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{25}));
  EXPECT_EQ(r->records.size(), 60u);
  EXPECT_EQ(r->stats.widenings, 1u);
  EXPECT_TRUE(r->notIngested.empty());
}

// The default 1-minute OHLC shape of the ENC-1792 demo (window, then Pack on
// bucket close). With no record in the minute before the region, the window's
// first bucket would be the region's first: the bit (that first bucket is
// cold) widens it here, the planned record count being 0 for a raw lastPrice
// under a TumblingWindow (krn-common ENC-1905), and the widened answer is the one computed
// from all the history at once.
std::string windowThenPack() {
  return R"({"streamKey":"FILL","field":"lastPrice","emit":"onBucketClose","pipeline":[{"type":"Let","bindings":{"w":{"type":"TumblingWindow","periodMs":60000}},"body":{"type":"Pack","fields":{)"
         R"("o":{"type":"Chain","stages":[{"type":"Ref","name":"w"},{"type":"VectorReducer","fn":"first"}]},)"
         R"("c":{"type":"Chain","stages":[{"type":"Ref","name":"w"},{"type":"VectorReducer","fn":"last"}]}}}}]})";
}

TEST_F(RegionEvaluatorTest, TheDemoOhlcShapeWidenedEqualsAllTheHistory) {
  // Recorded [0, 30m) as three windows; no trade in [19m, 20m).
  WindowedL1Store& s = store({});
  s.windows = {Interval{at(0), at(10)}, Interval{at(10), at(20)}, Interval{at(20), at(30)}};
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(19)));
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(20), at(30)));
  auto r = eval(windowThenPack(), {time(at(20), at(23) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{20, 21, 22}));
  EXPECT_TRUE(r->notIngested.empty());
  EXPECT_EQ(r->stats.widenings, 1u);
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
  FillRequest fr;
  fr.reqId = "w";
  const auto widened = encodeFillReply(fr, *r, 1000);

  WindowedL1Store& s2 = store({});
  s2.windows = {Interval{at(0), at(30)}};
  s2.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(0), at(19)));
  s2.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(20), at(30)));
  auto full = eval(windowThenPack(), {time(at(20), at(23) - 1)});
  ASSERT_TRUE(full.ok()) << full.status().ToString();
  EXPECT_EQ(encodeFillReply(fr, *full, 1000), widened) << "byte for byte";
}

TEST_F(RegionEvaluatorTest, TheDemoOhlcShapeColdToTheRunStartIsNotIngested) {
  // Recorded [0, 30m) but no trade before 20m: minute 20 is the window's
  // first bucket however far back the replay starts. No data, not empty.
  // (An end-to-end check of the demo shape: the planned record count is 0
  // here (krn-common ENC-1905), so the bit answers minute 20; the coldFirst
  // tests above isolate the bit with a count-free node.)
  WindowedL1Store& s = store({});
  s.windows = {Interval{at(0), at(30)}};
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(20), at(30)));
  auto r = eval(windowThenPack(), {time(at(20), at(23) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable) << (r->refusals.empty() ? "" : r->refusals.front());
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{21, 22}));
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(20), at(21) - 1}));
  for (const auto& rec : r->records) EXPECT_TRUE(rec.value.warm);
}

// ---------------------------------------------------------------------------
// Unfillable
// ---------------------------------------------------------------------------

// krn-common ENC-1894 (pinned with ENC-1906): `ob.*` is replayable, so a tree
// reading the book is no longer refused. This store holds trades only, so no
// book history is ingested for it: the region is not ingested, never answered
// from the trades table (D-i: one table per tree) and never an error.
TEST_F(RegionEvaluatorTest, ATreeReadingTheBookIsFillableAndNeverReadsTrades) {
  store({{0, 30}});
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","node":{"type":"BucketTime","ms":60000,"child":{"type":"AtomicAccessor","streamKey":"FILL","field":"ob.best.bid.price"}}})",
      {time(at(10), at(15) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_FALSE(r->unfillable);
  EXPECT_TRUE(r->refusals.empty()) << r->refusals.front();
  EXPECT_TRUE(r->records.empty());
  EXPECT_EQ(r->stats.rows, 0u) << "no trade row replayed for a book tree";
  ASSERT_EQ(r->notIngested.size(), 1u);
  EXPECT_EQ(r->notIngested[0], (EventTimeRange{at(10), at(15) - 1}));
}

TEST_F(RegionEvaluatorTest, ATreeWithAnAggregateIsUnfillable) {
  store({{0, 30}});
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","node":{"type":"Aggregate","arity":2,"fn":"sum","inputs":[{"type":"Listener","streamKey":"FILL","field":"lastPrice"},{"type":"Listener","streamKey":"FILL","field":"volume"}]}})",
      {});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
}

TEST_F(RegionEvaluatorTest, ATreeWithNoEventTimeKeyIsUnfillable) {
  store({{0, 30}});
  auto r = eval(R"({"streamKey":"FILL","field":"lastPrice"})", {});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
  ASSERT_EQ(r->refusals.size(), 1u);
  EXPECT_NE(r->refusals[0].find("event-time key"), std::string::npos) << r->refusals[0];
}

TEST_F(RegionEvaluatorTest, ANodeThatDeclaresWarmupReportingButNeverReportsIsUnfillable) {
  store({{0, 30}});
  auto r = eval(testBucket("FillTestSilent", 0), {time(at(10), at(11) - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
  ASSERT_EQ(r->refusals.size(), 1u);
  EXPECT_NE(r->refusals[0].find("FillTestSilent"), std::string::npos) << r->refusals[0];
}

TEST_F(RegionEvaluatorTest, ASecondEngineInTheProcessIsAStatusNotAnException) {
  store({{0, 30}});
  ReplaySource held(ReplaySource::Options{});   // another evaluation's engine
  auto r = eval(windowMax(), {time(at(10), at(11) - 1)});
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(r.status().IsInvalid()) << r.status().ToString();
  EXPECT_NE(r.status().ToString().find("one evaluation at a time"), std::string::npos);
}

// ---------------------------------------------------------------------------
// (H): a second, plugin-declared ORDERED key, from the ENC-1834 carrier
// (ENC-1876)
// ---------------------------------------------------------------------------
//
// `FillTestPriced` buckets by event time (1 minute) and declares `price`
// (FLOAT64, grid 0.25) beside it, stamping each value's trade price. The n-th
// second after kT0 trades at n + 1 dollars, so over minutes [10, 15) the
// prices are 601..900, one record each, and price p is keyed to the minute of
// second p - 1.

namespace {

RegionKeyRange price(double lo, double hi) {
  return RegionKeyRange{"price", OutputKeyScalar::ofFloat64(lo), OutputKeyScalar::ofFloat64(hi)};
}

// Every record's key tuple as (minute after kT0, price), checking the tuple's
// shape on the way.
std::set<std::pair<std::int64_t, double>> timePrice(const RegionResult& r) {
  std::set<std::pair<std::int64_t, double>> out;
  for (const auto& rec : r.records) {
    EXPECT_EQ(rec.key.size(), 2u);
    if (rec.key.size() != 2) continue;
    EXPECT_EQ(rec.key[0].arm, OutputKeyScalar::Arm::Int64);
    EXPECT_EQ(rec.key[1].arm, OutputKeyScalar::Arm::Float64);
    out.emplace((rec.key[0].i64 - kT0) / kMinNs, rec.key[1].f64);
  }
  return out;
}

// The (minute, price) tuples for the prices [from, to].
std::set<std::pair<std::int64_t, double>> expectedPrices(int from, int to) {
  std::set<std::pair<std::int64_t, double>> out;
  for (int p = from; p <= to; ++p) out.emplace((p - 1) / 60, double(p));
  return out;
}

const char* kPriced =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestPriced","periodMs":60000,"tick":0.25}]})";

}  // namespace

TEST_F(RegionEvaluatorTest, HShapedTreeFilteredToAPriceSubRangeReturnsExactlyTheKeysInRange) {
  store({{0, 30}});
  auto r = eval(kPriced, {time(at(10), at(15) - 1), price(700.0, 750.0)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable);
  ASSERT_EQ(r->keys.size(), 2u);
  EXPECT_TRUE(r->keys[0].eventTime);
  EXPECT_EQ(r->keys[1].name, "price");
  EXPECT_EQ(r->keys[1].kind, OutputKey::Kind::Ordered);
  EXPECT_EQ(r->keys[1].dtype, OutputKey::Dtype::Float64);

  // Exactly the keys in range: prices 700..750, at their own minutes (11, 12).
  EXPECT_EQ(timePrice(*r), expectedPrices(700, 750));
  EXPECT_EQ(r->records.size(), 51u) << "one emission per value, none dropped or duplicated";
  // A price key outside the range never returns.
  for (const auto& rec : r->records) {
    EXPECT_GE(rec.key[1].f64, 700.0);
    EXPECT_LE(rec.key[1].f64, 750.0);
  }
  // The price range filters outputs only: the event-time range was computed
  // whole, so nothing in it is not-ingested.
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, HShapedTreeWithAnUnboundedPriceRangeReturnsEveryKey) {
  store({{0, 30}});
  // Not named: the key's whole range (D-l).
  auto unnamed = eval(kPriced, {time(at(10), at(15) - 1)});
  ASSERT_TRUE(unnamed.ok()) << unnamed.status().ToString();
  EXPECT_EQ(timePrice(*unnamed), expectedPrices(601, 900));
  EXPECT_EQ(unnamed->records.size(), 300u);

  // Named with the widest finite bounds: the same answer.
  const double big = std::numeric_limits<double>::max();
  auto widest = eval(kPriced, {time(at(10), at(15) - 1), price(-big, big)});
  ASSERT_TRUE(widest.ok()) << widest.status().ToString();
  EXPECT_EQ(timePrice(*widest), expectedPrices(601, 900));
  EXPECT_EQ(widest->records.size(), 300u);
}

TEST_F(RegionEvaluatorTest, HShapedTreeKeepsAPriceBucketStraddlingAnEdge) {
  store({{0, 30}});
  // The ruling on ENC-1774 (option 1) for any gridded key: [700, 700.25)
  // overlaps [700.1, 749.9] and is kept; [750, 750.25) starts above hi.
  auto r = eval(kPriced, {time(at(10), at(15) - 1), price(700.1, 749.9)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(timePrice(*r), expectedPrices(700, 749));
}

TEST_F(RegionEvaluatorTest, ADeclaredKeyWithNoValueOnAnOutputIsAFinding) {
  store({{0, 30}});
  // Declares `price`, never stamps it: krn's Responder sends the value with
  // no key values, and the evaluator neither drops nor keeps it.
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestUnpriced","periodMs":60000}]})",
      {time(at(10), at(11) - 1)});
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(isFinding(r.status())) << r.status().ToString();
  EXPECT_NE(r.status().ToString().find("'time'"), std::string::npos)
      << "the Responder sends no key values at all, so the first declared key is named: "
      << r.status().ToString();
}

// ---------------------------------------------------------------------------
// Malformed requests
// ---------------------------------------------------------------------------

TEST_F(RegionEvaluatorTest, MalformedRangesAreRefused) {
  store({{0, 30}});
  EXPECT_TRUE(eval(windowMax(), {RegionKeyRange{"nope", OutputKeyScalar::ofInt64(0),
                                                 OutputKeyScalar::ofInt64(1)}})
                  .status()
                  .IsInvalid());
  EXPECT_TRUE(eval(windowMax(), {time(at(2), at(1))}).status().IsInvalid()) << "lo > hi";
  EXPECT_TRUE(eval(windowMax(), {time(at(1), at(2)), time(at(1), at(2))}).status().IsInvalid())
      << "a key named twice";
  EXPECT_TRUE(eval(windowMax(), {RegionKeyRange{"time", OutputKeyScalar::ofFloat64(1.0),
                                                 OutputKeyScalar::ofFloat64(2.0)}})
                  .status()
                  .IsInvalid())
      << "a FLOAT64 bound on an INT64 key";
}

TEST(RegionEvaluatorKeys, TheFilterKeepsABucketWhoseSpanOverlapsTheRange) {
  constexpr std::int64_t g = 60;
  // [lo, hi] = [100, 200]. Buckets [40, 100) and [200, 260) sit on its edges.
  EXPECT_FALSE(regionKeepsBucket(40, g, 100, 200)) << "ends exactly at lo";
  EXPECT_TRUE(regionKeepsBucket(41, g, 100, 200)) << "straddles lo";
  EXPECT_TRUE(regionKeepsBucket(100, g, 100, 200));
  EXPECT_TRUE(regionKeepsBucket(200, g, 100, 200)) << "starts at hi";
  EXPECT_FALSE(regionKeepsBucket(201, g, 100, 200));
  EXPECT_TRUE(regionKeepsBucket(kI64Min, g, kI64Min, kI64Max)) << "no overflow at the ends";
  EXPECT_TRUE(regionKeepsBucket(kI64Max - g, g, kI64Min, kI64Max));
}

TEST(RegionEvaluatorKeys, EveryKeyIsReadFromTheCarrierByNameInItsDtype) {
  OutputKey p;
  p.name  = "price";
  p.dtype = OutputKey::Dtype::Float64;
  p.kind  = OutputKey::Kind::Ordered;
  const std::vector<OutputKey> keys{OutputKey::eventTimeBucket(60000), p};
  StreamValue sv;
  sv.bucketStartMs = 1'793'059'260'000LL;   // never read: the carrier is
  // In the carrier's own order, which need not be the declared one.
  sv.keys = {KeyValue{"price", OutputKeyScalar::ofFloat64(700.25)},
             KeyValue{"time", OutputKeyScalar::ofInt64(1'793'059'200'000'000'000LL)}};
  auto k = readOutputKey(keys, sv);
  ASSERT_TRUE(k.ok()) << k.status().ToString();
  ASSERT_EQ(k->size(), 2u);
  EXPECT_EQ((*k)[0], OutputKeyScalar::ofInt64(1'793'059'200'000'000'000LL));
  EXPECT_EQ((*k)[1], OutputKeyScalar::ofFloat64(700.25));

  StreamValue missing = sv;
  missing.keys.pop_back();
  auto m = readOutputKey(keys, missing);
  ASSERT_FALSE(m.ok());
  EXPECT_TRUE(isFinding(m.status())) << m.status().ToString();
  EXPECT_NE(m.status().ToString().find("'time'"), std::string::npos) << m.status().ToString();

  StreamValue wrongArm = sv;
  wrongArm.keys[0].value = OutputKeyScalar::ofInt64(700);
  EXPECT_TRUE(isFinding(readOutputKey(keys, wrongArm).status())) << "INT64 on a FLOAT64 key";

  StreamValue nan = sv;
  nan.keys[0].value = OutputKeyScalar::ofFloat64(std::numeric_limits<double>::quiet_NaN());
  EXPECT_TRUE(isFinding(readOutputKey(keys, nan).status())) << "a non-finite FLOAT64";
}

TEST(RegionEvaluatorKeys, TheFilterForAnyOrderedKeyIsInItsOwnDtype) {
  OutputKey f;
  f.name  = "price";
  f.dtype = OutputKey::Dtype::Float64;
  f.kind  = OutputKey::Kind::Ordered;
  const auto F = OutputKeyScalar::ofFloat64;
  // Ungridded: a point in [lo, hi].
  EXPECT_FALSE(regionKeepsKey(f, F(9.99), F(10), F(20)));
  EXPECT_TRUE(regionKeepsKey(f, F(10), F(10), F(20)));
  EXPECT_TRUE(regionKeepsKey(f, F(20), F(10), F(20)));
  EXPECT_FALSE(regionKeepsKey(f, F(20.01), F(10), F(20)));
  // Gridded 0.25: the bucket [v, v + 0.25) overlaps [lo, hi].
  f.grid = F(0.25);
  EXPECT_FALSE(regionKeepsKey(f, F(9.75), F(10), F(20))) << "ends exactly at lo";
  EXPECT_TRUE(regionKeepsKey(f, F(9.75), F(9.9), F(20))) << "straddles lo";
  EXPECT_TRUE(regionKeepsKey(f, F(20), F(10), F(20))) << "starts at hi";
  EXPECT_FALSE(regionKeepsKey(f, F(20.25), F(10), F(20)));
  // A grid below the float spacing at v (v + grid rounds to v): a bucket
  // starting exactly at lo is still kept.
  EXPECT_TRUE(regionKeepsKey(f, F(1e16), F(1e16), F(2e16)));

  OutputKey i;
  i.name  = "level";
  i.dtype = OutputKey::Dtype::Int64;
  i.kind  = OutputKey::Kind::Ordered;
  const auto I = OutputKeyScalar::ofInt64;
  EXPECT_FALSE(regionKeepsKey(i, I(9), I(10), I(20)));
  EXPECT_TRUE(regionKeepsKey(i, I(10), I(10), I(20)));
  EXPECT_FALSE(regionKeepsKey(i, I(21), I(10), I(20)));
  i.grid = I(5);
  EXPECT_TRUE(regionKeepsKey(i, I(6), I(10), I(20))) << "[6, 11) straddles lo";
  EXPECT_FALSE(regionKeepsKey(i, I(5), I(10), I(20))) << "[5, 10) ends at lo";
}

// ===== REVIEW (temporary) =====
namespace {
std::map<std::int64_t, std::string> valByMinute(const RegionResult& r, std::int64_t lo, std::int64_t hi) {
  std::map<std::int64_t, std::string> out;
  for (std::int64_t m = lo; m <= hi; ++m) {
    const std::int64_t b = at(m);
    const bool none = std::any_of(r.notIngested.begin(), r.notIngested.end(),
                                  [&](const EventTimeRange& n) { return n.lo <= b && b <= n.hi; });
    out[m] = none ? "ND" : "";
  }
  for (const auto& rec : r.records) {
    const std::int64_t m = (rec.key.at(0).i64 - kT0) / kMinNs;
    if (m < lo || m > hi) continue;
    const double* v = std::get_if<double>(&rec.value.value);
    out[m] += std::to_string(v ? *v : -1.0) + (rec.value.warm ? "w" : "c") + ";";
  }
  return out;
}
// k messages per second at the same ts (distinct seq), prices distinct.
std::vector<TickRecord> tradesSameTs(SymbolTable& syms, SymbolTable& venues, std::int64_t from,
                                     std::int64_t to, int k, int rowsPerMsg = 1) {
  std::vector<TickRecord> v;
  for (std::int64_t t = from; t < to; t += kSecNs) {
    for (int j = 0; j < k; ++j) {
      for (int r = 0; r < rowsPerMsg; ++r) {
        TickRecord rec;
        rec.header.tsEventNs = t;
        rec.header.tsRecvNs = t;
        rec.header.providerSeq = static_cast<std::uint64_t>((t - kT0) / kSecNs) * 10 + j + 1;
        rec.header.symbolId = syms.intern("FILL");
        rec.header.venueId = venues.intern("XNAS");
        rec.kind = RecordKind::Trade;
        rec.price = (((t - kT0) / kSecNs) * 10 + j * 3 + r + 1) * 1'000'000'000LL;
        rec.size = 100 + r;
        v.push_back(rec);
      }
    }
  }
  return v;
}
}  // namespace

class ReviewSweep : public RegionEvaluatorTest {
protected:
  using Loader = std::function<void()>;
  void sweep(const std::string& tree, const std::string& truthTree, Loader load, std::int64_t lo,
             std::int64_t hi, bool lowerToo = true) {
    std::map<std::int64_t, std::string> tv;
    if (!truthTree.empty()) {
      load();
      auto truth = eval(truthTree, {time(at(lo), at(hi + 1) - 1)});
      ASSERT_TRUE(truth.ok());
      tv = valByMinute(*truth, lo, hi);
    }
    std::map<std::pair<std::int64_t, std::int64_t>, std::map<std::int64_t, std::string>> answers;
    for (std::int64_t l = lo; l <= (lowerToo ? hi : lo); ++l) {
      for (std::int64_t h = l; h <= hi; ++h) {
        load();
        auto r = eval(tree, {time(at(l), at(h + 1) - 1)});
        ASSERT_TRUE(r.ok()) << r.status().ToString();
        ASSERT_FALSE(r->unfillable);
        answers[{l, h}] = valByMinute(*r, l, h);
      }
    }
    int wrong = 0, width = 0;
    const auto ref = [&](std::int64_t m) { return lowerToo ? answers.at({m, m}).at(m) : answers.at({lo, hi}).at(m); };
    for (const auto& [range, ans] : answers) {
      for (const auto& [m, a] : ans) {
        if (!truthTree.empty() && a != "ND" && a != tv.at(m)) {
          if (wrong++ < 5)
            ADD_FAILURE() << "WRONG DATA minute " << m << " of [" << range.first << "," << range.second
                          << "]: got '" << a.substr(0, 80) << "' truth '" << tv.at(m).substr(0, 80) << "'";
        }
        if (a != ref(m)) {
          if (width++ < 5)
            ADD_FAILURE() << "WIDTH minute " << m << " of [" << range.first << "," << range.second
                          << "]: '" << a.substr(0, 80) << "' vs ref '" << ref(m).substr(0, 80) << "'";
        }
      }
    }
    std::string summary;
    for (std::int64_t m = lo; m <= hi; ++m) { auto x = ref(m); summary += std::to_string(m) + ":" + (x=="ND"?"ND":x.empty()?"empty":"data") + " "; }
    std::cout << "ref answers: " << summary << "\nwrong=" << wrong << " width=" << width << "\n";
  }
};

const char* kSplitWindow =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"Chain","stages":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]}}]})";
const char* kWindowOnly =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})";
const char* kSplitRaw =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}}]})";
const char* kRaw =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}]})";
const char* kGapSilence =
    R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":125,"coldFrom":121},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},1802]}}]})";

#define GAPSTORE(a,b,c,d) [&] { WindowedL1Store& s = store({}); s.windows = {Interval{at(20), at(40)}}; \
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(a), at(b))); \
  s.addTrades(tradesEverySecond(syms(), venues(), "FILL", at(c), at(d))); }

TEST_F(ReviewSweep, SplitRawWholeRun) { sweep(kSplitRaw, kRaw, [&] { store({{20, 30}}); }, 20, 29); }
TEST_F(ReviewSweep, SplitWindowWholeRun) { sweep(kSplitWindow, kWindowOnly, [&] { store({{20, 30}}); }, 20, 29); }
TEST_F(ReviewSweep, SplitWindowGapAtRunStart) { sweep(kSplitWindow, kWindowOnly, GAPSTORE(24, 28, 28, 32), 21, 31); }
TEST_F(ReviewSweep, SplitWindowGapInside) { sweep(kSplitWindow, kWindowOnly, GAPSTORE(23, 25, 28, 32), 21, 31); }
TEST_F(ReviewSweep, SplitRawGapInside) { sweep(kSplitRaw, kRaw, GAPSTORE(23, 25, 28, 32), 20, 31); }
// upper-edge only (synthetic cold counting depends on the replay start)
TEST_F(ReviewSweep, GapSilenceUpper) { sweep(kGapSilence, "", GAPSTORE(20, 22, 30, 40), 20, 36, false); }
TEST_F(ReviewSweep, GapSilenceUpperAllH) {
  // every [20,h] vs [20,36]
  sweep(kGapSilence, "", GAPSTORE(20, 22, 30, 40), 20, 36, false);
}
// several messages at one ts: 3 per second
#define SAMETS(k, rows) [&] { WindowedL1Store& s = store({}); s.windows = {Interval{at(20), at(40)}}; \
  s.addTrades(tradesSameTs(syms(), venues(), at(20), at(22), k, rows)); \
  s.addTrades(tradesSameTs(syms(), venues(), at(30), at(40), k, rows)); }
TEST_F(ReviewSweep, SplitRawSameTs) { sweep(kSplitRaw, kRaw, SAMETS(3, 1), 20, 34); }
TEST_F(ReviewSweep, SplitWindowSameTs) { sweep(kSplitWindow, kWindowOnly, SAMETS(3, 1), 21, 34); }
TEST_F(ReviewSweep, SplitRawMultiRowMsg) { sweep(kSplitRaw, kRaw, SAMETS(2, 3), 20, 34); }
// cold drop and pass inside one same-ts burst: 30:00 has 3 msgs, value#121 (msg 1 at 30:00) warm passes,
// #122..124 cold. Filter passes < 18003 (prices at 30:00 are 18001,18004,18007)
TEST_F(ReviewSweep, SameTsSilenceUpper) {
  const char* t = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":125,"coldFrom":121},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},18003]}}]})";
  WindowedL1Store* dummy = nullptr; (void)dummy;
  sweep(t, "", [&] { WindowedL1Store& s = store({}); s.windows = {Interval{at(20), at(40)}};
    s.addTrades(tradesSameTs(syms(), venues(), at(20), at(20) + 40 * kSecNs, 3, 1));
    s.addTrades(tradesSameTs(syms(), venues(), at(30), at(40), 3, 1)); }, 20, 36, false);
}
// pass and cold drop in ONE multi-row message (same ts, same seq)
TEST_F(ReviewSweep, OneMessageSilenceUpper) {
  const char* t = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":125,"coldFrom":121},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},18002]}}]})";
  sweep(t, "", [&] { WindowedL1Store& s = store({}); s.windows = {Interval{at(20), at(40)}};
    s.addTrades(tradesSameTs(syms(), venues(), at(20), at(20) + 120 * kSecNs, 1, 1));
    s.addTrades(tradesSameTs(syms(), venues(), at(30), at(40), 1, 3)); }, 20, 36, false);
}

// ===== REVIEW PERF (temporary) =====
TEST_F(RegionEvaluatorTest, ReviewPerf) {
  WindowedL1Store& s = store({});
  s.windows = {Interval{at(0), at(390)}};
  std::vector<TickRecord> v;
  for (std::int64_t t = at(0); t < at(390); t += kSecNs / 10) {
    TickRecord r;
    r.header.tsEventNs = t; r.header.tsRecvNs = t;
    r.header.providerSeq = static_cast<std::uint64_t>((t - kT0) / (kSecNs / 10)) + 1;
    r.header.symbolId = syms().intern("FILL"); r.header.venueId = venues().intern("XNAS");
    r.kind = RecordKind::Trade; r.price = (1000 + ((t - kT0) / kSecNs) % 97) * 1'000'000'000LL; r.size = 100;
    v.push_back(r);
  }
  s.addTrades(std::move(v));
  std::vector<std::unique_ptr<rapidjson::Document>> docs;
  std::vector<RegionRequest> reqs;
  for (const char* fn : {"first", "max", "min", "last"}) {
    docs.push_back(std::make_unique<rapidjson::Document>());
    std::string j = std::string(R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":")") + fn + R"("}]})";
    docs.back()->Parse(j.c_str());
    reqs.push_back(RegionRequest{docs.back().get(), {time(at(1), at(389) - 1)}});
  }
  for (int rep = 0; rep < 3; ++rep) {
    auto t0 = std::chrono::steady_clock::now();
    auto r = evaluateRegions(l1(), reqs, opts);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count();
    ASSERT_TRUE(r.ok());
    std::cout << "PERF ms=" << ms << " records=" << (*r)[0]->records.size() << "\n";
  }
}
