#pragma once
//
// THE SHIM — design sketch (ENC-1478, docs/data-layer.md §5).
// NOT IN THE BUILD. See data/README.md.
//
// The centerpiece. It makes ClickHouse behave as an indexed column store for
// krn's benefit, and gets rows into krn fast enough that krn's own compute is
// the bottleneck rather than the I/O.
//
// THREE PARTS, AND THE FIRST IS THE WHOLE DESIGN:
//
//   Planner  — analyses the graph's DATA DEPENDENCIES. It does NOT translate
//              the graph's MATH. That distinction is why this is safe and a
//              transpiler is not (docs §1.1).
//   Lint     — rejects any generated SELECT containing computation. A
//              structural guarantee, enforced at build time, replacing what a
//              two-engine parity diff could only have done with a tolerance.
//   Transport+decode — column blocks in, POD out, one conversion point.
//

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "krn/Result.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/Schema.hpp"


namespace krn::data {

// ---------------------------------------------------------------------------
// Planner and Lint — BUILT ELSEWHERE (ENC-1772)
// ---------------------------------------------------------------------------
//
// The planner is `krn/data/L1Planner.hpp` (region event_time range + summed
// warm-up -> one-table selections, chart-fill D-l, D-p, D-i), the lint is
// `krn/data/SqlLint.hpp` (`krn_shim_sql_lint`), and `renderSelect` is
// `selectSql` in `krn/data/L1Select.hpp`. What this sketch had and they do not:
// a JSON-walking planner (the tree walk is krn's `engine::analyzeFill`,
// ENC-1764, wired by ENC-1774), column projection, (symbol, day) shards and the
// cross-symbol flag (a multi-stream tree is unfillable, D-o), and
// `requireCompleteWarmup` (never-ingested warm-up is no data, D-p, 18:59Z).
// The sketch's `QueryPlan` is only forward-declared, because `Shim::run`
// below still names it; the built plan is `L1Plan`.
struct QueryPlan;

// ---------------------------------------------------------------------------
// Transport + decode
// ---------------------------------------------------------------------------

struct ShimConfig {
  // Bounded buffering. ClickHouse reads faster than krn computes; without a
  // bound a month-long research scan buffers a month in RAM (docs §5.2).
  std::size_t  maxQueuedBlocks = 0;
  std::size_t  blockRows = 0;        // tuned to cache
  // Degree of shard parallelism. Per-shard execution is single-threaded by
  // the determinism contract (docs C7); parallelism is ACROSS shards, which
  // is why it costs nothing semantically.
  std::uint32_t shardConcurrency = 1;
};

// Drives a QueryPlan against an IL1Store and delivers decoded records.
//
// ONE CONVERSION POINT, COLUMN-WISE. No rapidjson::Document is constructed
// anywhere on this path; this is the Dispatcher::onRecord entry point (docs
// C2), and it is a net REDUCTION in per-tick work versus the shipped JSON
// ingress.
class Shim {
public:
  using TickFn = std::function<void(const TickRecord&)>;
  using BookFn = std::function<void(const BookRecord&)>;

  Shim(std::shared_ptr<IL1Store> store, ShimConfig cfg);
  ~Shim();

  // Executes every shard of the plan. Blocks until complete.
  //
  // Per-shard ordering is the physical primary key order — (symbol, ts_event,
  // provider_seq) — and the transport must not interleave parts in a way that
  // breaks it (docs §5.2 requirement 4).
  //
  // Refuses a plan whose `crossSymbol` is true unless shardConcurrency == 1.
  krn::Result<void> run(const QueryPlan& plan, TickFn onTick, BookFn onBook);

  SymbolTable& symbols() noexcept;

  struct Stats {
    std::uint64_t blocksRead   = 0;
    std::uint64_t rowsDecoded  = 0;
    std::uint64_t bytesRead    = 0;
    std::uint64_t shardsRun    = 0;
    std::uint64_t stallsOnBackpressure = 0;   // krn is the bottleneck: good
  };
  Stats stats() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

} // namespace krn::data
