#pragma once
//
// The region evaluator — one region of one keyed stream, computed from L1
// (ENC-1774). IN THE BUILD, in `krn_data_replay`.
//
// Design: chart-fill SPEC specs/2026-12-01-chart-fill/SPEC.md D-l (replay the
// raw inputs over the region plus warm-up, run the WHOLE tree, filter the
// outputs to the region at the end), D-o (a refused tree is unfillable, never
// filled approximately), D-p (warm-up; per-bucket no data; straddling
// buckets), §2.4 (how the replay is driven; the capture point), M4 (warm-up
// met during replay by widening backward), treaty `dataplane.v1.KeyRange` /
// `RegionEnd.not_ingested`.
//
// ONE EVALUATION, IN ORDER.
//   1. The process must be the fill process (FillProcess.hpp).
//   2. A ReplaySource is built (it registers the market plugin and any further
//      plugins), then krn's tree walk `engine::analyzeFill` judges the tree.
//      Any refusal is UNFILLABLE, each named. So is an output with no
//      event-time key (D-l: it cannot be selected from L1), an L1 source name
//      this repo does not know, and a tree that declares no L1 source.
//   3. The region's event-time range is the union of the bucket SPANS that
//      overlap the requested [lo, hi] (manager ruling on ENC-1774, option 1):
//      a bucket straddling either edge is in it. The planner (L1Planner.hpp)
//      turns that range plus the walk's summed `warmup.spanNs` into one
//      replay segment per run of complete coverage, and the rest is
//      not-ingested.
//   4. Each segment is replayed into a FRESH engine with the tree built on it
//      (a `WarmupLedger` on `Deps::warmup`, a capturing Responder as the
//      terminal). The replay stops at the segment's first whole bucket and
//      asks whether the tree is warm there: at least `warmup.count` records
//      replayed (computers and providers), and the ledger `satisfied()`
//      (nodes that report). `unreported` is UNFILLABLE. If not warm, the start
//      moves back to the start of the WHOLE ingested window (a surviving
//      `krn.ingest_windows` row) before it, inside the same run, and the
//      segment is replayed again from scratch. When the run's start is reached
//      and the tree is still cold, the data has run out: the replay goes on a
//      bucket at a time, and every bucket before the first boundary at which
//      the tree is warm is NO DATA (not-ingested; D-p, Nick 18:59Z). Warm is
//      monotone (Fillability.hpp) for every node but the ones that carry a
//      silence (krn ENC-1902: Filter, Switch, GroupSplit, Aggregate), which 5b
//      reads again.
//   5. The rest of the segment is replayed. A window hands a bucket on only
//      when a later value arrives, and a value may pass through every window
//      of the tree, so the replay continues past the segment's last bucket
//      by the tree's summed span and one bucket more, inside the same run, in
//      one read. HISTORY = LIVE ACROSS A DATA GAP (ENC-1906): live hands a
//      bucket on at the next event after it, however far away (Friday's last
//      bar closes on Monday's first trade). So until every tree's output has
//      emitted a key at or after the segment's last bucket end, the replay
//      reads on, in one read to the run's end that stops at the first venue
//      message after that output (ReplaySource::setStop), so it never
//      replays the next session for one bar. The output is the evidence,
//      not a row's time: a window stamps a closed bucket with its own last
//      value's time, so after a gap one row does not carry a hand-on through
//      a chain of windows. A bucket's answer, and whether it is no data,
//      does not depend on how wide the request is (5b pins a pending ledger
//      to its bucket so that this holds there too, ENC-1933).
//   5a. WARM/COLD (ENC-1901, krn ENC-1839, M4). Every output carries
//      `StreamValue::warm`. A region bucket (inside the region, at or after
//      the ledger's warm boundary) that holds ANY cold output is COLD. While
//      one is, the start moves back by one whole ingested window, as in 4, and
//      the segment is replayed again from scratch (the ledger is asked again
//      too: it covers a bucket that is silent because a node upstream was
//      cold, which no output can mark). When the run's start is reached, the
//      buckets still cold are NO DATA (not-ingested), never empty, and none of
//      their outputs is returned, warm or cold.
//   5b. THE SECOND LEDGER READ (ENC-1914, krn ENC-1902 option A). After the
//      replay's last record (the tail of 5 included), the tree's ledger is
//      asked again. A cold value a Filter or Switch dropped with nothing passed
//      after it, a GroupSplit child built after the lower edge, or an
//      Aggregate's unproven barrier phase has no later output to carry its
//      cold bit; only the ledger shows it. A `pending` entry there is treated
//      as a cold region bucket: the start moves back one whole ingested
//      window and the segment is replayed from scratch, both reads made
//      again. `unreported` is UNFILLABLE.
//   5c. BEFORE EVERY MESSAGE (ENC-1933). Between the lower-edge read and the
//      end read, the ledger is also read before every venue message
//      (ReplaySource::setBeforeMessage: every earlier message applied, no
//      extra L1 read), so a pending verdict is pinned to the ONE message
//      that raised it, in bucket F. (Reading only at bucket boundaries is
//      not enough: after a data gap the last key before a boundary can be
//      the gap's far side, and L below would then reach back over buckets a
//      narrower request answers.) A failed check is
//      treated as a pending end read: widen while a window is left. When the
//      run's start is reached:
//        * L, the lowest bucket a value dropped in F can concern, is the
//          least of F less the summed warm-up span, the bucket of the last
//          key emitted before that message (output keys rise, so this holds
//          across a data gap too) and the bucket of every key it emitted;
//          with none emitted before, the region's first warm bucket.
//        * [warmFrom, L) keeps its answer; [L, F + g) is NO DATA (D-p,
//          D-s (ii)); [F + g, the segment's end) is evaluated again as a
//          region of its own (its own planned start, widening, reads and
//          checks), as a request starting there would be.
//      WIDTH: without this the wider request's whole segment was no data
//      where a narrower one answered, at either edge. Upper: the replay's
//      last record moves with the request's upper end, so a wide request
//      reads a silence a narrow one never reaches; now only the buckets from
//      the silence's on are affected. Lower: a region starting at the run's
//      start has no window to widen to, so a silence after its lower edge (a
//      GroupSplit child built after it, say) failed it whole; now only that
//      bucket is no data, and the rest, evaluated again, widens past it
//      exactly as a narrower request does. Each rest starts at least a bucket
//      later, so this ends; it costs one more replay per failure. With no
//      message after the lower-edge read, nothing pins it and the segment is
//      no data (ENC-1914's answer).
//      In a shared replay the read-on reaches the LAST tree's hand-on, so a
//      failed check or a pending end read there is retried alone (the batch
//      stays byte-identical to each tree alone).
//   6. The FILTER (D-l, at the end): an output is returned iff it is warm, its
//      bucket's span overlaps [lo, hi] and the bucket was computed warm inside
//      one segment. Every emission of such a bucket is returned, in order, with
//      the watermark the Responder stamped (lossless: the per-key merge keeps
//      the highest; SPEC §2.4). Nothing is filtered by an output's event time:
//      the output-key filter wins (I2 as refined by D-p).
//   7. NOT INGESTED is [lo, hi] minus the spans of the buckets computed, as
//      inclusive ranges over the event-time key, so a marker never covers a
//      returned bucket (treaty "RECORDS WIN"). A computed bucket with no
//      output is answered empty and is not marked: its data was ingested.
//      A bucket is computed when every input it depends on was ingested
//      (treaty RegionEnd.not_ingested), and the later value that hands a
//      window's bucket on is one of them. So a bucket [b, b + g) counts as
//      computed (SETTLED) when the stream has emitted at or after its key:
//      live's hand-on, observed in the output (ENC-1906; a row's time is not
//      evidence, since a window stamps a closed bucket with its own last
//      value's time). Only after the last data of a run can a bucket be
//      unsettled: one after the last emission there is no data, not empty,
//      since nothing shows whether it was quiet or never handed on.
//
// A RECORD MAY BE KEYED JUST BELOW `lo`: the bucket straddling the lower edge
// (ruling above; treaty's wording is ENC-1877).
//
// KEYS (ENC-1876). Every declared key's value is read from the ENC-1834
// carrier, `StreamValue::keys`, by the key's name and in its declared dtype,
// in `readOutputKey` — the one place keys are read. At the capture point the
// Responder has rewritten that carrier to the full key tuple (the event-time
// key as int64 ns of its bucket start) or to nothing when a declared key had
// no valid value; a declared key with no valid value is a finding, never a
// dropped or kept record. Every named range is applied by `regionKeepsKey`:
// a gridded key's record is in the region when its bucket's span overlaps
// [lo, hi] (ruling on ENC-1774, option 1), an ungridded key's when its value
// lies in [lo, hi]. Only the event-time range reaches L1 (D-l: no per-key
// pushdown); the others filter the outputs at the end. Nothing here names a
// node type, a field or a chart.
//
// NO WALL CLOCK. Every bound is event time from the request and from L1's own
// ingest record (D-f).
//
// ONE EVALUATION AT A TIME PER PROCESS (§2.4 item 3): ReplaySource claims the
// process for each engine, so a concurrent evaluation fails to build its
// engine.
//

#include <arrow/result.h>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "krn/OutputKey.hpp"
#include "krn/StreamValue.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/engine/IConnector.hpp"
#include "krn/market/MarketConfig.hpp"
#include "krn/util/Config.hpp"

namespace krn::data {

// One requested range, inclusive [lo, hi], in the key's own units and dtype
// (treaty KeyRange). A key not named is unbounded.
struct RegionKeyRange {
  std::string     key;
  OutputKeyScalar lo;
  OutputKeyScalar hi;
};

struct RegionRequest {
  // The tree, in the subscribe request's shape (`{streamKey, field, node?,
  // pipeline?}`, what `tree::buildForRequest` builds). Must outlive the call.
  const rapidjson::Value*     tree = nullptr;
  std::vector<RegionKeyRange> ranges;
};

// An inclusive range over the event-time key (ns), as treaty's
// `RegionEnd.not_ingested` carries it. An end the request left unbounded is
// INT64_MIN or INT64_MAX.
struct EventTimeRange {
  std::int64_t lo = 0;
  std::int64_t hi = 0;
  bool operator==(const EventTimeRange&) const noexcept = default;
};

struct RegionRecord {
  std::vector<OutputKeyScalar> key;     // one value per RegionResult::keys
  StreamValue                  value;   // as the Responder sent it, watermark stamped
};

struct RegionResult {
  // UNFILLABLE (D-l, D-o, §2.4 item 1): the tree cannot be filled; each
  // refusal names its culprit. Nothing else below is meaningful then.
  bool                     unfillable = false;
  std::vector<std::string> refusals;

  std::vector<OutputKey>      keys;          // the stream's declared keys
  std::vector<RegionRecord>   records;       // every emission inside the region, in order
  std::vector<EventTimeRange> notIngested;   // inside the requested event-time range

  struct Stats {
    std::uint64_t engines   = 0;   // replay engines built (one per attempt)
    std::uint64_t widenings = 0;   // times a segment's start moved back a window
    std::uint64_t rows      = 0;   // L1 rows replayed, over every attempt
  } stats;
};

struct RegionEvaluatorOptions {
  util::Config         engine{};   // copied for every engine; never dispatched itself
  market::MarketConfig market{};
  // Further plugins for one engine, `registerWith`'d after the market plugin.
  // Called once per engine; may be empty.
  std::function<std::vector<std::unique_ptr<engine::IConnector>>()> plugins;
};

// Evaluates one region. Status errors: Invalid for a malformed request or
// range, or a tree that does not build (with the build's message), or when
// the process is not the fill process; a finding when an output lacks a
// declared key's valid value; the store's own errors and findings, passed
// through.
//
// A status that is the REQUEST's fault (a malformed range, a tree that does
// not build) is tagged `asRequestError`; every other status (the store, the
// replay, the process, a finding) is not. krn_fill answers the first REJECTED
// and the rest FAILED (ENC-1775), so a retryable failure (a re-ingest racing
// the read) is never a permanent refusal.
arrow::Result<RegionResult> evaluateRegion(const IL1Store& l1, const RegionRequest& req,
                                           const RegionEvaluatorOptions& opts);

// SEVERAL REGIONS, SHARED REPLAYS (ENC-1897; chart fill D-y, D-l). A view
// asks for several trees over one region (an OHLC chart is four), and the
// replay of the L1 rows is the cost. `evaluateRegions` answers each request
// exactly as `evaluateRegion` alone would (`out[i]` for `reqs[i]`), but the
// requests that replay the same rows share one engine:
//
//   * A COHORT is the requests whose symbol, table, event-time grid, summed
//     warm-up span, region and coverage are equal, so their plans are the
//     same segment for segment. Each segment of a cohort is replayed once,
//     with every member's tree built on the one engine (its own nodes,
//     ledger and capture), and filtered per tree.
//   * Each tree makes EXACTLY the replay calls it would make alone, so its
//     answer is byte-identical. Where the members' warm-up verdicts differ,
//     the trees that would go on with this engine do, and the others start
//     again in a fresh engine, as each would alone: a cold tree that would
//     widen widens (a fresh engine either way), and one whose data ran out
//     while another warmed replays the segment again bucket by bucket. A
//     tree with a cold region bucket after the tail (5a) widens alone the
//     same way, while the others keep their answers. A
//     tree that does not build, or turns out unreported, answers alone and
//     the rest carry on without it.
//   * Requests in different cohorts are evaluated one cohort after another.
//
// CANCELLATION. When `cancel` is set, the evaluation stops at the next venue
// message of a replay (ReplaySource::setCancel) or the next step, and the
// whole call answers arrow Cancelled; nothing of it is kept. A store error
// that happens to be Cancelled while `cancel` is clear is that request's
// FAILED, never a cancellation. Nothing reads a clock.
//
// The outer status is only ever Cancelled; every other outcome, including
// each request's own error, is in its slot.
arrow::Result<std::vector<arrow::Result<RegionResult>>> evaluateRegions(
    const IL1Store& l1, const std::vector<RegionRequest>& reqs,
    const RegionEvaluatorOptions& opts, const std::atomic<bool>* cancel = nullptr);

class RequestErrorDetail : public arrow::StatusDetail {
public:
  const char* type_id() const override { return kTypeId; }
  std::string ToString() const override { return "the region request's own fault"; }
  static constexpr const char* kTypeId = "krn::data::RequestErrorDetail";
};
// Tags `s` (unchanged when OK) / whether `s` carries the tag.
arrow::Status asRequestError(arrow::Status s);
bool isRequestError(const arrow::Status& s);

// THE OUTPUT-KEY FILTER for a gridded key: whether the bucket [v, v + grid)
// overlaps the inclusive [lo, hi] (ruling on ENC-1774, option 1: the same at
// both edges, so a bucket straddling `lo` is kept). Overflow-safe for any lo.
bool regionKeepsBucket(std::int64_t v, std::int64_t grid, std::int64_t lo, std::int64_t hi);

// The output-key filter for ANY ordered key, in its declared dtype: a gridded
// key keeps the bucket [v, v + grid) when it overlaps the inclusive [lo, hi]
// (as `regionKeepsBucket`), an ungridded key keeps v when lo <= v <= hi. The
// arms of v, lo, hi and the grid must match the key's dtype (the evaluator
// checks the request and `readOutputKey` the value before this is asked).
bool regionKeepsKey(const OutputKey& key, const OutputKeyScalar& v, const OutputKeyScalar& lo,
                    const OutputKeyScalar& hi);

// THE ONE PLACE AN OUTPUT'S KEY VALUES ARE READ: one value per key, in
// `keys` order, each found by name on the ENC-1834 carrier `sv.keys`. A
// declared key that is absent, whose arm does not match its dtype, or whose
// FLOAT64 value is not finite, is a finding.
arrow::Result<std::vector<OutputKeyScalar>> readOutputKey(const std::vector<OutputKey>& keys,
                                                          const StreamValue& sv);

}  // namespace krn::data
