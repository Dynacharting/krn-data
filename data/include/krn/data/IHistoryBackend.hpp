#pragma once
//
// L1 row source (ENC-1478 design, built by ENC-1771).
// IN THE BUILD: `IL1Store` and `ClickHouseL1Store` (src/ClickHouseL1Store.cpp).
//
// Design: docs/data-layer.md §1, §5.2, §8, §12.3; krn specs/2026-10-14-krn-data-layer
// D1, D2, D11; encultured-workspace specs/2026-12-01-chart-fill/SPEC.md §2.2 I1, I3
// and D-l.
//
// ============================================================================
// THIS INTERFACE SELECTS ROWS. IT DOES NOT COMPUTE VALUES.
// ============================================================================
//
// docs/data-layer.md §1 is the governing decision: ClickHouse is indexed,
// compressed, columnar STORAGE AND SELECTION, and krn performs 100% of the
// computation through one implementation of every operator.
//
// The reason is not architectural taste. A transpiler that reimplemented krn's
// math in SQL would produce small numerical differences — float accumulation
// order, bucket edge inclusivity, EMA seeding, gap handling — and this system
// exists to read differences of that size as signal. A discrepancy
// manufactured by the storage layer is indistinguishable from an indication,
// so there is no tolerance at which a second implementation is safe.
//
// Therefore the ONLY operations this interface pushes into the store are
// lossless by construction — a row either satisfies a predicate or it does
// not, and no arithmetic happens on the way:
//
//     permitted : WHERE on symbol / ts_event / provider_seq
//                 partition pruning
//                 column projection (bare column names only)
//                 ORDER BY matching the physical primary key
//
//     FORBIDDEN : any aggregate function    (avg, sum, min, max, count, argMin)
//                 any window function       (OVER, LAST_VALUE, exponentialMovingAverage)
//                 any expression in the projection list
//                 GROUP BY of any kind
//                 time bucketing            (toStartOfMinute, intDiv(ts, N))
//                 LIMIT                     (see below)
//
// LIMIT HAZARD. A LIMIT truncates a graph's warm-up region and so changes every
// value the graph emits. The sketch carried a raw-page `rawPageLimit` and a
// `beforeNs` cursor for a chart scroll-back shape; chart fill does not page L1
// (SPEC D-l: replay the whole range, run, filter), so ENC-1771 builds neither
// and `Selection` cannot express a LIMIT at all.
//
// THE READ RULE IS INSIDE `select`, NOT BESIDE IT (chart-fill §2.2 I3,
// data-layer D11: "completeness is recorded, never inferred, and an incomplete
// window fails"). Before a single row is read, `select` asks `isComplete` for
// every (symbol, kind) of the selection and refuses — a finding, with the first
// uncovered interval — if any is not covered. A caller cannot get a short
// answer by forgetting to ask first. The three cases a plain SELECT cannot tell
// apart are why:
//     the market was quiet          -> this is data
//     the provider has a hole       -> a `gaps` row (never from a seq jump:
//                                      venue seq is not contiguous per symbol,
//                                      docs §8.8, ENC-1506)
//     WE HAVE NOT INGESTED IT YET   -> nothing at all
//
// NO DERIVED LAYERS (docs §8.1). There is no L2, no rollup, no materialized
// bar table, no feature store.
//
// WHAT THE SKETCH HAD AND THIS DOES NOT (ENC-1771, recorded on the ticket):
//   * `latestSnapshotAtOrBefore` — Nick, 2026-12-01 (chart-fill Q11): "NO
//     SNAPSHOTS, ever"; the book plugin rebuilds from raw MBO (ENC-1757).
//   * `insert` / `flush` — krn never writes the raw path; the ingest job
//     (`krn_ingest`, IngestJob.cpp) is L1's one writer and stays on HTTP.
//   * `BackendCapabilities` — every field described a capability of the
//     removed methods or of a second backend.
//   * `FixtureL1Store` / `makeL1Store` — the service-free store for the
//     replay-parity gate is that gate's ticket's to design (ENC-1776).
//

#include <arrow/record_batch.h>
#include <arrow/result.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "krn/data/IngestWindows.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/TickRecord.hpp"

namespace krn::data {

// Half-open event-time range [fromNs, toNs) on ts_event. Half-open everywhere
// in this design: a closed upper bound double-delivers the boundary record on
// a splice. The store refuses `toNs <= fromNs`; there is no open-ended form
// on a read (a read of L1 is a read of the past).
struct TimeRange {
  std::int64_t fromNs = 0;
  std::int64_t toNs   = 0;
};

// One decoded, canonical batch plus what kind of rows it holds. Batches are
// single-kind: a batch mixing trades and book events would need the union
// schema §5 rejects. With no projection, `batch->schema()` equals
// `schemaFor(kind)` (metadata included), so `decodeTicks` / `decodeBookEvents`
// accept it as is.
struct CanonicalBatch {
  RecordKind                          kind = RecordKind::Trade;
  std::shared_ptr<arrow::RecordBatch> batch;
};

// The L1 `kind` string for a record kind — the value of `krn.ingest_windows.kind`
// and the event table's name. nullopt for a kind with no L1 table a read may
// select (Quote: the table is commented out of the DDL; BookSnapshot: chart
// fill never seeds from snapshots, Q11).
std::optional<std::string_view> l1KindName(RecordKind kind) noexcept;

// A PULL-based block stream, and pull is the point: krn computes slower than
// ClickHouse reads, so a push stream would deliver the whole window as fast as
// the wire allows and buffer a month in RAM. The consumer sets the pace
// (docs §5.2 requirement 3).
class IBlockStream {
public:
  virtual ~IBlockStream() = default;
  // std::nullopt when exhausted. An error ends the stream; a later call
  // returns the same error.
  virtual arrow::Result<std::optional<CanonicalBatch>> next() = 0;
  // Abandons the query. next() after cancel() returns std::nullopt.
  virtual void cancel() noexcept = 0;
};

// What rows to select. Deliberately NOT a query string and NOT an interval:
// there is no `interval` parameter anywhere in this interface, because an
// interval implies bucketing and bucketing is computation. Bars are produced
// by krn's nodes, from the rows this returns.
struct Selection {
  std::vector<std::string> symbols;   // at least one; each checked by isComplete
  TimeRange                range;     // half-open [fromNs, toNs) on ts_event
  RecordKind               kind = RecordKind::Trade;

  // Column projection, derived by the planner (ENC-1772) from the fields the
  // tree reads. Empty means every column of `kind`'s schema. Names must be
  // columns of `schemaFor(kind)`; the batch carries them in schema order, not
  // in the order given here.
  std::vector<std::string> columns;
};

class IL1Store {
public:
  virtual ~IL1Store() = default;

  virtual std::string_view name() const noexcept = 0;

  // INGEST COMPLETENESS (docs §12.3, data-layer D11). The verdict of
  // `krn::data::isComplete` (IngestWindows.hpp) — THE one implementation of
  // the read rule — over every `krn.ingest_windows` row recorded for
  // (symbol, kind). `complete` is true iff [range.fromNs, range.toNs) is
  // covered by the union of windows whose newest row is state = 1; `gap` names
  // the first uncovered piece. The kind is part of the question because the
  // rule is defined per (symbol, kind): a day ingested as trades says nothing
  // about its book. An error Status means the store could not be asked; it is
  // never an incomplete verdict.
  virtual arrow::Result<Completeness> isComplete(std::string_view symbol,
                                                 RecordKind kind,
                                                 TimeRange range) const = 0;

  // READ. Rows ordered by (symbol, ts_event, provider_seq) — the physical
  // primary key, so no sort executes. Refuses (a finding, Verdict.hpp) unless
  // isComplete holds for every symbol of `sel`; refuses (Invalid) a malformed
  // selection. Nothing is read before both checks pass. The stream asks
  // isComplete again when it is exhausted and fails (a finding) rather than
  // end if the answer changed during the read. A row L1 holds that is not
  // canonical is a finding too. The stream must not outlive the store.
  virtual arrow::Result<std::unique_ptr<IBlockStream>> select(
      const Selection& sel) const = 0;
};

// ---------------------------------------------------------------------------
// ClickHouse L1 over the native protocol
// ---------------------------------------------------------------------------
//
// TRANSPORT: NATIVE. B1 on the NVDA month (ENC-1662, data/bench/
// b1_nvda_results.md) measured native 1.8–2.5× faster than HTTP `FORMAT
// ArrowStream` in all 100 cells, so the read path speaks the native protocol
// through clickhouse-cpp v2.6.2 — the client B1 measured, at the same pin. The
// ingest job keeps its HTTP client (ClickHouseHttp.hpp): it is a writer, and
// moving it is not this ticket.
//
// clickhouse-cpp is a PRIVATE dependency of krn_data: no header in
// include/krn/data/ outside `ClickHouseNative.hpp` names it, so krn_data's
// consumers do not acquire its headers, and krn_engine acquires nothing (SPEC
// D14; tools/check_engine_isolation.py).
//
// ONE CONNECTION PER CALL. Each `select` opens its own connection, held by the
// returned stream until it is exhausted, cancelled or destroyed, and each
// `isComplete` opens one for its one query. A select occupies its connection
// for the stream's lifetime, so sharing one would serialise every reader
// behind the slowest consumer.
class ClickHouseL1Store final : public IL1Store {
public:
  struct Config {
    std::string   host = "127.0.0.1";
    std::uint16_t port = 9000;
    std::string   database{kL1Database};
    std::string   user = "default";
    std::string   password;              // from env; never from an INI file
    // `max_block_size` per select. ClickHouse 25.3 does not split a MergeTree
    // granule below it (B1), so it is an upper bound, not a promise.
    std::uint64_t selectBlockRows = 65536;
    // How `host`/`port` were chosen, for the startup log. Set by
    // resolveNativeConfig; free text otherwise.
    std::string   how;
  };

  explicit ClickHouseL1Store(Config cfg);
  ~ClickHouseL1Store() override;

  std::string_view name() const noexcept override;      // "clickhouse-l1"
  const Config& config() const noexcept;

  arrow::Result<Completeness> isComplete(std::string_view symbol, RecordKind kind,
                                         TimeRange range) const override;
  arrow::Result<std::unique_ptr<IBlockStream>> select(
      const Selection& sel) const override;

private:
  Config cfg_;
};

// The refusal `select` returns for one (symbol, kind) whose verdict is not
// complete: OK when `c.complete`, else a finding naming why (never ingested /
// a re-ingest in flight / not covered) and the first uncovered interval.
arrow::Status completenessRefusal(std::string_view symbol, RecordKind kind,
                                  TimeRange range, const Completeness& c);

// WHICH SERVER — the native-port twin of `ch::resolveTarget`'s precedence, for
// the same safety reason (an offset worktree must reach its OWN server):
//
//     explicit host:port  >  CH_NATIVE_PORT  >  9000 + STACK_PORT_OFFSET
//
// `tools/stack.sh` derives CH_NATIVE_PORT as 9000 + STACK_PORT_OFFSET. The
// host is 127.0.0.1 unless given. A malformed value is an error, never a
// fallback to the default port.
arrow::Result<ClickHouseL1Store::Config> resolveNativeConfig(
    const std::optional<std::string>& explicitHostPort);

}  // namespace krn::data
