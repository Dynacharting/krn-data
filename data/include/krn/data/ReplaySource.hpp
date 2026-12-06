#pragma once
//
// ReplaySource — L1 rows into a pool-less engine and the market plugin
// (ENC-1773). IN THE BUILD, in `krn_data_replay`, never in `krn_data`.
//
// Design: encultured-workspace specs/2026-12-01-chart-fill/SPEC.md D-l and
// §2.4 ("How the replay is driven", item 3, item 4); D-e (krn_fill links the
// engine AND krn-common's plugin), D-f (no wall clock), D-g (history = live).
//
// WHAT IT IS. One replay engine: a fresh `AtomicStore`, a fresh `Dispatcher`
// with NO thread pool (nodes run inline, `Dispatcher.cpp`), the market plugin
// and any further plugins with `registerWith` called and `start()` NEVER
// called (connectors arm their own timers there), and `setSymbolTable` done
// before the first row. A tree is built on it with `deps()`; then `replay`
// streams the selected L1 rows into it in (ts_event, provider_seq) order.
//
// ONE ROUTE FOR MARKET ROWS (ruling on ENC-1773, applying D-g). Every
// `trades` and `book_events` row goes through krn-common's
// `feed::RecordAdapter` into `feed::IngressApplier` (ENC-1768) — the same
// entry the live feed uses — wired to this engine's Dispatcher and to the
// plugin's own `OrderBookManager` and flow observers. `Dispatcher::onRecord`
// is NOT called for those rows: the adapter already ticks the engine with
// the live trade tick (`lastPrice`, `volume`), and a second `onRecord` of the
// same row would ingest every trade twice under different field names. So the
// engine sees exactly the fields live sees. Consequence: a tree with no
// market plugin gets no ticks from this source (ENC-1776's engine-only parity
// tree needs its own feed).
//
// EVENT TIME, NO CLOCK. Every row's ts_event reaches the engine as
// `Event::eventTimeNs` (the adapter's `timestampNs`, IngressApplier → onTick),
// so every value carries it (ENC-1760's comment on this ticket). Nothing here
// reads a clock or arms a timer; the io_context handed to the plugins is never
// run, and `pendingIoWork()` is how a test asserts no plugin armed one.
//
// ONE REPLAY ENGINE PER PROCESS AT A TIME (§2.4 item 3). The engine's
// registries are process-wide singletons, and the market plugin registers its
// `ob.*` provider, its config namespaces and its `tick` computer factory into
// them. Event-computer factories APPEND, so a second plugin instance in the
// same process would give the second Dispatcher two `tick` computers and
// double every computed value. Constructing a ReplaySource therefore CLAIMS
// the process (a second live one throws) and RESETS the plugin-written
// registries (event computers, config namespaces, atomic providers, ingress
// kinds, protocols) before `registerWith`, so each engine is what a fresh
// `krn_fill` process would build. Node types and worker functions are the
// engine's own builtins and are left alone. Never construct one inside a live
// `krn_server`: it is for `krn_fill` and tests.
//
// ORDER. The store returns rows ordered by (symbol, ts_event, provider_seq).
// `replay` opens one stream per symbol and merges them on
// (ts_event, provider_seq), ties going to the symbol listed first in the
// selection. The rows of one venue message — one symbol's (ts_event,
// provider_seq) — are taken together and put in an order defined by their own
// content, because the store's ORDER BY does not order them and ClickHouse may
// return sort-key ties differently on two reads. So the order is total and
// does not depend on the read. A message's rows stay adjacent, which is what
// the adapter's one-message-one-frame grouping needs. A stream that returns a
// row behind the previous one is a finding, never silently re-sorted.
//
// CONFIG. `Options::engine` is the Dispatcher's config and the plugins'; its
// parked keys are dispatched after `registerWith`, as krn_host does, so a
// plugin runs on the same `market.source.*` / `flow.*` settings as live.
//
// NOT HERE: choosing the range, the kind or the warm-up (the planner,
// ENC-1772); building the tree, capturing at the Responder and filtering to
// the region (the evaluator, ENC-1774).
//

#include <arrow/result.h>
#include <arrow/status.h>

#include <boost/asio/io_context.hpp>

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "krn/AtomicStore.hpp"
#include "krn/Dispatcher.hpp"
#include "krn/TreeBuilder.hpp"
#include "krn/data/BookRecord.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/TickRecord.hpp"
#include "krn/engine/IConnector.hpp"
#include "krn/engine/SymbolTable.hpp"
#include "krn/feed/RecordAdapter.hpp"
#include "krn/market/MarketConfig.hpp"
#include "krn/util/Config.hpp"

namespace krn::market { class MarketConnector; }
namespace krn::feed   { class IngressApplier; }

namespace krn::data {

struct ReplayStats {
  RecordKind    kind = RecordKind::Trade;
  std::uint64_t rows    = 0;   // L1 rows handed to the adapter
  std::uint64_t batches = 0;   // canonical batches read
  std::int64_t  firstTsEventNs = 0;   // of the first row; 0 when none
  std::int64_t  lastTsEventNs  = 0;   // of the last row
  bool          stopped = false;      // ended early by the stop flag (setStop)
  feed::RecordAdapter::Stats adapter;  // cumulative over this engine's replays
};

class ReplaySource {
public:
  struct Options {
    // The Dispatcher's config. `threadPoolSize` is irrelevant: there is no pool.
    util::Config engine{};
    // The market plugin's config (TA periods, negative prices, ITCH tz).
    market::MarketConfig market{};
    // Further plugins, `registerWith`'d after the market plugin, in order.
    // `start()` is never called on any of them.
    std::vector<std::unique_ptr<engine::IConnector>> plugins;
  };

  explicit ReplaySource(Options opts);
  // Calls `stop()` on every plugin in reverse order (never `start()`), and
  // releases the process.
  ~ReplaySource();

  ReplaySource(const ReplaySource&)            = delete;
  ReplaySource& operator=(const ReplaySource&) = delete;

  // ---- the engine a tree is built on ------------------------------------
  Dispatcher&                dispatcher() noexcept { return *dispatcher_; }
  AtomicStore&               store()      noexcept { return *store_; }
  const SymbolTable&         symbols() const noexcept { return symbols_; }
  market::MarketConnector&   market() noexcept { return *market_; }
  // store + dispatcher, pool null: the §2.4 replay shape. Construct a fresh
  // `Deps` per request (TreeBuilder.hpp): this returns a new one each call.
  tree::Deps                 deps() noexcept;

  // ---- the replay ---------------------------------------------------------
  // Selects `sel` from `l1` (which applies the completeness read rule, I3) and
  // streams every row, in order, through the adapter, then flushes the last
  // buffered venue message. `sel.kind` must be Trade or BookEvent, and one
  // engine takes one kind (D-i: never both tables); a second kind is Invalid.
  // `sel.columns` must be empty: the adapter reads whole rows. May be called
  // again with a later range of the same kind; the engine's state carries on.
  arrow::Result<ReplayStats> replay(const IL1Store& l1, const Selection& sel);

  // ---- cancellation (ENC-1897) ---------------------------------------------
  // While `flag` is set, `replay` stops before the next venue message reaches
  // the adapter and answers arrow Cancelled. The check is a relaxed load, once
  // per message; nothing here reads a clock. A cancelled replay leaves the
  // engine part-fed, so the caller discards it. `flag` must outlive every
  // later `replay`; nullptr (the default) never cancels.
  void setCancel(const std::atomic<bool>* flag) noexcept { cancel_ = flag; }

  // ---- an early, normal end (ENC-1906) --------------------------------------
  // While `flag` is set, `replay` stops before the next venue message reaches
  // the adapter, flushes the buffered one as at a normal end, and answers OK
  // with `ReplayStats::stopped`. The region evaluator sets it from its capture
  // once every tree has handed its last region bucket on, so a read forward
  // to the end of a run ends there. The same relaxed load, once per message,
  // as the cancel; no clock. `flag` must outlive every later `replay`;
  // nullptr (the default) never stops.
  void setStop(const std::atomic<bool>* flag) noexcept { stop_ = flag; }

  // ---- between venue messages (ENC-1933) ------------------------------------
  // When set, `replay` calls `hook(ts)` before each venue message reaches the
  // adapter, `ts` being that message's ts_event. Every earlier message has
  // been applied by then: the adapter's buffered message is flushed first,
  // exactly as the adapter itself does when a new message starts, so the
  // engine is between values and a WarmupLedger may be read. The hook may set
  // the stop flag (setStop); the replay then ends before this message, as
  // above. On the replay thread; no clock. Empty (the default) calls nothing.
  void setBeforeMessage(std::function<void(std::int64_t)> hook) { before_ = std::move(hook); }

  // ---- the no-timer assertion ---------------------------------------------
  // Whether anything is pending on the io_context the plugins were given: an
  // armed timer, a pending async operation, or a posted handler. Polls it once
  // (runs only handlers already due, which nothing should have posted) and
  // reports true unless it then ran out of work. Never blocks, never waits.
  struct IoWork {
    std::size_t handlersRun = 0;   // handlers the poll found ready
    bool        pending     = false;  // work outstanding after the poll
    bool any() const noexcept { return handlersRun != 0 || pending; }
  };
  IoWork pendingIoWork();

  // The io_context the plugins registered with. Exposed so a test can prove
  // `pendingIoWork` sees an armed timer (its falsification).
  boost::asio::io_context& io() noexcept { return io_; }

private:
  arrow::Status claimKind(RecordKind kind);

  boost::asio::io_context                          io_;
  util::Config                                     cfg_;
  SymbolTable                                      symbols_;
  SymbolTable                                      venues_;
  std::unique_ptr<AtomicStore>                     store_;
  std::unique_ptr<Dispatcher>                      dispatcher_;
  std::unique_ptr<market::MarketConnector>         market_;
  std::vector<std::unique_ptr<engine::IConnector>> plugins_;   // market_ excluded
  std::unique_ptr<feed::IngressApplier>            applier_;
  std::unique_ptr<feed::RecordAdapter>             adapter_;
  const std::atomic<bool>*                         cancel_ = nullptr;
  const std::atomic<bool>*                         stop_   = nullptr;
  std::function<void(std::int64_t)>                before_;
  bool                                           haveKind_ = false;
  RecordKind                                       kind_ = RecordKind::Trade;
};

// ---- field-for-field copies into the adapter's mirrors (ENC-1768) ----------
// Exposed for the tests that pin them; `replay` is their only caller.
feed::MboRecord   toMboRecord(const BookRecord& r) noexcept;
feed::TradeRecord toTradeRecord(const TickRecord& r) noexcept;

}  // namespace krn::data
