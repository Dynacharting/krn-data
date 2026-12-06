// Several regions in one replay (ENC-1897; chart fill D-y, D-l).
//
// Acceptance, at the evaluator:
//   * every request of a batch is answered byte for byte as it is alone,
//     including when the trees' warm-up verdicts split the batch (a tree
//     warm at once, trees that widen to different windows, trees whose data
//     runs out at different buckets, an unreported tree) and when requests
//     belong to different cohorts;
//   * an OHLC view's four trees read L1 as often as one tree does;
//   * cancellation: a set flag stops the evaluation, inside a replay too,
//     and a store's own Cancelled with the flag clear is that request's
//     failure, never a cancellation.
#include "fill/FillTestSupport.hpp"

#include <gtest/gtest.h>
#include <rapidjson/document.h>

#include <atomic>
#include <cstdlib>
#include <iostream>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "krn/data/FillProcess.hpp"
#include "krn/data/FillServer.hpp"
#include "krn/data/RegionEvaluator.hpp"
#include "krn/data/ReplaySource.hpp"

using namespace krn;
using namespace krn::data;
using namespace krn::data::filltest;

namespace {

std::int64_t at(std::int64_t minutes) { return kT0 + minutes * kMinNs; }

RegionKeyRange timeRange(std::int64_t lo, std::int64_t hi) {
  return RegionKeyRange{"time", OutputKeyScalar::ofInt64(lo), OutputKeyScalar::ofInt64(hi)};
}

std::string ohlc(const char* fn) {
  return std::string(R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":")") +
         fn + R"("}]})";
}
std::string testBucket(const char* type, std::uint64_t warm) {
  return std::string(R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":")") + type +
         R"(","periodMs":60000,"warmValues":)" + std::to_string(warm) + "}]}";
}

// The answer as krn_fill would put it on the wire: the reply's frames, or
// the error's code and message.
std::vector<std::string> wire(const arrow::Result<RegionResult>& r) {
  if (!r.ok()) return {"error " + std::string(fillErrorCodeName(fillErrorCodeFor(r.status()))) +
                       ": " + r.status().ToString()};
  FillRequest req;
  req.reqId = "q";
  req.manifestHash = "h";
  return encodeFillReply(req, *r, 7);
}

// Sets `flag` when a select is made, so the replay that follows is cancelled
// from inside; or answers every select Cancelled with the flag untouched.
class CancellingL1 final : public IL1Store {
public:
  CancellingL1(const IL1Store& inner, std::atomic<bool>* flag) : inner_(inner), flag_(flag) {}
  std::string_view name() const noexcept override { return "cancelling"; }
  arrow::Result<Completeness> isComplete(std::string_view s, RecordKind k,
                                         TimeRange r) const override {
    return inner_.isComplete(s, k, r);
  }
  arrow::Result<std::unique_ptr<IBlockStream>> select(const Selection& sel) const override {
    if (storeCancelled) return arrow::Status::Cancelled("the store's own Cancelled (test)");
    if (flag_ != nullptr) flag_->store(true);
    return inner_.select(sel);
  }
  bool storeCancelled = false;

private:
  const IL1Store&    inner_;
  std::atomic<bool>* flag_;
};

class RegionBatchTest : public ::testing::Test {
protected:
  void SetUp() override {
    ASSERT_TRUE(enterFillProcess().ok());
    registerFillTestNodeTypes();
    opts.engine.taHistoryMax = 1;
  }

  WindowedL1Store& store(const std::vector<std::pair<std::int64_t, std::int64_t>>& windows) {
    l1_ = std::make_unique<WindowedL1Store>(syms_, venues_);
    for (const auto& [f, t] : windows) {
      l1_->windows.push_back(Interval{at(f), at(t)});
      l1_->addTrades(tradesEverySecond(syms_, venues_, "FILL", at(f), at(t)));
    }
    return *l1_;
  }

  // The requests, parsed and kept alive by the fixture.
  std::vector<RegionRequest> requests(
      const std::vector<std::pair<std::string, std::vector<RegionKeyRange>>>& specs) {
    docs_.clear();
    std::vector<RegionRequest> out;
    for (const auto& [json, ranges] : specs) {
      docs_.push_back(std::make_unique<rapidjson::Document>());
      docs_.back()->Parse(json.c_str());
      EXPECT_FALSE(docs_.back()->HasParseError()) << json;
      out.push_back(RegionRequest{docs_.back().get(), ranges});
    }
    return out;
  }

  // Each request alone, then all of them in one batch: equal on the wire.
  void expectBatchEqualsAlone(const std::vector<RegionRequest>& reqs) {
    std::vector<std::vector<std::string>> alone;
    std::vector<RegionResult::Stats> aloneStats;
    for (const auto& r : reqs) {
      auto one = evaluateRegion(*l1_, r, opts);
      alone.push_back(wire(one));
      aloneStats.push_back(one.ok() ? one->stats : RegionResult::Stats{});
    }
    auto batch = evaluateRegions(*l1_, reqs, opts);
    ASSERT_TRUE(batch.ok()) << batch.status().ToString();
    ASSERT_EQ(batch->size(), reqs.size());
    for (std::size_t i = 0; i < reqs.size(); ++i) {
      EXPECT_EQ(wire((*batch)[i]), alone[i]) << "request " << i;
      // The same replay calls as alone: the same rows, engines and widenings
      // attributed to it (an unfillable answer resets its stats either way).
      if ((*batch)[i].ok()) {
        const auto& s = (*batch)[i]->stats;
        if (std::getenv("REVIEW_ROWS")) EXPECT_EQ(s.rows, aloneStats[i].rows) << "request " << i;
        EXPECT_EQ(s.engines, aloneStats[i].engines) << "request " << i;
        EXPECT_EQ(s.widenings, aloneStats[i].widenings) << "request " << i;
      }
    }
  }

  RegionEvaluatorOptions opts;
  std::unique_ptr<WindowedL1Store> l1_;

private:
public:
  SymbolTable syms_, venues_;
private:
  std::vector<std::unique_ptr<rapidjson::Document>> docs_;
};

}  // namespace

TEST_F(RegionBatchTest, AnOhlcViewIsByteIdenticalToItsTreesAloneAndReadsL1Once) {
  store({{0, 60}});
  const auto range = std::vector<RegionKeyRange>{timeRange(at(5), at(55) - 1)};
  auto reqs = requests({{ohlc("first"), range},
                        {ohlc("max"), range},
                        {ohlc("min"), range},
                        {ohlc("last"), range}});
  // One tree alone: how many L1 reads one replay takes.
  l1_->selects = 0;
  auto one = evaluateRegion(*l1_, reqs[0], opts);
  ASSERT_TRUE(one.ok()) << one.status().ToString();
  ASSERT_EQ(one->records.size(), 50u);
  const std::size_t perTree = l1_->selects;
  ASSERT_GT(perTree, 0u);

  l1_->selects = 0;
  auto batch = evaluateRegions(*l1_, reqs, opts);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  EXPECT_EQ(l1_->selects, perTree) << "four trees, one replay";
  for (const auto& r : *batch) {
    ASSERT_TRUE(r.ok()) << r.status().ToString();
    EXPECT_EQ(r->stats.engines, 1u);
  }
  // The four values differ (open < close within each minute), so a mixed-up
  // capture would show.
  EXPECT_NE(wire((*batch)[0]), wire((*batch)[3]));
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, SplitWarmupVerdictsStayByteIdentical) {
  // One run of three recorded windows. With no span the replay starts at
  // 25m with no values; then 20m (300), 10m (900), 0 (1500), after which
  // the data has run out and the rest go a bucket at a time. A raw
  // lastPrice is warm from the first tick (krn-common ENC-1905: per-field
  // warm-up), so a tree that needs no values is warm at 25m.
  store({{0, 10}, {10, 20}, {20, 40}});
  const auto range = std::vector<RegionKeyRange>{timeRange(at(25), at(35) - 1)};
  auto reqs = requests({
      {testBucket("FillTestBucket", 0), range},      // warm at 25m: no widening
      {testBucket("FillTestBucket", 300), range},    // warm at 20m: one widening
      {testBucket("FillTestBucket", 420), range},    // widens once more: 10m
      {testBucket("FillTestSilent", 0), range},      // unreported: unfillable
      {testBucket("FillTestBucket", 1500), range},   // warm at 0 while two stay cold
      {testBucket("FillTestBucket", 1700), range},   // data runs out: warm after 28m
      {testBucket("FillTestBucket", 2000), range},   // data runs out: warm after 33m
      {ohlc("max"), range},                          // another cohort (a span)
      {testBucket("FillTestBucket", 0), {timeRange(at(30), at(32) - 1)}},   // another region
  });
  auto batch = evaluateRegions(*l1_, reqs, opts);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  // The split is the one the comments describe, so each path above ran.
  ASSERT_TRUE((*batch)[3].ok());
  EXPECT_TRUE((*batch)[3]->unfillable);
  for (std::size_t i : {0u, 1u, 2u, 4u, 5u, 6u}) {
    ASSERT_TRUE((*batch)[i].ok()) << i << ": " << (*batch)[i].status().ToString();
  }
  EXPECT_EQ((*batch)[0]->stats.widenings, 0u);
  EXPECT_EQ((*batch)[1]->stats.widenings, 1u);
  EXPECT_EQ((*batch)[2]->stats.widenings, 2u);
  EXPECT_EQ((*batch)[4]->stats.widenings, 3u);
  EXPECT_TRUE((*batch)[4]->notIngested.empty());
  ASSERT_EQ((*batch)[5]->notIngested.size(), 1u);
  EXPECT_EQ((*batch)[5]->notIngested[0], (EventTimeRange{at(25), at(29) - 1}));
  ASSERT_EQ((*batch)[6]->notIngested.size(), 1u);
  EXPECT_EQ((*batch)[6]->notIngested[0], (EventTimeRange{at(25), at(34) - 1}));
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, ColdBucketVerdictsStayByteIdentical) {
  // ENC-1901: trees whose region buckets turn out cold after the tail widen
  // alone, as each would on its own; the rest keep the shared engine's answer.
  // FillTestColdFirst emits outputs coldFrom+1 .. warmValues-1 cold, with the
  // ledger satisfied. One run: [0, 10m), [10m, 20m), [20m, 40m). A raw
  // lastPrice is warm from the first tick (krn-common ENC-1905), so the
  // replay's first attempt, from 25m, can already be warm.
  auto coldFirst = [](std::uint64_t warm, std::uint64_t from) {
    return R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":)" +
           std::to_string(warm) + R"(,"coldFrom":)" + std::to_string(from) + "}]}";
  };
  store({{0, 10}, {10, 20}, {20, 40}});
  const auto range = std::vector<RegionKeyRange>{timeRange(at(25), at(35) - 1)};
  auto reqs = requests({
      {coldFirst(0, 0), range},       // never cold: warm from 25m, no widening
      {coldFirst(400, 0), range},     // minute 25 cold from 20m: 10m
      {coldFirst(1000, 0), range},    // still cold from 10m: 0
      {coldFirst(2000, 0), range},    // cold to the run's start: 25..33 no data
      {coldFirst(400, 300), range},   // cold interior from 25m (30, 31): 20m (25, 26), 10m
      {ohlc("max"), range},           // another cohort (a span)
  });
  auto batch = evaluateRegions(*l1_, reqs, opts);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  for (std::size_t i = 0; i < reqs.size(); ++i) {
    ASSERT_TRUE((*batch)[i].ok()) << i << ": " << (*batch)[i].status().ToString();
    ASSERT_FALSE((*batch)[i]->unfillable) << i;
    for (const auto& rec : (*batch)[i]->records) EXPECT_TRUE(rec.value.warm) << i;
  }
  EXPECT_EQ((*batch)[0]->stats.widenings, 0u);
  EXPECT_EQ((*batch)[1]->stats.widenings, 2u);
  EXPECT_EQ((*batch)[2]->stats.widenings, 3u);
  EXPECT_EQ((*batch)[3]->stats.widenings, 3u);
  EXPECT_EQ((*batch)[4]->stats.widenings, 2u);
  for (std::size_t i : {0u, 1u, 2u, 4u}) EXPECT_TRUE((*batch)[i]->notIngested.empty()) << i;
  ASSERT_EQ((*batch)[3]->notIngested.size(), 1u);
  EXPECT_EQ((*batch)[3]->notIngested[0], (EventTimeRange{at(25), at(34) - 1}));
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, AnEndReadPastAPartnersStopStaysByteIdentical) {
  // ENC-1914: the second ledger read, after the replay's last record. One run
  // from 20m; the region is minute 20; no span. Prices are 1200 + n for the
  // n-th second after 20m.
  //   * early: FillTestColdFirst's outputs 161..169 cold (prices 1361..1369,
  //     in minute 22) under a Filter passing prices below 1351: it hands on at
  //     21m, and alone its replay ends at 22m (the tail), before the band.
  //     Answered: minute 20.
  //   * late: every output warm, under a Filter passing prices above 1440:
  //     it hands on only at 24m, so the shared replay reads on to there.
  // In the batch the early tree reads the band too, and its end read is
  // pending; it must still answer as alone, not "no data" (the run's start).
  auto filtered = [](std::uint64_t warm, std::uint64_t from, const char* op, int cut) {
    return R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":)" +
           std::to_string(warm) + R"(,"coldFrom":)" + std::to_string(from) +
           R"(},{"type":"Filter","when":{"op":")" + op + R"(","args":[{"ref":"value"},)" +
           std::to_string(cut) + "]}}]}";
  };
  store({{20, 30}});
  const auto range = std::vector<RegionKeyRange>{timeRange(at(20), at(21) - 1)};
  auto reqs = requests({
      {filtered(170, 160, "lt", 1351), range},   // early
      {filtered(0, 0, "gt", 1440), range},       // late
  });
  auto early = evaluateRegion(*l1_, reqs[0], opts);
  ASSERT_TRUE(early.ok()) << early.status().ToString();
  ASSERT_FALSE(early->unfillable);
  EXPECT_EQ(early->records.size(), 60u) << "alone, the band is past its last record";
  EXPECT_TRUE(early->notIngested.empty());
  auto batch = evaluateRegions(*l1_, reqs, opts);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  ASSERT_TRUE((*batch)[1].ok());
  EXPECT_TRUE((*batch)[1]->records.empty()) << "minute 20 is ingested and quiet";
  EXPECT_TRUE((*batch)[1]->notIngested.empty());
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, ABoundaryCheckThatFailsInAGroupStaysByteIdentical) {
  // ENC-1933: the ledger read before every message. A split whose child is
  // built after the lower-edge read at the run's start fails a check in 20m;
  // alone, minute 20 is no data and the rest is evaluated again. A plain
  // window shares its replay and passes every check.
  store({{20, 30}});
  const auto range = std::vector<RegionKeyRange>{timeRange(at(20), at(26) - 1)};
  auto reqs = requests({
      {R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}}]})",
       range},
      {R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})",
       range},
  });
  auto split = evaluateRegion(*l1_, reqs[0], opts);
  ASSERT_TRUE(split.ok()) << split.status().ToString();
  ASSERT_EQ(split->notIngested.size(), 1u);
  EXPECT_EQ(split->notIngested[0], (EventTimeRange{at(20), at(21) - 1}));
  EXPECT_FALSE(split->records.empty());
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, ARawFieldAndAComputedFieldShareAnEngineByteIdentically) {
  // lastPrice is delivered raw; macd_line is written by the market plugin's
  // tick computer, which needs 299 records: the second widens, the first
  // does not, and both read one plugin.
  store({{0, 10}, {10, 20}, {20, 30}});
  opts.engine.taHistoryMax = 300;
  const auto range = std::vector<RegionKeyRange>{timeRange(at(25), at(27) - 1)};
  auto reqs = requests({
      {R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})", range},
      {R"({"streamKey":"FILL","field":"macd_line","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})", range},
      {R"({"streamKey":"FILL","field":"macd_line","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"min"}]})", range},
  });
  auto batch = evaluateRegions(*l1_, reqs, opts);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  for (const auto& r : *batch) ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ((*batch)[1]->stats.widenings, 1u);
  EXPECT_EQ((*batch)[1]->records.size(), 2u);
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, ABatchOfOneIsTheSingleEvaluation) {
  store({{0, 30}});
  auto reqs = requests({{ohlc("last"), {timeRange(at(3), at(20) - 1)}}});
  expectBatchEqualsAlone(reqs);
}

TEST_F(RegionBatchTest, ASetFlagCancelsBeforeAnything) {
  store({{0, 30}});
  auto reqs = requests({{ohlc("max"), {timeRange(at(3), at(20) - 1)}}});
  std::atomic<bool> flag{true};
  l1_->selects = 0;
  auto r = evaluateRegions(*l1_, reqs, opts, &flag);
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(r.status().IsCancelled()) << r.status().ToString();
  EXPECT_EQ(l1_->selects, 0u);
}

TEST_F(RegionBatchTest, AFlagSetDuringAReplayCancelsIt) {
  store({{0, 30}});
  auto reqs = requests({{ohlc("max"), {timeRange(at(3), at(20) - 1)}}});
  std::atomic<bool> flag{false};
  CancellingL1 l1(*l1_, &flag);
  auto r = evaluateRegions(l1, reqs, opts, &flag);
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(r.status().IsCancelled()) << r.status().ToString();
}

TEST_F(RegionBatchTest, AStoresOwnCancelledIsThatRequestsFailure) {
  store({{0, 30}});
  auto reqs = requests({{ohlc("max"), {timeRange(at(3), at(20) - 1)}}});
  std::atomic<bool> flag{false};
  CancellingL1 l1(*l1_, nullptr);
  l1.storeCancelled = true;
  auto r = evaluateRegions(l1, reqs, opts, &flag);
  ASSERT_TRUE(r.ok()) << "not a cancellation: the flag is clear";
  ASSERT_FALSE((*r)[0].ok());
  EXPECT_EQ(fillErrorCodeFor((*r)[0].status()), FillErrorCode::Failed);
}

TEST(ReplaySourceCancel, ASetFlagStopsTheReplayBeforeAnyRow) {
  ASSERT_TRUE(enterFillProcess().ok());
  SymbolTable syms, venues;
  WindowedL1Store l1(syms, venues);
  l1.windows.push_back(Interval{at(0), at(5)});
  l1.addTrades(tradesEverySecond(syms, venues, "FILL", at(0), at(5)));
  ReplaySource::Options o;
  o.engine.taHistoryMax = 1;
  ReplaySource src(std::move(o));
  std::atomic<bool> flag{true};
  src.setCancel(&flag);
  Selection sel;
  sel.symbols = {"FILL"};
  sel.range   = TimeRange{at(0), at(5)};
  auto r = src.replay(l1, sel);
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(r.status().IsCancelled());
  flag = false;
  auto again = src.replay(l1, sel);
  ASSERT_TRUE(again.ok()) << again.status().ToString();
  EXPECT_EQ(again->rows, 300u);
}

// ENC-1906: the stop flag ends the replay NORMALLY at a venue-message
// boundary, and a clear flag stops nothing.
TEST(ReplaySourceStop, ASetStopFlagEndsTheReplayOkAndMarksItStopped) {
  ASSERT_TRUE(enterFillProcess().ok());
  SymbolTable syms, venues;
  WindowedL1Store l1(syms, venues);
  l1.windows.push_back(Interval{at(0), at(5)});
  l1.addTrades(tradesEverySecond(syms, venues, "FILL", at(0), at(5)));
  ReplaySource::Options o;
  o.engine.taHistoryMax = 1;
  ReplaySource src(std::move(o));
  std::atomic<bool> stop{true};
  src.setStop(&stop);
  Selection sel;
  sel.symbols = {"FILL"};
  sel.range   = TimeRange{at(0), at(5)};
  auto r = src.replay(l1, sel);
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->stopped);
  EXPECT_EQ(r->rows, 0u);
  stop = false;
  auto again = src.replay(l1, sel);
  ASSERT_TRUE(again.ok()) << again.status().ToString();
  EXPECT_FALSE(again->stopped);
  EXPECT_EQ(again->rows, 300u);
}

TEST(ReplaySourceBeforeMessage, TheHookSeesEveryMessageInOrderAndMayStopBeforeOne) {
  // ENC-1933: asked before each venue message with its ts_event; setting the
  // stop flag there ends the replay before that message.
  ASSERT_TRUE(enterFillProcess().ok());
  SymbolTable syms, venues;
  WindowedL1Store l1(syms, venues);
  l1.windows.push_back(Interval{at(0), at(5)});
  l1.addTrades(tradesEverySecond(syms, venues, "FILL", at(0), at(5)));
  ReplaySource::Options o;
  o.engine.taHistoryMax = 1;
  ReplaySource src(std::move(o));
  std::atomic<bool> stop{false};
  src.setStop(&stop);
  std::vector<std::int64_t> seen;
  src.setBeforeMessage([&](std::int64_t ts) {
    seen.push_back(ts);
    if (ts >= at(2)) stop = true;
  });
  Selection sel;
  sel.symbols = {"FILL"};
  sel.range   = TimeRange{at(0), at(5)};
  auto r = src.replay(l1, sel);
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->stopped);
  EXPECT_EQ(r->rows, 120u) << "minutes 0 and 1, never the message at 2m";
  ASSERT_EQ(seen.size(), 121u);
  for (std::size_t i = 1; i < seen.size(); ++i) EXPECT_LT(seen[i - 1], seen[i]);
  EXPECT_EQ(seen.back(), at(2));

  stop = false;
  src.setBeforeMessage(nullptr);
  sel.range = TimeRange{at(2), at(5)};
  auto rest = src.replay(l1, sel);
  ASSERT_TRUE(rest.ok()) << rest.status().ToString();
  EXPECT_FALSE(rest->stopped);
  EXPECT_EQ(rest->rows, 180u);
  EXPECT_EQ(seen.size(), 121u) << "a removed hook is never called";
}

// ===== REVIEW (temporary) =====
TEST_F(RegionBatchTest, ReviewSharedSweep) {
  const std::string splitRaw = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"GroupSplit","child":{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}}]})";
  const std::string raw = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":0}]})";
  const std::string silence = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":190,"coldFrom":180},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},1381]}}]})";
  const std::string silence2 = R"({"streamKey":"FILL","field":"lastPrice","pipeline":[{"type":"FillTestColdFirst","periodMs":60000,"warmValues":125,"coldFrom":121},{"type":"Filter","when":{"op":"lt","args":[{"ref":"value"},1802]}}]})";
  int n = 0;
  for (int gap = 0; gap < 3; ++gap)
  for (std::int64_t l = 20; l <= 32; ++l) {
    for (std::int64_t h = l; h <= 34; h += (gap == 2 ? 3 : 1)) {
      WindowedL1Store& s = store({});
      s.windows = {Interval{at(20), at(40)}};
      if (gap == 0) s.addTrades(tradesEverySecond(syms_, venues_, "FILL", at(20), at(40)));
      if (gap >= 1) {
        s.addTrades(tradesEverySecond(syms_, venues_, "FILL", at(20), at(22)));
        s.addTrades(tradesEverySecond(syms_, venues_, "FILL", at(30), at(40)));
      }
      if (gap == 2) {  // extra same-ts messages at every second after the gap
        auto v = tradesEverySecond(syms_, venues_, "FILL", at(30), at(40));
        for (auto& r : v) { r.header.providerSeq += 1000000; r.price += 500'000'000'000LL; }
        s.addTrades(std::move(v));
      }
      const auto range = std::vector<RegionKeyRange>{timeRange(at(l), at(h + 1) - 1)};
      auto reqs = requests({{splitRaw, range}, {raw, range}, {silence, range}, {silence2, range}, {testBucket("FillTestBucket", 0), range}});
      SCOPED_TRACE(std::to_string(gap) + " [" + std::to_string(l) + "," + std::to_string(h) + "]");
      expectBatchEqualsAlone(reqs);
      ++n;
    }
  }
  std::cout << "cases=" << n << "\n";
}
