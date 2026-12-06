// ReplaySource (ENC-1773). See krn/data/ReplaySource.hpp.
#include "krn/data/ReplaySource.hpp"

#include <algorithm>
#include <atomic>
#include <optional>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "krn/FunctionRegistry.hpp"
#include "krn/NodeRegistry.hpp"
#include "krn/atomic/AtomicProviderRegistry.hpp"
#include "krn/data/BookRecord.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/Verdict.hpp"
#include "krn/engine/Registries.hpp"
#include "krn/FunctionMap.hpp"
#include "krn/feed/IngressApplier.hpp"
#include "krn/market/MarketConnector.hpp"
#include "krn/util/Logger.hpp"

namespace krn::data {

namespace {

// §2.4 item 3: one replay engine per process at a time.
std::atomic<bool> gEngineClaimed{false};

// The registries a plugin's registerWith writes into, reset so the engine is
// what a fresh process builds (header: ONE REPLAY ENGINE PER PROCESS).
void resetPluginRegistries() {
  engine::EventComputerRegistry::clear();
  engine::ConfigNamespaceRegistry::clear();
  engine::IngressRegistry::clear();
  engine::ProtocolIngressRegistry::clear();
  AtomicProviderRegistry::clear();
}

feed::RecordSide sideOf(Side s) noexcept {
  switch (s) {
    case Side::Bid: return feed::RecordSide::Bid;
    case Side::Ask: return feed::RecordSide::Ask;
    case Side::None: break;
  }
  return feed::RecordSide::None;
}

krn::Aggressor aggressorOf(Aggressor a) noexcept {
  switch (a) {
    case Aggressor::Buy:  return krn::Aggressor::Buy;
    case Aggressor::Sell: return krn::Aggressor::Sell;
    case Aggressor::Unknown: break;
  }
  return krn::Aggressor::Unknown;
}

feed::RecordBookAction actionOf(BookAction a) noexcept {
  switch (a) {
    case BookAction::Add:      return feed::RecordBookAction::Add;
    case BookAction::Update:   return feed::RecordBookAction::Update;
    case BookAction::Delete:   return feed::RecordBookAction::Delete;
    case BookAction::Trade:    return feed::RecordBookAction::Trade;
    case BookAction::TickSize: return feed::RecordBookAction::TickSize;
    case BookAction::Clear:    return feed::RecordBookAction::Clear;
  }
  return feed::RecordBookAction::Add;  // unreachable: decode refuses out-of-domain bytes
}

const RecordHeader& headerOf(const TickRecord& r) noexcept { return r.header; }
const RecordHeader& headerOf(const BookRecord& r) noexcept { return r.header; }

// One symbol's stream, decoded a batch at a time, with its read position.
template <typename Rec>
struct Cursor {
  std::string                   symbol;
  std::unique_ptr<IBlockStream> stream;
  std::vector<Rec>              rows;
  std::size_t                   at = 0;
  bool                          done = false;
  bool                          haveLast = false;
  std::int64_t                  lastTs = 0;
  std::uint64_t                 lastSeq = 0;
};

template <typename Rec>
arrow::Status decodeInto(const CanonicalBatch& cb, RecordKind kind, SymbolTable& symbols,
                         SymbolTable& venues, std::vector<Rec>& out);

template <>
arrow::Status decodeInto<TickRecord>(const CanonicalBatch& cb, RecordKind kind,
                                     SymbolTable& symbols, SymbolTable& venues,
                                     std::vector<TickRecord>& out) {
  return decodeTicks(*cb.batch, kind, symbols, venues, out);
}

template <>
arrow::Status decodeInto<BookRecord>(const CanonicalBatch& cb, RecordKind,
                                     SymbolTable& symbols, SymbolTable& venues,
                                     std::vector<BookRecord>& out) {
  return decodeBookEvents(*cb.batch, symbols, venues, out);
}

// Make `c.rows[c.at]` the next row, reading batches as needed; `done` when the
// stream is exhausted. Checks the stream's own order.
template <typename Rec>
arrow::Status advance(Cursor<Rec>& c, RecordKind kind, SymbolTable& symbols,
                      SymbolTable& venues, std::uint64_t& batches) {
  while (!c.done && c.at >= c.rows.size()) {
    ARROW_ASSIGN_OR_RAISE(auto next, c.stream->next());
    if (!next) {
      c.done = true;
      break;
    }
    if (next->kind != kind) {
      return arrow::Status::Invalid("ReplaySource: store returned a batch of another kind for ",
                                    c.symbol);
    }
    ++batches;
    c.rows.clear();
    c.at = 0;
    ARROW_RETURN_NOT_OK(decodeInto<Rec>(*next, kind, symbols, venues, c.rows));
  }
  if (c.done) return arrow::Status::OK();
  const RecordHeader& h = headerOf(c.rows[c.at]);
  if (c.haveLast &&
      (h.tsEventNs < c.lastTs || (h.tsEventNs == c.lastTs && h.providerSeq < c.lastSeq))) {
    return asFinding(arrow::Status::Invalid(
        "ReplaySource: L1 returned ", c.symbol, " out of (ts_event, provider_seq) order: (",
        h.tsEventNs, ", ", h.providerSeq, ") after (", c.lastTs, ", ", c.lastSeq, ")"));
  }
  c.haveLast = true;
  c.lastTs   = h.tsEventNs;
  c.lastSeq  = h.providerSeq;
  return arrow::Status::OK();
}

// THE ORDER INSIDE ONE VENUE MESSAGE. L1's ORDER BY (symbol, ts_event,
// provider_seq) does not order the rows of one message, and ClickHouse returns
// sort-key ties in whatever order its parts and read threads produce, so the
// same query can hand them back differently on two runs. The adapter keeps
// record order within an action rank (two Adds, a T/F pairing at one price
// and size), so that would make the replay depend on the read. Every row of a
// message is therefore put in an order defined by its own content before the
// adapter sees it: a total order over every canonical column, identical
// whatever order the store returned the rows in.
auto contentKey(const TickRecord& r) {
  const RecordHeader& h = r.header;
  return std::make_tuple(static_cast<int>(r.kind), r.price, r.size,
                         static_cast<int>(r.aggressor), r.bookNeutral, r.tradeId, r.bidPx,
                         r.askPx, r.bidSz, r.askSz, r.bidCt, r.askCt, r.flags, h.tsRecvNs,
                         h.sessionId, h.venueId, h.instrumentId);
}
auto contentKey(const BookRecord& r) {
  const RecordHeader& h = r.header;
  return std::make_tuple(static_cast<int>(r.action), static_cast<int>(r.side),
                         static_cast<int>(r.aggressor), r.price, r.size, r.orderId,
                         r.priority, r.depth, r.epoch, r.flags, h.tsRecvNs, h.sessionId,
                         h.venueId, h.instrumentId);
}

// The k-way merge. `emit` takes each row in (ts_event, provider_seq) order,
// ties across symbols to the earlier cursor, and within one symbol's
// (ts_event, provider_seq) in content order (above). A message's rows are
// taken from their cursor together, across batch boundaries, so they reach
// the adapter adjacent.
template <typename Rec, typename Emit, typename Before>
arrow::Status mergeRows(std::vector<Cursor<Rec>>& cursors, RecordKind kind,
                        SymbolTable& symbols, SymbolTable& venues, ReplayStats& st,
                        const std::atomic<bool>* cancel, const std::atomic<bool>* stop,
                        Emit&& emit, Before&& before) {
  for (auto& c : cursors) {
    ARROW_RETURN_NOT_OK(advance(c, kind, symbols, venues, st.batches));
  }
  std::vector<Rec> group;
  for (;;) {
    // ENC-1897: between venue messages, never inside one.
    if (cancel != nullptr && cancel->load(std::memory_order_relaxed)) {
      return arrow::Status::Cancelled("ReplaySource: the replay was cancelled");
    }
    // ENC-1906: the same place, but the replay ends normally.
    if (stop != nullptr && stop->load(std::memory_order_relaxed)) {
      st.stopped = true;
      return arrow::Status::OK();
    }
    Cursor<Rec>* best = nullptr;
    for (auto& c : cursors) {
      if (c.done) continue;
      if (!best) { best = &c; continue; }
      const RecordHeader& a = headerOf(c.rows[c.at]);
      const RecordHeader& b = headerOf(best->rows[best->at]);
      if (a.tsEventNs < b.tsEventNs ||
          (a.tsEventNs == b.tsEventNs && a.providerSeq < b.providerSeq)) {
        best = &c;
      }
    }
    if (!best) return arrow::Status::OK();
    group.clear();
    const std::int64_t ts  = headerOf(best->rows[best->at]).tsEventNs;
    // ENC-1933: between messages, every earlier one applied (setBeforeMessage).
    // The hook may stop the replay before this message.
    if (before(ts) && stop != nullptr && stop->load(std::memory_order_relaxed)) {
      st.stopped = true;
      return arrow::Status::OK();
    }
    const std::uint64_t sq = headerOf(best->rows[best->at]).providerSeq;
    while (!best->done) {
      const Rec& r = best->rows[best->at];
      if (headerOf(r).tsEventNs != ts || headerOf(r).providerSeq != sq) break;
      group.push_back(r);
      ++best->at;
      ARROW_RETURN_NOT_OK(advance(*best, kind, symbols, venues, st.batches));
    }
    if (group.size() > 1) {
      std::sort(group.begin(), group.end(),
                [](const Rec& a, const Rec& b) { return contentKey(a) < contentKey(b); });
    }
    if (st.rows == 0) st.firstTsEventNs = ts;
    st.lastTsEventNs = ts;
    for (const Rec& r : group) {
      ++st.rows;
      emit(r);
    }
  }
}

}  // namespace

feed::MboRecord toMboRecord(const BookRecord& r) noexcept {
  feed::MboRecord m;
  m.tsEventNs   = r.header.tsEventNs;
  m.providerSeq = r.header.providerSeq;
  m.symbolId    = r.header.symbolId;
  m.action      = actionOf(r.action);
  m.side        = sideOf(r.side);
  m.aggressor   = aggressorOf(r.aggressor);
  m.price       = r.price;     // both int64 at 1e-9, kNoPrice == kRecordNoPrice
  m.size        = r.size;
  m.orderId     = r.orderId;
  m.priority    = r.priority;
  m.epoch       = r.epoch;
  return m;
}

feed::TradeRecord toTradeRecord(const TickRecord& r) noexcept {
  feed::TradeRecord t;
  t.tsEventNs   = r.header.tsEventNs;
  t.providerSeq = r.header.providerSeq;
  t.symbolId    = r.header.symbolId;
  t.price       = r.price;
  t.size        = r.size;
  t.aggressor   = aggressorOf(r.aggressor);
  return t;
}

static_assert(kNoPrice == feed::kRecordNoPrice,
              "krn-data's no-price sentinel must be the adapter's (ENC-1768 mirrors)");

ReplaySource::ReplaySource(Options opts) : cfg_(std::move(opts.engine)) {
  bool expected = false;
  if (!gEngineClaimed.compare_exchange_strong(expected, true)) {
    throw std::logic_error(
        "ReplaySource: another replay engine is live in this process; the market "
        "plugin's registries are process-wide (chart fill SPEC §2.4 item 3)");
  }
  try {
    // The engine's own builtins (first-wins, so idempotent).
    registerBuiltinFunctions();
    registerBuiltinNodeTypes();
    resetPluginRegistries();

    store_ = std::make_unique<AtomicStore>();
    store_->setCaps(static_cast<std::size_t>(std::max(0, cfg_.maxSymbols)),
                    static_cast<std::size_t>(std::max(0, cfg_.maxFieldsPerSymbol)));
    // NO POOL: nodes run inline on the replay thread (SPEC §2.4).
    dispatcher_ = std::make_unique<Dispatcher>(/*threadPool=*/nullptr, store_.get(), cfg_);
    // Before any row, or onRecord-shaped ingress drops everything (§2.4).
    dispatcher_->setSymbolTable(&symbols_);

    engine::EngineRegistries regs{
        &cfg_, /*pool=*/nullptr, store_.get(), dispatcher_.get(), /*shutdown=*/nullptr, &io_,
        &engine::EventTypeRegistry::singleton(),
        &engine::EventComputerRegistry::singleton(),
        &engine::NodeTypeRegistry::singleton(),
        &engine::IngressRegistry::singleton(),
        &engine::ConfigNamespaceRegistry::singleton(),
        &AtomicProviderRegistry::singleton(),
        &FunctionMap::instance(),
        &util::logger(),
        &engine::ProtocolIngressRegistry::singleton(),
    };

    // registerWith, never start() (§2.4: connectors arm their timers there).
    market_ = std::make_unique<market::MarketConnector>(std::move(opts.market));
    market_->registerWith(regs);
    plugins_ = std::move(opts.plugins);
    for (auto& p : plugins_) {
      if (!p) throw std::invalid_argument("ReplaySource: a null plugin");
      p->registerWith(regs);
    }
    // As krn_host does (load -> registerWith -> dispatchPendingKeys): config
    // keys parked while `engine` was loaded reach the plugins' namespaces
    // (`market.source.*`, `flow.*`) only now, so replay runs the plugin on
    // the same settings live does. Then warn about what nobody claimed.
    cfg_.dispatchPendingKeys();
    cfg_.reportUnclaimedKeys();

    applier_ = std::make_unique<feed::IngressApplier>(dispatcher_.get(), market_->orderBooks(),
                                                      market_->flowObservers());
    adapter_ = std::make_unique<feed::RecordAdapter>(*applier_, symbols_);
  } catch (...) {
    if (market_) market_->stop();
    for (auto it = plugins_.rbegin(); it != plugins_.rend(); ++it) {
      if (*it) (*it)->stop();
    }
    gEngineClaimed.store(false);
    throw;
  }
}

ReplaySource::~ReplaySource() {
  adapter_.reset();
  applier_.reset();
  for (auto it = plugins_.rbegin(); it != plugins_.rend(); ++it) {
    if (*it) (*it)->stop();
  }
  if (market_) market_->stop();
  gEngineClaimed.store(false);
}

tree::Deps ReplaySource::deps() noexcept {
  tree::Deps d;
  d.store      = store_.get();
  d.dispatcher = dispatcher_.get();
  d.pool       = nullptr;  // the §2.4 replay shape
  return d;
}

arrow::Status ReplaySource::claimKind(RecordKind kind) {
  if (kind != RecordKind::Trade && kind != RecordKind::BookEvent) {
    return arrow::Status::Invalid(
        "ReplaySource: replays `trades` (Trade) or `book_events` (BookEvent) rows only");
  }
  if (haveKind_ && kind_ != kind) {
    return arrow::Status::Invalid(
        "ReplaySource: one engine replays one of `trades` or `book_events`, never both "
        "(chart fill SPEC D-i): the same execution is in both tables");
  }
  haveKind_ = true;
  kind_     = kind;
  return arrow::Status::OK();
}

arrow::Result<ReplayStats> ReplaySource::replay(const IL1Store& l1, const Selection& sel) {
  if (sel.symbols.empty()) {
    return arrow::Status::Invalid("ReplaySource: a selection names at least one symbol");
  }
  if (!sel.columns.empty()) {
    return arrow::Status::Invalid(
        "ReplaySource: the adapter reads whole rows; a projection would drop fields it needs");
  }
  for (std::size_t i = 0; i < sel.symbols.size(); ++i) {
    for (std::size_t j = 0; j < i; ++j) {
      if (sel.symbols[i] == sel.symbols[j]) {
        return arrow::Status::Invalid("ReplaySource: symbol ", sel.symbols[i],
                                      " is selected twice");
      }
    }
  }
  ARROW_RETURN_NOT_OK(claimKind(sel.kind));

  ReplayStats st;
  st.kind = sel.kind;

  // One stream per symbol. Each select applies the completeness read rule
  // (I3) before reading a row, so an incomplete symbol refuses the whole
  // replay before anything reaches the engine.
  auto open = [&](auto& cursors) -> arrow::Status {
    for (const auto& s : sel.symbols) {
      Selection one;
      one.symbols = {s};
      one.range   = sel.range;
      one.kind    = sel.kind;
      ARROW_ASSIGN_OR_RAISE(auto stream, l1.select(one));
      cursors.emplace_back();
      cursors.back().symbol = s;
      cursors.back().stream = std::move(stream);
    }
    return arrow::Status::OK();
  };

  // Returns whether the hook ran. The flush applies only a message the next
  // one would have flushed anyway (RecordAdapter::onMbo), so a set hook
  // changes nothing the engine sees.
  auto before = [this](std::int64_t ts) {
    if (!before_) return false;
    adapter_->flush();
    before_(ts);
    return true;
  };
  arrow::Status merged;
  if (sel.kind == RecordKind::Trade) {
    std::vector<Cursor<TickRecord>> cursors;
    ARROW_RETURN_NOT_OK(open(cursors));
    merged = mergeRows(cursors, sel.kind, symbols_, venues_, st, cancel_, stop_,
                       [&](const TickRecord& r) { adapter_->onTrade(toTradeRecord(r)); },
                       before);
  } else {
    std::vector<Cursor<BookRecord>> cursors;
    ARROW_RETURN_NOT_OK(open(cursors));
    merged = mergeRows(cursors, sel.kind, symbols_, venues_, st, cancel_, stop_,
                       [&](const BookRecord& r) { adapter_->onMbo(toMboRecord(r)); },
                       before);
  }
  // A failed read leaves the engine part-fed; the caller discards it (the
  // evaluator answers the region from a fresh engine), so nothing more is
  // applied.
  ARROW_RETURN_NOT_OK(merged);
  // The last venue message is buffered until the next one starts; it belongs
  // to this window.
  adapter_->flush();
  st.adapter = adapter_->stats();
  return st;
}

ReplaySource::IoWork ReplaySource::pendingIoWork() {
  IoWork w;
  if (io_.stopped()) io_.restart();
  w.handlersRun = io_.poll();
  // poll() stops the context exactly when it runs out of work; an armed timer
  // or a pending operation is outstanding work and leaves it running.
  w.pending = !io_.stopped();
  return w;
}

}  // namespace krn::data
