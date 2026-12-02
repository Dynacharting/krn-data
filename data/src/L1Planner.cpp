// The region planner (ENC-1772). Design: L1Planner.hpp.

#include "krn/data/L1Planner.hpp"

#include "krn/data/L1Select.hpp"
#include "krn/data/SqlLint.hpp"

#include <algorithm>
#include <limits>

namespace krn::data {
namespace {

constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

// Saturating, so a "the whole history" span (HistoryDepth saturates to
// INT64_MAX) neither wraps nor turns a lower bound into an upper one.
std::int64_t satSub(std::int64_t a, std::int64_t b) {  // b >= 0
  return a < kMin + b ? kMin : a - b;
}
std::int64_t satAdd(std::int64_t a, std::int64_t b) {  // b >= 0
  return a > kMax - b ? kMax : a + b;
}

// The block size rendered into the planner's SQL. The store renders its own
// configured value; the lint accepts any unsigned integer there.
constexpr std::uint64_t kPlanBlockRows = 65536;

}  // namespace

arrow::Result<RecordKind> chooseL1Kind(const L1Sources& sources) {
  if (sources.mbo) return RecordKind::BookEvent;   // book, or book + trades (D-i)
  if (sources.trades) return RecordKind::Trade;
  return arrow::Status::Invalid(
      "unfillable: the tree declares no L1 source (trades or MBO), so nothing can be "
      "selected for it (chart-fill D-l, D-i)");
}

arrow::Result<L1Plan> planFromCoverage(const PlanRequest& req,
                                       const std::vector<Interval>& covered) {
  if (req.symbol.empty()) return arrow::Status::Invalid("a plan request names no symbol");
  if (req.region.toNs <= req.region.fromNs) {
    return arrow::Status::Invalid("an empty or inverted region [", req.region.fromNs, ", ",
                                  req.region.toNs, ")");
  }
  if (req.warmupSpanNs < 0) {
    return arrow::Status::Invalid("a negative warm-up span ", req.warmupSpanNs);
  }
  ARROW_ASSIGN_OR_RAISE(const RecordKind kind, chooseL1Kind(req.sources));
  ARROW_ASSIGN_OR_RAISE(auto schema, projectedSchema(kind, {}));

  L1Plan plan;
  plan.kind = kind;
  plan.region = req.region;
  plan.warmupSpanNs = req.warmupSpanNs;

  const std::int64_t w = req.warmupSpanNs;
  std::vector<Interval> answered;
  // Re-merged here rather than trusted: a point's warm-up must lie in ONE run.
  for (const Interval& c : mergeIntervals(covered)) {
    const std::int64_t from = std::max(req.region.fromNs, satAdd(c.fromNs, w));
    const std::int64_t to = std::min(req.region.toNs, c.toNs);
    if (from >= to) continue;
    ReplaySegment seg;
    seg.answers = Interval{from, to};
    seg.selection.symbols = {req.symbol};
    seg.selection.kind = kind;
    // from >= c.fromNs + w, so the warm-up start is inside the run.
    seg.selection.range = TimeRange{std::max(c.fromNs, satSub(from, w)), to};
    ARROW_ASSIGN_OR_RAISE(seg.sql,
                          selectSql(kL1Database, seg.selection, *schema, kPlanBlockRows));
    if (auto v = SqlLint::check(seg.sql); !v.empty()) {
      return arrow::Status::Invalid("krn_shim_sql_lint rejected a planned selection "
                                    "(computation must not leave krn, data-layer D2): ",
                                    SqlLint::describe(v));
    }
    answered.push_back(seg.answers);
    plan.segments.push_back(std::move(seg));
  }

  // The region minus what the segments answer, in order.
  std::int64_t at = req.region.fromNs;
  for (const Interval& a : answered) {
    if (a.fromNs > at) plan.notIngested.push_back(Interval{at, a.fromNs});
    at = std::max(at, a.toNs);
  }
  if (at < req.region.toNs) plan.notIngested.push_back(Interval{at, req.region.toNs});
  return plan;
}

arrow::Result<L1Plan> planRegion(const IL1Store& store, const PlanRequest& req) {
  if (req.region.toNs <= req.region.fromNs || req.warmupSpanNs < 0) {
    return planFromCoverage(req, {});   // the same refusal, before asking the store
  }
  ARROW_ASSIGN_OR_RAISE(const RecordKind kind, chooseL1Kind(req.sources));
  const TimeRange wanted{satSub(req.region.fromNs, req.warmupSpanNs), req.region.toNs};
  ARROW_ASSIGN_OR_RAISE(const Completeness c, store.isComplete(req.symbol, kind, wanted));
  return planFromCoverage(req, c.covered);
}

}  // namespace krn::data
