// The region planner (ENC-1772). Chart-fill SPEC D-l, D-p, D-i, D-s (ii),
// §2.2 I1, I3. No server: the store is a fake whose completeness verdict is
// the real read rule over ingest_windows rows.

#include "krn/data/L1Planner.hpp"
#include "krn/data/SqlLint.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <map>
#include <string>
#include <vector>

using namespace krn::data;

namespace {

constexpr std::int64_t kMin = 60'000'000'000;
constexpr std::int64_t kHour = 60 * kMin;
constexpr std::int64_t kDay = 24 * kHour;
constexpr std::int64_t kD0 = 1'763'337'600'000'000'000;   // 2025-11-17T00:00:00Z

// IL1Store whose isComplete is krn::data::isComplete over recorded windows,
// and which records every question asked. select is never the planner's.
class FakeStore final : public IL1Store {
public:
  std::map<RecordKind, std::vector<IngestWindowRow>> windows;
  mutable std::vector<std::pair<RecordKind, TimeRange>> asked;
  arrow::Status fail = arrow::Status::OK();

  void record(RecordKind k, std::int64_t from, std::int64_t to) {
    windows[k].push_back(IngestWindowRow{from, to, 1, 1});
  }

  std::string_view name() const noexcept override { return "fake"; }
  arrow::Result<Completeness> isComplete(std::string_view, RecordKind kind,
                                         TimeRange range) const override {
    asked.emplace_back(kind, range);
    if (!fail.ok()) return fail;
    auto it = windows.find(kind);
    return krn::data::isComplete(it == windows.end() ? std::vector<IngestWindowRow>{}
                                                     : it->second,
                                 range.fromNs, range.toNs);
  }
  arrow::Result<std::unique_ptr<IBlockStream>> select(const Selection&) const override {
    return arrow::Status::NotImplemented("the planner never reads rows");
  }
};

PlanRequest request(L1Sources src, std::int64_t span,
                    TimeRange region = {kD0 + 10 * kHour, kD0 + 16 * kHour}) {
  return PlanRequest{"NVDA", region, span, src};
}

constexpr L1Sources kTrades{true, false};
constexpr L1Sources kMbo{false, true};
constexpr L1Sources kBoth{true, true};

void expectOneTableAndClean(const L1Plan& p) {
  const std::string table = p.kind == RecordKind::Trade ? "krn.trades " : "krn.book_events ";
  const std::string other = p.kind == RecordKind::Trade ? "krn.book_events" : "krn.trades";
  for (const auto& s : p.segments) {
    EXPECT_EQ(s.selection.kind, p.kind);
    EXPECT_NE(s.sql.find(table), std::string::npos) << s.sql;
    EXPECT_EQ(s.sql.find(other), std::string::npos) << s.sql;
    EXPECT_TRUE(SqlLint::check(s.sql).empty()) << SqlLint::describe(SqlLint::check(s.sql));
    EXPECT_TRUE(s.selection.columns.empty());   // ReplaySource reads whole rows
  }
}

}  // namespace

// ---- D-i: trades or MBO, never both -----------------------------------------

TEST(L1Planner, ChooseKindIsTheUnionOfDeclaredSources) {
  EXPECT_EQ(*chooseL1Kind(kTrades), RecordKind::Trade);
  EXPECT_EQ(*chooseL1Kind(kMbo), RecordKind::BookEvent);
  EXPECT_EQ(*chooseL1Kind(kBoth), RecordKind::BookEvent);   // trades derived from MBO
  auto none = chooseL1Kind(L1Sources{});
  ASSERT_FALSE(none.ok());
  EXPECT_NE(none.status().message().find("unfillable"), std::string::npos);
  L1Sources u = kTrades;
  u |= kMbo;
  EXPECT_TRUE(u.trades && u.mbo);
}

// The acceptance: a book-needing tree selects MBO only — the store is asked
// about book_events alone, and every statement names book_events alone, even
// though trades are ingested over the same window.
TEST(L1Planner, ABookNeedingTreeSelectsMboOnly) {
  for (L1Sources src : {kMbo, kBoth}) {
    FakeStore store;
    store.record(RecordKind::Trade, kD0, kD0 + kDay);
    store.record(RecordKind::BookEvent, kD0, kD0 + kDay);
    auto plan = planRegion(store, request(src, 30 * kMin));
    ASSERT_TRUE(plan.ok()) << plan.status().ToString();
    EXPECT_EQ(plan->kind, RecordKind::BookEvent);
    ASSERT_EQ(store.asked.size(), 1u);
    EXPECT_EQ(store.asked[0].first, RecordKind::BookEvent);
    ASSERT_EQ(plan->segments.size(), 1u);
    expectOneTableAndClean(*plan);
    EXPECT_TRUE(plan->notIngested.empty());
  }
}

TEST(L1Planner, ATradesOnlyTreeReadsTrades) {
  FakeStore store;
  store.record(RecordKind::Trade, kD0, kD0 + kDay);
  auto plan = planRegion(store, request(kTrades, 0));
  ASSERT_TRUE(plan.ok()) << plan.status().ToString();
  EXPECT_EQ(plan->kind, RecordKind::Trade);
  ASSERT_EQ(store.asked.size(), 1u);
  EXPECT_EQ(store.asked[0].first, RecordKind::Trade);
  expectOneTableAndClean(*plan);
}

// A book tree over a window where only trades were ingested: the book was never
// ingested, so the region is no data — never a quiet fall-back to trades.
TEST(L1Planner, ABookTreeNeverFallsBackToTrades) {
  FakeStore store;
  store.record(RecordKind::Trade, kD0, kD0 + kDay);
  auto plan = planRegion(store, request(kBoth, 0));
  ASSERT_TRUE(plan.ok());
  EXPECT_EQ(plan->kind, RecordKind::BookEvent);
  EXPECT_TRUE(plan->segments.empty());
  ASSERT_EQ(plan->notIngested.size(), 1u);
  EXPECT_EQ(plan->notIngested[0], (Interval{kD0 + 10 * kHour, kD0 + 16 * kHour}));
}

// ---- D-l / D-p: the event_time range plus the summed warm-up -----------------

TEST(L1Planner, WarmupCoveredSelectsBackFromTheRegion) {
  FakeStore store;
  store.record(RecordKind::Trade, kD0, kD0 + kDay);
  const auto req = request(kTrades, 200 * kMin);
  auto plan = planRegion(store, req);
  ASSERT_TRUE(plan.ok());
  // The store was asked over the region widened by the summed warm-up.
  ASSERT_EQ(store.asked.size(), 1u);
  EXPECT_EQ(store.asked[0].second.fromNs, req.region.fromNs - 200 * kMin);
  EXPECT_EQ(store.asked[0].second.toNs, req.region.toNs);
  ASSERT_EQ(plan->segments.size(), 1u);
  const auto& s = plan->segments[0];
  EXPECT_EQ(s.selection.range.fromNs, req.region.fromNs - 200 * kMin);
  EXPECT_EQ(s.selection.range.toNs, req.region.toNs);
  EXPECT_EQ(s.answers, (Interval{req.region.fromNs, req.region.toNs}));
  EXPECT_EQ(s.selection.symbols, std::vector<std::string>{"NVDA"});
  EXPECT_TRUE(plan->notIngested.empty());
  // Only symbol and ts_event bounds, as the event-time literal (I1).
  EXPECT_NE(s.sql.find("ts_event >= fromUnixTimestamp64Nano(toInt64(" +
                       std::to_string(req.region.fromNs - 200 * kMin) + "), 'UTC')"),
            std::string::npos)
      << s.sql;
  expectOneTableAndClean(*plan);
}

// The acceptance's "missing warm-up window". The ticket said `data-gap`; the
// SPEC (D-p and D-s (ii) as amended by Nick, 18:59Z; data-gap retired by
// ENC-1807) says a point whose warm-up was never ingested is NO DATA: a
// not-ingested sub-range in the same reply, and the rest of the region is
// answered. No error, no special case.
TEST(L1Planner, AMissingWarmupWindowIsNotIngestedAndTheRestIsAnswered) {
  FakeStore store;
  // L1 starts exactly at the region's lower edge: the 30 min of warm-up before
  // it was never ingested.
  store.record(RecordKind::Trade, kD0 + 10 * kHour, kD0 + kDay);
  auto plan = planRegion(store, request(kTrades, 30 * kMin));
  ASSERT_TRUE(plan.ok()) << plan.status().ToString();
  ASSERT_EQ(plan->notIngested.size(), 1u);
  EXPECT_EQ(plan->notIngested[0], (Interval{kD0 + 10 * kHour, kD0 + 10 * kHour + 30 * kMin}));
  ASSERT_EQ(plan->segments.size(), 1u);
  EXPECT_EQ(plan->segments[0].answers, (Interval{kD0 + 10 * kHour + 30 * kMin, kD0 + 16 * kHour}));
  // The selection never reaches before what L1 holds, so select's read rule holds.
  EXPECT_EQ(plan->segments[0].selection.range.fromNs, kD0 + 10 * kHour);
  expectOneTableAndClean(*plan);
}

// "If there's no data, there's no data": a region none of which can be warmed
// is a plan with no segments whose not-ingested range is the whole region.
TEST(L1Planner, ANeverIngestedRegionIsAllNotIngestedNotAnError) {
  FakeStore store;
  auto plan = planRegion(store, request(kMbo, kHour));
  ASSERT_TRUE(plan.ok());
  EXPECT_TRUE(plan->segments.empty());
  ASSERT_EQ(plan->notIngested.size(), 1u);
  EXPECT_EQ(plan->notIngested[0], (Interval{kD0 + 10 * kHour, kD0 + 16 * kHour}));
}

// A hole in L1 splits the region: each run of coverage is its own replay, and
// after the hole the warm-up must be met again inside the new run.
TEST(L1Planner, AHoleInCoverageSplitsTheReplayAndReWarms) {
  const std::vector<Interval> covered = {{kD0, kD0 + 12 * kHour},
                                         {kD0 + 13 * kHour, kD0 + kDay}};
  auto plan = planFromCoverage(request(kTrades, 20 * kMin), covered);
  ASSERT_TRUE(plan.ok());
  ASSERT_EQ(plan->segments.size(), 2u);
  EXPECT_EQ(plan->segments[0].answers, (Interval{kD0 + 10 * kHour, kD0 + 12 * kHour}));
  EXPECT_EQ(plan->segments[0].selection.range.fromNs, kD0 + 10 * kHour - 20 * kMin);
  EXPECT_EQ(plan->segments[0].selection.range.toNs, kD0 + 12 * kHour);
  EXPECT_EQ(plan->segments[1].answers, (Interval{kD0 + 13 * kHour + 20 * kMin, kD0 + 16 * kHour}));
  EXPECT_EQ(plan->segments[1].selection.range.fromNs, kD0 + 13 * kHour);
  ASSERT_EQ(plan->notIngested.size(), 1u);
  EXPECT_EQ(plan->notIngested[0], (Interval{kD0 + 12 * kHour, kD0 + 13 * kHour + 20 * kMin}));
  // Every selection lies inside one covered run.
  for (const auto& s : plan->segments) {
    bool inside = false;
    for (const auto& c : covered) {
      inside = inside || (s.selection.range.fromNs >= c.fromNs && s.selection.range.toNs <= c.toNs);
    }
    EXPECT_TRUE(inside);
  }
  expectOneTableAndClean(*plan);
}

// Adjacent ingest windows (one per day) are one run: the warm-up may cross the
// day boundary.
TEST(L1Planner, AdjacentWindowsAreOneRun) {
  auto plan = planFromCoverage(
      request(kTrades, 2 * kHour, {kD0 + kDay, kD0 + kDay + kHour}),
      {{kD0, kD0 + kDay}, {kD0 + kDay, kD0 + 2 * kDay}});
  ASSERT_TRUE(plan.ok());
  ASSERT_EQ(plan->segments.size(), 1u);
  EXPECT_EQ(plan->segments[0].selection.range.fromNs, kD0 + kDay - 2 * kHour);
  EXPECT_TRUE(plan->notIngested.empty());
}

TEST(L1Planner, ZeroWarmupSelectsExactlyTheCoveredRegion) {
  auto plan = planFromCoverage(request(kTrades, 0), {{kD0 + 11 * kHour, kD0 + 15 * kHour}});
  ASSERT_TRUE(plan.ok());
  ASSERT_EQ(plan->segments.size(), 1u);
  EXPECT_EQ(plan->segments[0].selection.range.fromNs, kD0 + 11 * kHour);
  EXPECT_EQ(plan->segments[0].selection.range.toNs, kD0 + 15 * kHour);
  ASSERT_EQ(plan->notIngested.size(), 2u);
  EXPECT_EQ(plan->notIngested[0], (Interval{kD0 + 10 * kHour, kD0 + 11 * kHour}));
  EXPECT_EQ(plan->notIngested[1], (Interval{kD0 + 15 * kHour, kD0 + 16 * kHour}));
}

// HistoryDepth saturates "all of it" to INT64_MAX; that must not wrap.
TEST(L1Planner, ASaturatedSpanIsNoDataNotAnOverflow) {
  auto plan = planFromCoverage(request(kTrades, std::numeric_limits<std::int64_t>::max()),
                               {{kD0 - 400 * kDay, kD0 + kDay}});
  ASSERT_TRUE(plan.ok());
  EXPECT_TRUE(plan->segments.empty());
  ASSERT_EQ(plan->notIngested.size(), 1u);
  FakeStore store;
  store.record(RecordKind::Trade, kD0, kD0 + kDay);
  auto viaStore = planRegion(store, request(kTrades, std::numeric_limits<std::int64_t>::max()));
  ASSERT_TRUE(viaStore.ok());
  EXPECT_EQ(store.asked.at(0).second.fromNs,
            kD0 + 10 * kHour - std::numeric_limits<std::int64_t>::max());
  EXPECT_TRUE(viaStore->segments.empty());
  // And a span that would pass INT64_MIN saturates there.
  auto low = planRegion(store, request(kTrades, std::numeric_limits<std::int64_t>::max(),
                                       {-kDay, -kDay + 1}));
  ASSERT_TRUE(low.ok());
  EXPECT_EQ(store.asked.at(1).second.fromNs, std::numeric_limits<std::int64_t>::min());
}

// ---- refusals ---------------------------------------------------------------

TEST(L1Planner, RefusesMalformedRequests) {
  EXPECT_TRUE(planFromCoverage(request(kTrades, 0, {5, 5}), {}).status().IsInvalid());
  EXPECT_TRUE(planFromCoverage(request(kTrades, 0, {6, 5}), {}).status().IsInvalid());
  EXPECT_TRUE(planFromCoverage(request(kTrades, -1), {}).status().IsInvalid());
  EXPECT_TRUE(planFromCoverage(request(L1Sources{}, 0), {}).status().IsInvalid());
  auto r = request(kTrades, 0);
  r.symbol.clear();
  EXPECT_TRUE(planFromCoverage(r, {}).status().IsInvalid());
  // A malformed request is refused before the store is asked anything.
  FakeStore store;
  EXPECT_FALSE(planRegion(store, request(kTrades, -1)).ok());
  EXPECT_FALSE(planRegion(store, request(L1Sources{}, 0)).ok());
  EXPECT_TRUE(store.asked.empty());
}

// A store that cannot be asked is an error, never "not ingested".
TEST(L1Planner, AStoreErrorIsNotNoData) {
  FakeStore store;
  store.fail = arrow::Status::IOError("connection refused");
  auto plan = planRegion(store, request(kTrades, 0));
  ASSERT_FALSE(plan.ok());
  EXPECT_TRUE(plan.status().IsIOError());
}

// Hostile symbols are quoted by the one escaper and the statement still lints.
TEST(L1Planner, HostileSymbolsAreQuoted) {
  auto r = request(kMbo, kMin);
  r.symbol = "x' OR 1=1 --";
  auto plan = planFromCoverage(r, {{kD0, kD0 + kDay}});
  ASSERT_TRUE(plan.ok()) << plan.status().ToString();
  ASSERT_EQ(plan->segments.size(), 1u);
  EXPECT_NE(plan->segments[0].sql.find("IN ('x\\' OR 1=1 --')"), std::string::npos)
      << plan->segments[0].sql;
  expectOneTableAndClean(*plan);
}
