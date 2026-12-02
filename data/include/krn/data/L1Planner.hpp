#pragma once
//
// The region planner: a region's event_time range plus the tree's summed
// warm-up, to an L1 selection (ENC-1772). IN THE BUILD, in `krn_data`.
//
// Design: chart-fill SPEC specs/2026-12-01-chart-fill/SPEC.md D-l (replay the
// raw inputs over the event_time range plus warm-up), D-p (warm-up summed
// through the tree; judged per bucket; never-ingested history is no data),
// D-i (trades or MBO, never both), D-s (ii) (not-ingested is a sub-range
// marker inside the reply, not an error), §2.2 I1 (only symbol / ts_event /
// provider_seq reach L1), I3 (completeness is recorded, never inferred), M4.
//
// WHAT IT TAKES, DIRECTLY. The planner does not walk a tree. Its inputs are
// what the tree walk (krn ENC-1764 `engine::analyzeFill`) and the components'
// fill declarations will hand it, as plain values:
//
//   * `warmupSpanNs` — `FillAnalysis::warmup.spanNs`, the declared spans of
//     event time summed through the tree (D-p).
//   * `sources`      — the UNION of the L1 sources the tree's components
//     declare they read (manager ruling on ENC-1772, 2026-12-02: each provider
//     or computer declares trades or MBO in its fill declaration; the market
//     plugin's declaration is ENC-1769's). Never inferred from a field or
//     provider NAME: a new type needs only its own declaration (P0).
//
// Wiring `analyzeFill` and those declarations into a `PlanRequest` is the
// region evaluator's (ENC-1774), once krn-common's engine pin carries ENC-1764.
// So is everything the walk cannot plan: the record counts
// (`warmup.count`) and the nodes that `reportsWarmup` are met by widening the
// replay backward by whole ingested windows (M4), not here.
//
// TRADES OR MBO, NEVER BOTH (D-i, data-layer D12). A tree whose sources are
// trades only reads `trades`. A tree that needs the book reads `book_events`.
// A tree that needs both also reads `book_events` ONLY: trades are derived
// from the MBO executions (krn-common's RecordAdapter, ENC-1768, marks them
// book-neutral). Every plan names exactly one table, by construction, and a
// tree that declares no L1 source is unfillable (it cannot be selected).
//
// WARM-UP AND NEVER-INGESTED HISTORY (D-p as amended, Nick 18:59Z; D-s (ii)).
// A point t of the region can be computed iff its whole warm-up
// [t - warmupSpanNs, t] lies inside ONE run of complete L1 coverage for
// (symbol, kind) — the read rule's `covered` (IngestWindows.hpp). Every other
// point is NOT INGESTED: answered as empty space, inside the same reply, and
// the rest of the region is answered normally. There is no data-gap error and
// no special case: a region none of which can be computed is a plan with no
// segments whose `notIngested` is the whole region. This is the input-side
// rule; the evaluator judges each output bucket against it, and for a bucket
// straddling the region's lower edge the output-key filter wins (I2, D-p).
//
// SEGMENTS. Each run of coverage that answers part of the region becomes one
// segment: a selection over [answers.from - warmupSpanNs, answers.to), all of
// it inside that run, so `IL1Store::select`'s read rule (I3) holds for it.
// Segments are replayed independently, each into a fresh engine: a
// never-ingested hole is no data, and nothing computed before it carries
// across it.
//
// NO WALL CLOCK. Every bound here is event time from the request and from
// L1's own ingest record; nothing reads a clock (D-f).
//
// THE LINT. Every segment's SQL is rendered by the store's own renderer
// (L1Select.hpp) and checked by `SqlLint`; a plan with a violation is refused,
// and `ClickHouseL1Store::select` checks the statement it sends again.
//

#include <arrow/result.h>

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/IngestWindows.hpp"
#include "krn/data/Schema.hpp"

namespace krn::data {

// The union of the L1 sources a tree's components declare they read.
struct L1Sources {
  bool trades = false;   // the `trades` table
  bool mbo    = false;   // `book_events` (MBO)

  L1Sources& operator|=(const L1Sources& o) noexcept {
    trades = trades || o.trades;
    mbo    = mbo || o.mbo;
    return *this;
  }
};

struct PlanRequest {
  std::string  symbol;             // one stream (a multi-stream tree is refused, D-o)
  TimeRange    region;             // the region's event_time range, half-open
  std::int64_t warmupSpanNs = 0;   // the tree's summed declared span (K5, D-p)
  L1Sources    sources;            // the union of declared sources
};

// One independent replay: `selection` covers [answers.fromNs - warmupSpanNs,
// answers.toNs), inside one run of complete coverage.
struct ReplaySegment {
  Selection   selection;   // one symbol, one kind, no projection
  Interval    answers;     // the part of the region this replay computes
  std::string sql;         // rendered against kL1Database and linted
};

struct L1Plan {
  RecordKind                 kind = RecordKind::Trade;   // the one table
  TimeRange                  region;
  std::int64_t               warmupSpanNs = 0;
  std::vector<ReplaySegment> segments;      // ordered by event time
  std::vector<Interval>      notIngested;   // region parts answered as no data
};

// D-i: the one table a tree reads. Invalid ("unfillable") when no source is
// declared.
arrow::Result<RecordKind> chooseL1Kind(const L1Sources& sources);

// The plan for `req` given the merged complete coverage of (symbol, kind)
// (`Completeness::covered`). Pure: no store, no clock. Invalid for an empty or
// inverted region, an empty symbol, a negative span, or no declared source;
// also for a segment whose SQL the lint rejects.
arrow::Result<L1Plan> planFromCoverage(const PlanRequest& req,
                                       const std::vector<Interval>& covered);

// Asks `store.isComplete` for the chosen kind over
// [region.fromNs - warmupSpanNs, region.toNs) and plans from its `covered`.
// An error is the store's (could not ask), never an incomplete verdict:
// incompleteness is `notIngested`.
arrow::Result<L1Plan> planRegion(const IL1Store& store, const PlanRequest& req);

}  // namespace krn::data
