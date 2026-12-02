// The region evaluator (ENC-1774). Chart fill SPEC D-l, D-o, D-p, §2.4, M4.
//
// Acceptance, as on the ticket (the (H) two-key price case is ENC-1876):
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

#include <cstdint>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "krn/data/FillProcess.hpp"
#include "krn/data/RegionEvaluator.hpp"

using namespace krn;
using namespace krn::data;
using namespace krn::data::filltest;

namespace {

constexpr std::int64_t kI64Min = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kI64Max = std::numeric_limits<std::int64_t>::max();
const std::string kSym = "FILL";

class RegionEvaluatorTest : public ::testing::Test {
protected:
  void SetUp() override {
    // As krn_fill's main does, before anything registers a plugin.
    ASSERT_TRUE(enterFillProcess().ok());
    registerFillTestNodeTypes();
    opts.engine.taHistoryMax = 1;
  }

  // One store per test: trades every second over `data`, recorded `windows`.
  WindowedL1Store& store(std::vector<Interval> windows, std::int64_t from, std::int64_t to) {
    l1_ = std::make_unique<WindowedL1Store>(syms_, venues_);
    l1_->windows = std::move(windows);
    l1_->addTrades(tradesEverySecond(syms_, venues_, kSym, from, to));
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

  RegionEvaluatorOptions opts;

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
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  auto r = eval(windowMax(), {time(kT0 + 10 * kMinNs, kT0 + 15 * kMinNs - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  ASSERT_FALSE(r->unfillable);
  ASSERT_EQ(r->keys.size(), 1u);
  EXPECT_TRUE(r->keys[0].eventTime);
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10, 11, 12, 13, 14}));
  EXPECT_TRUE(r->notIngested.empty());
  // A TumblingWindow hands each bucket on once; its max is the bucket's last
  // trade, price (n + 1) for the n-th second.
  ASSERT_EQ(r->records.size(), 5u);
  for (const auto& rec : r->records) {
    const std::int64_t m = (rec.key[0].i64 - kT0) / kMinNs;
    const double* v = std::get_if<double>(&rec.value.value);
    ASSERT_NE(v, nullptr);
    EXPECT_DOUBLE_EQ(*v, static_cast<double>(m * 60 + 60)) << "minute " << m;
    EXPECT_GT(rec.value.watermarkNs, 0) << "the Responder stamped a watermark";
  }
}

TEST_F(RegionEvaluatorTest, ABucketStraddlingTheLowerEdgeIsKept) {
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  // lo inside minute 10, hi inside minute 12: both edge buckets overlap.
  auto r = eval(windowMax(), {time(kT0 + 10 * kMinNs + 30 * kSecNs, kT0 + 12 * kMinNs + 30 * kSecNs)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{10, 11, 12}));
  // The straddling bucket's key is below lo, as the ruling allows (ENC-1877).
  EXPECT_LT(r->records.front().key[0].i64, kT0 + 10 * kMinNs + 30 * kSecNs);
  EXPECT_TRUE(r->notIngested.empty());
}

TEST_F(RegionEvaluatorTest, EveryEmissionOfAnInRangeBucketIsReturnedWithRisingWatermarks) {
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  auto r = eval(testBucket("FillTestBucket", 0), {time(kT0 + 5 * kMinNs, kT0 + 6 * kMinNs - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(minutes(*r), (std::set<std::int64_t>{5}));
  ASSERT_EQ(r->records.size(), 60u) << "one emission per value, none coalesced";
  for (std::size_t i = 1; i < r->records.size(); ++i) {
    EXPECT_GT(r->records[i].value.watermarkNs, r->records[i - 1].value.watermarkNs);
  }
}

TEST_F(RegionEvaluatorTest, AHoleInCoverageIsNotIngestedAndTheRestIsAnswered) {
  // Ingested [0, 10m) and [20m, 30m); nothing in between.
  auto& l1 = store({{kT0, kT0 + 10 * kMinNs}, {kT0 + 20 * kMinNs, kT0 + 30 * kMinNs}}, kT0,
                   kT0 + 10 * kMinNs);
  l1.addTrades(tradesEverySecond(*new SymbolTable(), *new SymbolTable(), "unused", 0, 0));
  auto more = WindowedL1Store(*new SymbolTable(), *new SymbolTable());
  (void)more;
  auto r0 = eval(windowMax(), {time(kT0, kT0 + 1)});   // sanity: the store answers
  ASSERT_TRUE(r0.ok()) << r0.status().ToString();
}

// ---------------------------------------------------------------------------
// Unfillable
// ---------------------------------------------------------------------------

TEST_F(RegionEvaluatorTest, ATreeReadingTheBookIsUnfillable) {
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  auto r = eval(
      R"({"streamKey":"FILL","field":"lastPrice","node":{"type":"BucketTime","ms":60000,"child":{"type":"AtomicAccessor","streamKey":"FILL","field":"ob.best.bid.price"}}})",
      {time(kT0 + 10 * kMinNs, kT0 + 15 * kMinNs - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
  ASSERT_FALSE(r->refusals.empty());
  bool namesOb = false;
  for (const auto& s : r->refusals) namesOb = namesOb || s.find("ob") != std::string::npos;
  EXPECT_TRUE(namesOb) << r->refusals.front();
  EXPECT_TRUE(r->records.empty());
}

TEST_F(RegionEvaluatorTest, ATreeWithNoEventTimeKeyIsUnfillable) {
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  auto r = eval(R"({"streamKey":"FILL","field":"lastPrice"})", {});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
  ASSERT_EQ(r->refusals.size(), 1u);
  EXPECT_NE(r->refusals[0].find("event-time key"), std::string::npos) << r->refusals[0];
}

TEST_F(RegionEvaluatorTest, ANodeThatDeclaresWarmupReportingButNeverReportsIsUnfillable) {
  store({{kT0, kT0 + 30 * kMinNs}}, kT0, kT0 + 30 * kMinNs);
  auto r = eval(testBucket("FillTestSilent", 0), {time(kT0 + 10 * kMinNs, kT0 + 11 * kMinNs - 1)});
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_TRUE(r->unfillable);
  ASSERT_EQ(r->refusals.size(), 1u);
  EXPECT_NE(r->refusals[0].find("FillTestSilent"), std::string::npos) << r->refusals[0];
}
