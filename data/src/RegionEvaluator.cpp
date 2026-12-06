// The region evaluator (ENC-1774; several trees in one replay, ENC-1897).
// Design: krn/data/RegionEvaluator.hpp.
#include "krn/data/RegionEvaluator.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <exception>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "krn/TreeBuilder.hpp"
#include "krn/data/FillProcess.hpp"
#include "krn/data/IngestWindows.hpp"
#include "krn/data/L1Planner.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/data/Verdict.hpp"
#include "krn/engine/Fillability.hpp"
#include "krn/nodes/Responder.hpp"
#include "krn/server/RequestKey.hpp"

namespace krn::data {

namespace {

constexpr std::int64_t kMin = std::numeric_limits<std::int64_t>::min();
constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max();

// Bucket arithmetic on an epoch-aligned grid of width g > 0. Callers keep `t`
// well inside the int64 range (bounded request values or L1 event times).
std::int64_t floorTo(std::int64_t t, std::int64_t g) {
  std::int64_t q = t / g;
  if (t % g != 0 && t < 0) --q;
  return q * g;
}
std::int64_t ceilTo(std::int64_t t, std::int64_t g) {
  const std::int64_t f = floorTo(t, g);
  return f == t ? t : f + g;
}
std::int64_t satSub(std::int64_t a, std::int64_t b) {  // b >= 0
  return a < kMin + b ? kMin : a - b;
}

std::int64_t satAdd(std::int64_t a, std::int64_t b) {  // b >= 0
  return a > kMax - b ? kMax : a + b;
}

std::string describe(const engine::FillRefusal& r) {
  std::string s = r.culprit;
  if (!r.path.empty()) s += " at " + r.path;
  s += ": " + r.reason;
  return s;
}

bool cancelled(const std::atomic<bool>* c) {
  return c != nullptr && c->load(std::memory_order_relaxed);
}

arrow::Status cancelledStatus() {
  return arrow::Status::Cancelled("the evaluation was cancelled (a request joined it)");
}

// One replay engine with one or more trees built on it (§2.4 "How the replay
// is driven"): a fresh ReplaySource and, per tree, a SLOT holding a
// WarmupLedger on Deps::warmup and a Responder whose send callback is the
// capture point (upstream of the lossy outbox, so the capture is lossless).
// The rows replayed, and so the market plugin's state, are shared; each
// tree's nodes, ledger and capture are its own.
class Engine {
public:
  enum class Warmth { Warm, Cold, Unreported };

  // Every failure is a Status, never an exception out of the evaluator: a
  // second live engine in the process (ReplaySource's claim), a throwing
  // plugin factory or registerWith.
  static arrow::Result<std::unique_ptr<Engine>> make(const RegionEvaluatorOptions& opts,
                                                     const std::atomic<bool>* cancel) {
    std::unique_ptr<Engine> e(new Engine(opts));
    try {
      ReplaySource::Options o;
      o.engine = opts.engine;
      o.market = opts.market;
      if (opts.plugins) o.plugins = opts.plugins();
      e->src_ = std::make_unique<ReplaySource>(std::move(o));
    } catch (const std::exception& ex) {
      return arrow::Status::Invalid("could not build a replay engine: ", ex.what(),
                                    " (one evaluation at a time per process, §2.4 item 3)");
    }
    e->src_->setCancel(cancel);
    e->src_->setStop(&e->stop_);
    return e;
  }

  ~Engine() {
    for (auto& s : slots_) stop(*s);
    slots_.clear();
    src_.reset();   // releases the process for the next engine
  }

  Engine(const Engine&)            = delete;
  Engine& operator=(const Engine&) = delete;

  // Builds `tree` as the next slot. A failure leaves the engine unusable: the
  // caller discards it.
  arrow::Status build(const rapidjson::Value& tree) {
    auto s = std::make_unique<Slot>();
    s->ledger = std::make_shared<engine::WarmupLedger>(cfg_);
    tree::Deps deps = src_->deps();
    deps.warmup = s->ledger;
    Slot* raw = s.get();
    s->responder = std::make_shared<nodes::Responder>(
        [raw, this](const server::RequestKey&, const StreamValue& sv) {
          if (!raw->live) return;
          raw->out.push_back(sv);
          if (stopWhen_ && stopWhen_()) stop_.store(true, std::memory_order_relaxed);
        },
        server::RequestKey{std::string("region")});
    slots_.push_back(std::move(s));
    try {
      raw->chain = tree::buildForRequest(tree, deps, raw->responder);
    } catch (const std::exception& e) {
      return asRequestError(arrow::Status::Invalid("the tree does not build: ", e.what()));
    }
    return arrow::Status::OK();
  }

  // Replays [from, to) of `symbol`'s `kind` rows; a no-op when empty.
  // Cancelled passes through untouched, so the caller can tell it apart.
  arrow::Status replay(const IL1Store& l1, const std::string& symbol, RecordKind kind,
                       std::int64_t from, std::int64_t to) {
    if (from >= to) return arrow::Status::OK();
    stop_.store(false, std::memory_order_relaxed);
    Selection sel;
    sel.symbols = {symbol};
    sel.kind    = kind;
    sel.range   = TimeRange{from, to};
    arrow::Result<ReplayStats> r;
    try {
      r = src_->replay(l1, sel);
    } catch (const std::exception& ex) {
      return arrow::Status::Invalid("the replay threw: ", ex.what());
    }
    ARROW_ASSIGN_OR_RAISE(const ReplayStats st, std::move(r));
    rows_ += st.rows;
    // The records of the stream that reached the engine: one frame per
    // trades row, one per MBO venue message (the adapter, ENC-1768).
    frames_ = st.adapter.frames;
    return arrow::Status::OK();
  }

  // Replays [from, to) but ends it, normally, at the first venue message after
  // `done()` turns true on a captured output (ReplaySource::setStop). `done`
  // is asked after each capture, on this thread.
  arrow::Status replayUntil(const IL1Store& l1, const std::string& symbol, RecordKind kind,
                            std::int64_t from, std::int64_t to, std::function<bool()> done) {
    stopWhen_ = std::move(done);
    arrow::Status st = replay(l1, symbol, kind, from, to);
    stopWhen_ = nullptr;
    return st;
  }

  // ENC-1933: `atMessage(ts)` is asked before each venue message of every
  // later replay (ReplaySource::setBeforeMessage: the engine is between
  // values, every earlier message applied); true ends that replay there,
  // normally. nullptr removes it.
  void watchMessages(std::function<bool(std::int64_t)> atMessage) {
    if (!atMessage) {
      src_->setBeforeMessage(nullptr);
      return;
    }
    src_->setBeforeMessage([this, f = std::move(atMessage)](std::int64_t ts) {
      if (f(ts)) stop_.store(true, std::memory_order_relaxed);
    });
  }

  // The ledger alone (the planned count is met once the lower edge was):
  // whether any node says not yet. Between values only.
  bool ledgerPending(std::size_t slot) const {
    return !slots_[slot]->ledger->status().pending.empty();
  }

  // Called between replays, on this thread: between values (Fillability.hpp).
  Warmth warmth(std::size_t slot, std::uint64_t needCount,
                std::vector<std::string>* unreported) const {
    const auto s = slots_[slot]->ledger->status();
    if (!s.unreported.empty()) {
      if (unreported) *unreported = s.unreported;
      return Warmth::Unreported;
    }
    if (frames_ < needCount || !s.pending.empty()) return Warmth::Cold;
    return Warmth::Warm;
  }

  // Takes a tree out of the replay: its nodes are shut down and it captures
  // nothing more. The other trees are untouched.
  void drop(std::size_t slot) { stop(*slots_[slot]); }

  const std::vector<StreamValue>& captured(std::size_t slot) const noexcept {
    return slots_[slot]->out;
  }
  std::uint64_t rows() const noexcept { return rows_; }

private:
  struct Slot {
    std::shared_ptr<engine::WarmupLedger> ledger;
    std::shared_ptr<nodes::Responder>     responder;
    tree::BuiltChain                      chain;
    std::vector<StreamValue>              out;
    bool                                  live = true;
  };

  static void stop(Slot& s) {
    if (!s.live) return;
    s.live = false;
    for (auto& n : s.chain.keepAlive) {
      if (n) n->shutdown();
    }
    if (s.chain.head) s.chain.head->shutdown();
    if (s.responder) s.responder->shutdown();
  }

  explicit Engine(const RegionEvaluatorOptions& opts) : cfg_(opts.engine) {}

  util::Config                       cfg_;
  std::unique_ptr<ReplaySource>      src_;
  std::vector<std::unique_ptr<Slot>> slots_;
  std::uint64_t                      rows_   = 0;
  std::uint64_t                      frames_ = 0;
  std::atomic<bool>                  stop_{false};
  std::function<bool()>              stopWhen_;
};

// The start of the whole ingested window before `start`, inside `run`: the
// earliest surviving recorded window that holds the instant just before
// `start`. `start` itself when there is none (the run's start is reached).
std::int64_t widenOneWindow(std::int64_t start, const Interval& run,
                            const std::vector<Interval>& windows) {
  if (start <= run.fromNs) return start;
  std::int64_t best = start;
  for (const Interval& w : windows) {
    if (w.fromNs < start && w.toNs >= start && w.fromNs >= run.fromNs) {
      best = std::min(best, w.fromNs);
    }
  }
  return best;
}

// The other keys' ranges, applied to the outputs at the end (D-l: only the
// event-time key reaches L1). Indexed into RegionResult::keys.
struct KeyFilter {
  std::size_t     idx;
  OutputKeyScalar lo, hi;
};

// One request's evaluation: steps 1-3 fill it in (`prepare`), the shared
// replays add to `res.records` and `computed`, and step 7 ends it.
struct Tree {
  const rapidjson::Value* tree = nullptr;
  bool                    done = false;   // `res` or `error` is the answer
  arrow::Status           error;          // the answer when not OK
  RegionResult            res;

  std::string            symbol;
  RecordKind             kind = RecordKind::Trade;
  std::uint64_t          needCount = 0;   // the walk's warmup.count
  std::int64_t           span = 0;        // the walk's summed warmup.spanNs
  std::int64_t           g = 0;           // the event-time grid
  int                    etIdx = -1;
  std::int64_t           lo = kMin, hi = kMax;
  std::vector<KeyFilter> keyFilters;

  bool                       planned = false;   // evLo <= evHi: there is a plan
  std::int64_t               dataFrom = 0, dataTo = 0;
  std::vector<ReplaySegment> segments;
  std::vector<Interval>      runs;        // merged coverage
  std::vector<Interval>      surviving;   // the recorded windows (whole-window widening)
  std::vector<Interval>      computed;    // bucket spans computed warm, half-open

  void fail(arrow::Status st) {
    done  = true;
    error = std::move(st);
  }
  void unfillable(const std::vector<std::string>& unreported) {
    done = true;
    res  = RegionResult{};
    res.unfillable = true;
    for (const auto& n : unreported) {
      res.refusals.push_back("node " + n +
                             ": it declares reportsWarmup but does not report "
                             "(INode::warmupSatisfied), so its warm-up cannot be judged");
    }
  }
};

// Steps 1-3 for one request: the walk, the keys, the ranges, the plan.
// Returns non-OK only for Cancelled; every other outcome is on `t`.
arrow::Status prepare(const IL1Store& l1, const RegionRequest& req,
                      const RegionEvaluatorOptions& opts, const std::atomic<bool>* cancel,
                      Tree& t) {
  t.tree = req.tree;
  if (!inFillProcess()) {
    t.fail(arrow::Status::Invalid(
        "the region evaluator runs only in the krn_fill process: call enterFillProcess() "
        "first (chart fill SPEC D-e, §2.4 item 3)"));
    return arrow::Status::OK();
  }
  if (req.tree == nullptr || !req.tree->IsObject()) {
    t.fail(asRequestError(arrow::Status::Invalid("a region request carries no tree object")));
    return arrow::Status::OK();
  }
  const rapidjson::Value& tree = *req.tree;
  const auto sk = tree.FindMember("streamKey");
  if (sk == tree.MemberEnd() || !sk->value.IsString() || sk->value.GetStringLength() == 0) {
    t.fail(asRequestError(arrow::Status::Invalid("the tree names no streamKey")));
    return arrow::Status::OK();
  }
  t.symbol = sk->value.GetString();
  RegionResult& res = t.res;

  // ---- 2. fillability: the walk, against a registered engine --------------
  engine::FillAnalysis fa;
  {
    // The plugins' computers and providers are what the walk judges, so they
    // must be registered first: a ReplaySource does exactly that.
    auto probe = Engine::make(opts, cancel);
    if (!probe.ok()) {
      t.fail(probe.status());
      return arrow::Status::OK();
    }
    fa = engine::analyzeFill(tree, opts.engine);
    try {
      res.keys = tree::resolveOutputKeys(tree);
    } catch (const std::exception& e) {
      if (fa.fillable()) {
        t.fail(asRequestError(arrow::Status::Invalid("the tree does not build: ", e.what())));
        return arrow::Status::OK();
      }
    }
  }
  if (cancelled(cancel)) return cancelledStatus();
  for (const auto& r : fa.refusals) res.refusals.push_back(describe(r));

  for (std::size_t i = 0; i < res.keys.size(); ++i) {
    if (res.keys[i].eventTime) t.etIdx = static_cast<int>(i);
  }
  if (fa.fillable() && t.etIdx < 0) {
    res.refusals.push_back(
        "output: it declares no event-time key, so it cannot be selected from L1 (chart fill "
        "SPEC D-l)");
  }
  L1Sources sources;
  if (fa.fillable()) {
    for (const auto& s : fa.l1Sources) {
      if (s == "trades") {
        sources.trades = true;
      } else if (s == "mbo") {
        sources.mbo = true;
      } else {
        res.refusals.push_back("L1 source '" + s +
                               "': declared by a component, but krn-data's planner knows only "
                               "'trades' and 'mbo'");
      }
    }
    if (fa.l1Sources.empty()) {
      res.refusals.push_back(
          "L1 sources: no component of the tree declares one, so nothing can be selected for "
          "it (chart fill SPEC D-l, D-i)");
    }
  }
  if (!res.refusals.empty()) {
    res.unfillable = true;
    res.keys.clear();
    t.done = true;
    return arrow::Status::OK();
  }

  const OutputKey& et = res.keys[static_cast<std::size_t>(t.etIdx)];
  if (!et.grid || et.grid->arm != OutputKeyScalar::Arm::Int64 || et.grid->i64 <= 0) {
    t.fail(asRequestError(arrow::Status::Invalid("the event-time key '", et.name,
                                                 "' declares no positive int64 grid")));
    return arrow::Status::OK();
  }
  t.g = et.grid->i64;
  t.needCount = fa.warmup.count;

  // ---- the requested ranges (treaty KeyRange) ------------------------------
  auto reject = [&t](arrow::Status st) {
    t.fail(asRequestError(std::move(st)));
    return arrow::Status::OK();
  };
  {
    std::set<std::string> named;
    for (const auto& r : req.ranges) {
      const auto it = std::find_if(res.keys.begin(), res.keys.end(),
                                   [&](const OutputKey& k) { return k.name == r.key; });
      if (it == res.keys.end()) {
        return reject(arrow::Status::Invalid("a range names the key '", r.key,
                                             "', which the stream does not declare"));
      }
      if (!named.insert(r.key).second) {
        return reject(arrow::Status::Invalid("a range names the key '", r.key, "' twice"));
      }
      if (it->kind != OutputKey::Kind::Ordered) {
        return reject(
            arrow::Status::Invalid("the key '", r.key, "' is categorical, not rangeable"));
      }
      const auto want = it->dtype == OutputKey::Dtype::Int64 ? OutputKeyScalar::Arm::Int64
                                                             : OutputKeyScalar::Arm::Float64;
      if (r.lo.arm != want || r.hi.arm != want) {
        return reject(
            arrow::Status::Invalid("a bound of the key '", r.key, "' does not match its dtype"));
      }
      if (want == OutputKeyScalar::Arm::Float64 &&
          (!std::isfinite(r.lo.f64) || !std::isfinite(r.hi.f64))) {
        return reject(arrow::Status::Invalid("a bound of the key '", r.key, "' is not finite"));
      }
      const bool inverted = want == OutputKeyScalar::Arm::Int64 ? r.lo.i64 > r.hi.i64
                                                                : r.lo.f64 > r.hi.f64;
      if (inverted) {
        return reject(arrow::Status::Invalid("the range of the key '", r.key, "' has lo > hi"));
      }
      if (it->eventTime) {
        t.lo = r.lo.i64;
        t.hi = r.hi.i64;
        continue;
      }
      if (it->grid) {
        const OutputKeyScalar& gr = *it->grid;
        const bool ok = gr.arm == want && (want == OutputKeyScalar::Arm::Int64
                                               ? gr.i64 > 0
                                               : std::isfinite(gr.f64) && gr.f64 > 0.0);
        if (!ok) {
          return reject(arrow::Status::Invalid(
              "the key '", r.key,
              "' declares a grid that is not a positive finite value of its dtype"));
        }
      }
      t.keyFilters.push_back(
          KeyFilter{static_cast<std::size_t>(it - res.keys.begin()), r.lo, r.hi});
    }
  }

  // ---- 3. the event-time range and the plan --------------------------------
  auto kind = chooseL1Kind(sources);
  if (!kind.ok()) {
    t.fail(kind.status());
    return arrow::Status::OK();
  }
  t.kind = *kind;
  t.span = std::max<std::int64_t>(0, fa.warmup.spanNs);

  // Where the request left an end unbounded, the data bounds it: what L1 holds.
  std::int64_t evLo = t.lo;
  std::int64_t evHi = t.hi;
  if (t.lo == kMin || t.hi == kMax) {
    auto all = l1.isComplete(t.symbol, t.kind, TimeRange{kMin, kMax});
    if (!all.ok()) {
      t.fail(all.status());
      return arrow::Status::OK();
    }
    const auto runs = mergeIntervals(all->covered);
    if (runs.empty()) {
      res.notIngested.push_back(EventTimeRange{t.lo, t.hi});
      t.done = true;
      return arrow::Status::OK();
    }
    if (t.lo == kMin) evLo = std::max(evLo, runs.front().fromNs);
    if (t.hi == kMax) evHi = std::min(evHi, runs.back().toNs - 1);
  }
  // Keep the bucket arithmetic away from the int64 ends.
  constexpr std::int64_t kEdge = std::int64_t{1} << 62;
  constexpr std::int64_t kMaxGrid = std::int64_t{1} << 60;
  if (evLo <= evHi && (evLo < -kEdge || evHi > kEdge || t.g > kMaxGrid)) {
    return reject(arrow::Status::Invalid("the event-time range [", evLo, ", ", evHi,
                                         "] is too close to the int64 bounds to bucket"));
  }
  if (evLo > evHi) return arrow::Status::OK();   // nothing to replay: step 7 alone

  t.planned  = true;
  t.dataFrom = floorTo(evLo, t.g);
  t.dataTo   = floorTo(evHi, t.g) + t.g;
  auto c = l1.isComplete(t.symbol, t.kind, TimeRange{satSub(t.dataFrom, t.span), t.dataTo});
  if (!c.ok()) {
    t.fail(c.status());
    return arrow::Status::OK();
  }
  PlanRequest pr;
  pr.symbol       = t.symbol;
  pr.region       = TimeRange{t.dataFrom, t.dataTo};
  pr.warmupSpanNs = t.span;
  pr.sources      = sources;
  auto plan = planFromCoverage(pr, c->covered);
  if (!plan.ok()) {
    t.fail(plan.status());
    return arrow::Status::OK();
  }
  t.segments  = std::move(plan->segments);
  t.runs      = mergeIntervals(c->covered);
  t.surviving = c->survivingWindows;
  return arrow::Status::OK();
}

// Whether two prepared requests replay the very same rows in the very same
// calls until their warm-up says otherwise: the same symbol, table, grid,
// warm-up span, region and coverage give the same plan, segment for segment.
bool sameReplay(const Tree& a, const Tree& b) {
  auto sameSegs = [](const std::vector<ReplaySegment>& x, const std::vector<ReplaySegment>& y) {
    if (x.size() != y.size()) return false;
    for (std::size_t i = 0; i < x.size(); ++i) {
      const auto& p = x[i];
      const auto& q = y[i];
      if (p.selection.range.fromNs != q.selection.range.fromNs ||
          p.selection.range.toNs != q.selection.range.toNs || !(p.answers == q.answers)) {
        return false;
      }
    }
    return true;
  };
  return a.symbol == b.symbol && a.kind == b.kind && a.g == b.g && a.span == b.span &&
         a.dataFrom == b.dataFrom && a.dataTo == b.dataTo && a.runs == b.runs &&
         a.surviving == b.surviving && sameSegs(a.segments, b.segments);
}

// What `collect` did with a tree's capture.
enum class Collected { Done, Widen };

// The filter (step 6) and the settled span (step 7's input) for one tree,
// from its capture, after the replay of a segment.
//
// WARM/COLD (ENC-1901, krn ENC-1839, M4): a region bucket holding ANY cold
// output is cold, whatever the output's other keys (a cold value's other keys
// may differ from live's as well). When one is and `canWiden`, nothing is
// collected and the answer is Widen: the tree starts again one whole ingested
// window earlier, as the ledger's widening does. Otherwise only warm outputs
// are records, a cold bucket returns none of its outputs, and it is left out
// of the computed span, so it is answered as no data (D-p, Nick 18:59Z).
Collected collect(Tree& t, const std::vector<StreamValue>& captured, std::int64_t warmFrom,
                  std::int64_t bEnd, bool handedOn, bool canWiden) {
  RegionResult& res = t.res;
  const std::int64_t g = t.g;
  std::optional<std::int64_t> maxKey;
  std::set<std::int64_t> cold;
  std::vector<std::pair<std::vector<OutputKeyScalar>, const StreamValue*>> inRegion;
  for (const StreamValue& sv : captured) {
    auto key = readOutputKey(res.keys, sv);
    if (!key.ok()) {
      t.fail(key.status());
      return Collected::Done;
    }
    const std::int64_t v = (*key)[static_cast<std::size_t>(t.etIdx)].i64;
    maxKey = maxKey ? std::max(*maxKey, v) : v;
    if (v < warmFrom || v >= bEnd) continue;   // not computed warm here
    if (!regionKeepsBucket(v, g, t.lo, t.hi)) continue;   // outside the region
    if (!sv.warm) cold.insert(floorTo(v, g));
    inRegion.emplace_back(std::move(*key), &sv);
  }
  if (!cold.empty() && canWiden) return Collected::Widen;
  std::vector<RegionRecord> kept;
  for (auto& [key, sv] : inRegion) {
    if (cold.count(floorTo(key[static_cast<std::size_t>(t.etIdx)].i64, g)) != 0) continue;
    const bool inOthers =
        std::all_of(t.keyFilters.begin(), t.keyFilters.end(), [&](const KeyFilter& f) {
          return regionKeepsKey(res.keys[f.idx], key[f.idx], f.lo, f.hi);
        });
    if (!inOthers) continue;   // outside another key's range
    kept.push_back(RegionRecord{std::move(key), *sv});
  }
  for (auto& r : kept) res.records.push_back(std::move(r));
  // SETTLED: a bucket is computed when every input it depends on was
  // ingested (treaty RegionEnd.not_ingested), and the value that hands
  // it on is one of them. A bucket [b, b + g) is settled when the
  // stream has emitted at or after it (its key, or a later one): live's
  // own hand-on, observed. `handedOn` says the stream emitted at or after
  // bEnd, so every region bucket is settled. A row's time is not evidence
  // (ENC-1906): a window stamps a closed bucket with its own last value's
  // time, so through a chain of windows one later row hands nothing on.
  // At the end of the data in a run, a bucket after the last emission may
  // only not have been handed on: no data, not empty.
  std::int64_t settledEnd = warmFrom;
  if (handedOn) settledEnd = bEnd;
  if (maxKey) settledEnd = std::max(settledEnd, *maxKey + g);
  settledEnd = std::min(settledEnd, bEnd);
  // Computed: [warmFrom, settledEnd) minus the cold buckets.
  std::int64_t from = warmFrom;
  for (const std::int64_t b : cold) {
    if (b >= settledEnd) break;
    if (b > from) t.computed.push_back(Interval{from, b});
    from = std::max(from, b + g);
  }
  if (settledEnd > from) t.computed.push_back(Interval{from, settledEnd});
  return Collected::Done;
}

// Trees that replay one segment together from one start. `regionFrom` moves
// the segment's first region bucket later: the REST of a segment after a
// failed ledger check, evaluated as a region of its own (ENC-1933).
struct Group {
  std::vector<Tree*> members;
  std::int64_t       start = 0;
  std::int64_t       regionFrom = kMin;
};

// One tree's ledger checks over the final stretch (ENC-1933).
struct Watch {
  bool          seen   = false;   // a venue message of the stretch reached it
  std::int64_t  lastTs = 0;       // the last such message applied before a failure
  bool          failed = false;   // a boundary check read `pending`
  std::size_t   capAtPass = 0;    // its capture's size at the last check that passed
};

// PINNING A PENDING LEDGER TO ITS BUCKET (ENC-1933; RegionEvaluator.hpp 5c),
// when the run's start is reached and a ledger check after the lower edge
// failed (a boundary check, or the end read). Every check before it passed,
// so the messages that raised it are those since the last one that passed:
// ONE venue message (checks run before every message), in bucket F.
//
//   * A value dropped there may belong to an earlier bucket: a window hands a
//     bucket on with a later value. The lowest bucket it can concern is L, the
//     least of: F less the tree's summed warm-up span (D-p's own depth); the
//     bucket of the last key emitted before that message (an output's keys
//     rise in replay order, so this bound also holds across a data gap, where
//     F - span would not; checking before EVERY message, not only at bucket
//     boundaries, keeps it from falling back to a key before the gap: review
//     of ENC-1933); and the bucket of every key that message emitted (each
//     may sit beside the silence). With no key emitted before, L is the
//     region's first warm bucket.
//   * [warmFrom, L) is collected as an unaffected run would be (no widening
//     is left), computed warm before any failed check.
//   * [L, F + g) is no data.
//   * [F + g, bEnd) is the REST: evaluated again as a region of its own (a
//     fresh engine from its own planned start, widening by whole ingested
//     windows, its own lower-edge read and checks), exactly as a request
//     starting there would be. A bucket's answer then does not depend on
//     whether the request reached below it (the lower-edge case) or past it
//     (the upper-edge case). Each rest starts at least one bucket later, so
//     this ends; the cost is one more replay per failure.
//
// With no message in the stretch, the ledger changed with no value: nothing
// pins it, and the whole segment is no data (ENC-1914's answer).
void pin(Tree& t, const std::vector<StreamValue>& captured, const Watch& w,
         std::int64_t warmFrom, std::int64_t bEnd, const Interval& run,
         std::deque<Group>& work) {
  if (!w.seen) return;
  const std::int64_t g = t.g;
  const std::int64_t f = floorTo(w.lastTs, g);
  std::int64_t lowest = std::min(bEnd, floorTo(satSub(f, t.span), g));
  std::optional<std::int64_t> lastBefore;
  for (std::size_t i = 0; i < captured.size(); ++i) {
    auto key = readOutputKey(t.res.keys, captured[i]);
    if (!key.ok()) {
      t.fail(key.status());
      return;
    }
    const std::int64_t v = (*key)[static_cast<std::size_t>(t.etIdx)].i64;
    if (i < w.capAtPass) {
      lastBefore = lastBefore ? std::max(*lastBefore, v) : v;
    } else {
      lowest = std::min(lowest, floorTo(v, g));
    }
  }
  lowest = std::min(lowest, lastBefore ? floorTo(*lastBefore, g) : warmFrom);
  if (lowest > warmFrom) {
    collect(t, captured, warmFrom, lowest, /*handedOn=*/false, /*canWiden=*/false);
    if (t.done) return;
  }
  const std::int64_t rest = f + g;
  if (rest < bEnd) {
    work.push_back(Group{{&t}, std::max(run.fromNs, satSub(rest, t.span)), rest});
  }
}

// Steps 4-6 for one segment of a group, in ONE engine. Each tree makes
// exactly the replay calls it would make alone (the header's SHARED REPLAY):
// when their warm-up verdicts differ, the trees that would go on with this
// engine do, and the rest are queued on `work` to start again in a fresh
// engine, as each would alone. Returns non-OK only for Cancelled.
arrow::Status runGroup(const IL1Store& l1, const RegionEvaluatorOptions& opts,
                       const std::atomic<bool>* cancel, std::size_t segIdx, Group grp,
                       std::deque<Group>& work) {
  if (cancelled(cancel)) return cancelledStatus();
  Tree& t0 = *grp.members.front();
  const ReplaySegment& seg = t0.segments[segIdx];
  const std::int64_t g    = t0.g;
  const std::int64_t span = t0.span;
  const std::int64_t b0   = std::max(ceilTo(seg.answers.fromNs, g), grp.regionFrom);
  const std::int64_t bEnd = floorTo(seg.answers.toNs, g);
  const std::int64_t start = grp.start;
  auto failAll = [&](const std::vector<Tree*>& ts, const arrow::Status& st) {
    for (Tree* t : ts) t->fail(st);
    return arrow::Status::OK();
  };
  const auto runIt = std::find_if(t0.runs.begin(), t0.runs.end(), [&](const Interval& r) {
    return r.fromNs <= seg.selection.range.fromNs && seg.selection.range.toNs <= r.toNs;
  });
  if (runIt == t0.runs.end()) {
    return failAll(grp.members,
                   arrow::Status::Invalid("a planned segment lies in no run of coverage"));
  }
  const Interval run = *runIt;

  auto made = Engine::make(opts, cancel);
  if (!made.ok()) return failAll(grp.members, made.status());
  std::unique_ptr<Engine> eng = std::move(*made);
  for (std::size_t i = 0; i < grp.members.size(); ++i) {
    const arrow::Status st = eng->build(*grp.members[i]->tree);
    if (!st.ok()) {
      // That tree alone fails; the rest start again without it.
      grp.members[i]->fail(st);
      eng.reset();
      Group rest{{}, start, grp.regionFrom};
      for (std::size_t j = 0; j < grp.members.size(); ++j) {
        if (j != i) rest.members.push_back(grp.members[j]);
      }
      if (!rest.members.empty()) work.push_front(std::move(rest));
      return arrow::Status::OK();
    }
  }
  for (Tree* t : grp.members) ++t->res.stats.engines;

  // `slot` indexes grp.members and the engine's slots alike.
  std::vector<std::size_t> live(grp.members.size());
  for (std::size_t i = 0; i < live.size(); ++i) live[i] = i;
  auto members = [&](const std::vector<std::size_t>& slots) {
    std::vector<Tree*> out;
    for (std::size_t s : slots) out.push_back(grp.members[s]);
    return out;
  };
  // Sorts `slots` by warmth; drops (and answers) the unreported.
  auto judge = [&](const std::vector<std::size_t>& slots, std::vector<std::size_t>& warm,
                   std::vector<std::size_t>& cold) {
    for (std::size_t s : slots) {
      std::vector<std::string> unreported;
      const auto w = eng->warmth(s, grp.members[s]->needCount, &unreported);
      if (w == Engine::Warmth::Unreported) {
        grp.members[s]->unfillable(unreported);
        eng->drop(s);
      } else if (w == Engine::Warmth::Warm) {
        warm.push_back(s);
      } else {
        cold.push_back(s);
      }
    }
  };
  auto again = [&](const std::vector<std::size_t>& slots, std::int64_t from) {
    for (std::size_t s : slots) {
      eng->drop(s);
      // From the same start, alone it would have stayed in its own engine:
      // this one is not its attempt (stats only, never on the wire).
      if (from == start) --grp.members[s]->res.stats.engines;
    }
    work.push_back(Group{members(slots), from, grp.regionFrom});
  };

  arrow::Status st = eng->replay(l1, t0.symbol, t0.kind, start, b0);
  if (st.IsCancelled() && cancelled(cancel)) return st;
  if (!st.ok()) return failAll(members(live), st);
  std::int64_t at = std::max(start, b0);
  std::vector<std::size_t> warm, cold;
  judge(live, warm, cold);
  std::int64_t warmFrom = b0;

  if (!cold.empty()) {
    const std::int64_t wider = widenOneWindow(start, run, t0.surviving);
    if (wider < start) {
      // Each cold tree would widen alone: a fresh engine from `wider`.
      for (std::size_t s : cold) {
        ++grp.members[s]->res.stats.widenings;
        grp.members[s]->res.stats.rows += eng->rows();
      }
      again(cold, wider);
    } else if (!warm.empty()) {
      // The data ran out for the cold ones, but this engine goes on with
      // the warm ones' tail. The cold ones start again from the same start
      // in their own engine and take the bucket-at-a-time path there.
      again(cold, start);
    } else {
      // The data ran out before any tree warmed: a bucket at a time, and
      // every bucket before a tree's first warm boundary is no data (D-p).
      std::vector<std::size_t> pending = cold;
      for (std::int64_t b = b0; b < bEnd && !pending.empty(); b += g) {
        st = eng->replay(l1, t0.symbol, t0.kind, b, b + g);
        if (st.IsCancelled() && cancelled(cancel)) return st;
        if (!st.ok()) return failAll(members(pending), st);
        at = b + g;
        std::vector<std::size_t> nowWarm, still;
        judge(pending, nowWarm, still);
        if (!nowWarm.empty()) {
          // These go on with this engine from b + g; any still cold would
          // read the next bucket on its own, so it starts again alone.
          if (!still.empty()) again(still, start);
          warm     = std::move(nowWarm);
          warmFrom = b + g;
          pending.clear();
          break;
        }
        pending = std::move(still);
      }
      for (std::size_t s : pending) grp.members[s]->res.stats.rows += eng->rows();
    }
  }
  if (warm.empty()) return arrow::Status::OK();

  if (warmFrom < bEnd) {
    // A window hands a bucket on when a later value arrives, and a
    // bucket's value can travel through every window of the tree before
    // it reaches the output. So the replay goes on past the last bucket
    // by the tree's summed window span (D-p's own depth) and one bucket
    // more, inside the run, in one read.
    const std::int64_t tailEnd = std::min(run.toNs, satAdd(satAdd(bEnd, span), g));
    std::int64_t readTo = std::max(bEnd, tailEnd);
    // THE LEDGER BEFORE EVERY MESSAGE (ENC-1933): from here to the replay's
    // last record, each warm tree's ledger is read before every venue
    // message (every earlier message applied: ReplaySource::setBeforeMessage),
    // so a `pending` that the end read alone would see for the whole segment
    // is pinned to the message, and so the bucket, that raised it. No extra
    // L1 read. A read can only
    // make the nodes that carry a silence stricter (they hold `pending` once
    // a satisfied read is followed by a silence), and the lower-edge read
    // has already been made, so the end read's verdict is unchanged by it.
    // When every watched tree has failed a check, the replay ends there.
    std::vector<Watch> watch(grp.members.size());
    for (std::size_t s : warm) watch[s].capAtPass = eng->captured(s).size();
    eng->watchMessages([&](std::int64_t ts) {
      bool allFailed = true;
      for (std::size_t s : warm) {
        Watch& w = watch[s];
        if (w.failed) continue;
        if (w.seen) {
          if (eng->ledgerPending(s)) {
            w.failed = true;
            continue;
          }
          w.capAtPass = eng->captured(s).size();
        }
        w.seen   = true;
        w.lastTs = ts;
        allFailed = false;
      }
      return allFailed;
    });
    struct Unwatch {
      Engine* e;
      ~Unwatch() { e->watchMessages(nullptr); }
    } unwatch{eng.get()};
    auto everyWatchFailed = [&]() {
      return std::all_of(warm.begin(), warm.end(), [&](std::size_t s) { return watch[s].failed; });
    };
    st = eng->replay(l1, t0.symbol, t0.kind, at, readTo);
    if (st.IsCancelled() && cancelled(cancel)) return st;
    if (!st.ok()) return failAll(members(warm), st);
    // HISTORY = LIVE ACROSS A DATA GAP (ENC-1906). Live hands a bucket on at
    // the NEXT EVENT after it, however far away: Friday's last bar closes on
    // Monday's first trade. So the replay reads on until EVERY tree's output
    // has emitted a key at or after bEnd (in event-time order, every region
    // bucket before it has then been handed on, through every window of the
    // tree), or the run's ingested data ends. The output, not a row's time,
    // is the evidence: a window stamps a closed bucket with its own last
    // value's time, so after a gap one row does not carry a hand-on through
    // a chain of windows. It is one read to the run's end that STOPS at the
    // first venue message after that output (ReplaySource::setStop), so it
    // costs the gap's empty range plus a few messages, never the next
    // session. A bucket's answer then does not depend on how far past it the
    // request reaches (a pending ledger is pinned to its bucket: `pin`,
    // RegionEvaluator.hpp 5c), and the quiet buckets after it are settled (empty),
    // not no data. Event time only, from L1's own rows and coverage and the
    // tree's own outputs: no wall clock.
    std::vector<std::size_t> seen(grp.members.size(), 0);
    auto handedOn = [&](std::size_t s) {
      const Tree& t = *grp.members[s];
      const auto& cap = eng->captured(s);
      for (; seen[s] < cap.size(); ++seen[s]) {
        auto key = readOutputKey(t.res.keys, cap[seen[s]]);
        if (!key.ok()) return true;   // a finding: `collect` answers it
        if ((*key)[static_cast<std::size_t>(t.etIdx)].i64 >= bEnd) return true;
      }
      return false;
    };
    // A tree whose ledger check failed is answered without its hand-on.
    auto allHandedOn = [&]() {
      return std::all_of(warm.begin(), warm.end(),
                         [&](std::size_t s) { return watch[s].failed || handedOn(s); });
    };
    if (readTo < run.toNs && !everyWatchFailed() && !allHandedOn()) {
      st = eng->replayUntil(l1, t0.symbol, t0.kind, readTo, run.toNs, allHandedOn);
      if (st.IsCancelled() && cancelled(cancel)) return st;
      if (!st.ok()) return failAll(members(warm), st);
    }
    // A tree with a cold region bucket widens alone, from one whole ingested
    // window earlier, as it would evaluated on its own; when the run's start
    // is reached its cold buckets are no data.
    const std::int64_t wider = widenOneWindow(start, run, t0.surviving);
    std::vector<std::size_t> widen, alone;
    for (std::size_t s : warm) {
      Tree& t = *grp.members[s];
      // THE SECOND LEDGER READ (ENC-1914, krn ENC-1902 option A): after the
      // replay's last record, the same slot's ledger is asked again. A cold
      // value a Filter or Switch dropped with nothing passed after it, a
      // GroupSplit child built after the lower edge, or an Aggregate whose
      // barrier phase is unproven has no later output to carry its cold bit;
      // only the ledger shows it. `pending` is a cold region, as a cold
      // bucket is: widen by one whole ingested window and replay again (both
      // reads are made again there). When the run's start is reached, this
      // segment's region buckets are no data (D-p, D-s (ii)), never data: the
      // ledger names no bucket, so none of them is shown to be live's.
      // `unreported` stays unfillable.
      //
      // SHARED REPLAY: the read-on above stops when EVERY tree has handed on,
      // so a tree here may have read past where it stops alone, and the end
      // read sees those records too (a silence there is sticky once the
      // lower edge read satisfied). So a pending end read in a group of more
      // than one is not its own verdict: the tree starts again alone, from
      // this start, as it would have been evaluated (the answer and the
      // stats are its own). A satisfied read here is taken as its own: the
      // nodes that carry a silence (krn ENC-1902: Filter, Switch, GroupSplit,
      // Aggregate) stay pending for the rest of the replay once a satisfied
      // read is followed by a silence, so extra records cannot turn their
      // pending back to satisfied. A node type that could would need this
      // retry for every verdict.
      //
      // ENC-1933: the same holds for a failed boundary check, and when the
      // run's start is reached the failure is pinned to its bucket (`pin`).
      std::vector<std::string> unreported;
      const auto endRead = eng->warmth(s, t.needCount, &unreported);
      if (endRead == Engine::Warmth::Unreported) {
        t.unfillable(unreported);
        eng->drop(s);
        continue;
      }
      const bool failed = watch[s].failed || endRead == Engine::Warmth::Cold;
      if (failed && warm.size() > 1) {
        alone.push_back(s);
        continue;
      }
      t.res.stats.rows += eng->rows();
      if (failed) {
        if (wider < start) {
          ++t.res.stats.widenings;
          widen.push_back(s);
        } else {
          pin(t, eng->captured(s), watch[s], warmFrom, bEnd, run, work);
        }
        continue;
      }
      if (collect(t, eng->captured(s), warmFrom, bEnd, handedOn(s), wider < start) ==
          Collected::Widen) {
        ++t.res.stats.widenings;
        widen.push_back(s);
      }
    }
    if (!widen.empty()) again(widen, wider);
    // Each in a group of its own: alone, a tree is never in a group again.
    for (std::size_t s : alone) again({s}, start);
    return arrow::Status::OK();
  }
  for (std::size_t s : warm) grp.members[s]->res.stats.rows += eng->rows();
  return arrow::Status::OK();
}

// Step 7: [lo, hi] minus the computed bucket spans.
void finish(Tree& t) {
  RegionResult& res = t.res;
  auto& computed = t.computed;
  std::sort(computed.begin(), computed.end(),
            [](const Interval& a, const Interval& b) { return a.fromNs < b.fromNs; });
  std::int64_t cursor = t.lo;
  bool done = false;
  for (const Interval& s : computed) {
    if (s.fromNs > cursor) {
      const std::int64_t end = std::min(t.hi, s.fromNs - 1);
      if (cursor <= end) res.notIngested.push_back(EventTimeRange{cursor, end});
    }
    if (s.toNs > t.hi) { done = true; break; }   // s.toNs - 1 >= hi: the rest is computed
    cursor = std::max(cursor, s.toNs);
  }
  if (!done && cursor <= t.hi) res.notIngested.push_back(EventTimeRange{cursor, t.hi});
}

}  // namespace

bool regionKeepsBucket(std::int64_t v, std::int64_t grid, std::int64_t lo, std::int64_t hi) {
  if (v > hi) return false;
  // v + grid > lo, without overflow: when lo - grid would underflow, every v
  // (>= INT64_MIN > lo - grid) satisfies it.
  return lo < kMin + grid || v > lo - grid;
}

bool regionKeepsKey(const OutputKey& key, const OutputKeyScalar& v, const OutputKeyScalar& lo,
                    const OutputKeyScalar& hi) {
  if (key.dtype == OutputKey::Dtype::Int64) {
    if (key.grid) return regionKeepsBucket(v.i64, key.grid->i64, lo.i64, hi.i64);
    return lo.i64 <= v.i64 && v.i64 <= hi.i64;
  }
  if (v.f64 > hi.f64) return false;
  // v >= lo first: when the grid is below the float spacing at v, v + grid
  // rounds back to v and a bucket starting at lo would be dropped.
  if (key.grid) return v.f64 >= lo.f64 || v.f64 + key.grid->f64 > lo.f64;
  return lo.f64 <= v.f64;
}

arrow::Result<std::vector<OutputKeyScalar>> readOutputKey(const std::vector<OutputKey>& keys,
                                                          const StreamValue& sv) {
  std::vector<OutputKeyScalar> out;
  out.reserve(keys.size());
  for (const OutputKey& k : keys) {
    const auto it = std::find_if(sv.keys.begin(), sv.keys.end(),
                                 [&](const KeyValue& kv) { return kv.name == k.name; });
    if (it == sv.keys.end()) {
      return asFinding(arrow::Status::Invalid(
          "an output of a keyed stream carries no value for its declared key '", k.name,
          "' (event time ", sv.eventTimeNs, ", ", sv.keys.size(),
          " key values on it; krn's Responder sends none when any declared key is missing)"));
    }
    const auto want = k.dtype == OutputKey::Dtype::Int64 ? OutputKeyScalar::Arm::Int64
                                                         : OutputKeyScalar::Arm::Float64;
    if (it->value.arm != want) {
      return asFinding(arrow::Status::Invalid("the value of the key '", k.name,
                                              "' on an output does not match its declared dtype"));
    }
    if (want == OutputKeyScalar::Arm::Float64 && !std::isfinite(it->value.f64)) {
      return asFinding(arrow::Status::Invalid("the value of the key '", k.name,
                                              "' on an output is not finite"));
    }
    out.push_back(it->value);
  }
  return out;
}

arrow::Result<std::vector<arrow::Result<RegionResult>>> evaluateRegions(
    const IL1Store& l1, const std::vector<RegionRequest>& reqs,
    const RegionEvaluatorOptions& opts, const std::atomic<bool>* cancel) {
  std::vector<Tree> trees(reqs.size());
  for (std::size_t i = 0; i < reqs.size(); ++i) {
    // A throw is that request's failure alone, as it was when each request
    // was evaluated on its own.
    arrow::Status st;
    try {
      st = prepare(l1, reqs[i], opts, cancel, trees[i]);
    } catch (const std::exception& e) {
      trees[i].fail(arrow::Status::UnknownError("the evaluator threw: ", e.what()));
    } catch (...) {
      trees[i].fail(arrow::Status::UnknownError("the evaluator threw"));
    }
    ARROW_RETURN_NOT_OK(st);
  }

  // Cohorts: requests that replay the same rows, in request order.
  std::vector<std::vector<Tree*>> cohorts;
  for (Tree& t : trees) {
    if (t.done || !t.planned) continue;
    auto it = std::find_if(cohorts.begin(), cohorts.end(),
                           [&](const std::vector<Tree*>& c) { return sameReplay(*c.front(), t); });
    if (it == cohorts.end()) {
      cohorts.push_back({&t});
    } else {
      it->push_back(&t);
    }
  }

  // ---- 4-6. each segment, every tree of a cohort in one engine -------------
  for (const auto& cohort : cohorts) {
    const Tree& t0 = *cohort.front();
    for (std::size_t s = 0; s < t0.segments.size(); ++s) {
      const ReplaySegment& seg = t0.segments[s];
      if (ceilTo(seg.answers.fromNs, t0.g) >= floorTo(seg.answers.toNs, t0.g)) {
        continue;   // no whole bucket inside this run
      }
      Group first{{}, seg.selection.range.fromNs};
      for (Tree* t : cohort) {
        if (!t->done) first.members.push_back(t);
      }
      if (first.members.empty()) break;
      std::deque<Group> work{std::move(first)};
      while (!work.empty()) {
        Group grp = std::move(work.front());
        work.pop_front();
        std::erase_if(grp.members, [](const Tree* t) { return t->done; });
        if (grp.members.empty()) continue;
        // A throw fails the trees of that group only (they shared the call).
        const std::vector<Tree*> members = grp.members;
        arrow::Status st;
        try {
          st = runGroup(l1, opts, cancel, s, std::move(grp), work);
        } catch (const std::exception& e) {
          for (Tree* t : members) t->fail(arrow::Status::UnknownError("the evaluator threw: ", e.what()));
        } catch (...) {
          for (Tree* t : members) t->fail(arrow::Status::UnknownError("the evaluator threw"));
        }
        ARROW_RETURN_NOT_OK(st);
      }
    }
  }

  std::vector<arrow::Result<RegionResult>> out;
  out.reserve(trees.size());
  for (Tree& t : trees) {
    if (!t.error.ok()) {
      out.emplace_back(t.error);
      continue;
    }
    if (!t.done) finish(t);
    out.emplace_back(std::move(t.res));
  }
  return out;
}

arrow::Result<RegionResult> evaluateRegion(const IL1Store& l1, const RegionRequest& req,
                                           const RegionEvaluatorOptions& opts) {
  ARROW_ASSIGN_OR_RAISE(auto all, evaluateRegions(l1, {req}, opts));
  return std::move(all.front());
}

arrow::Status asRequestError(arrow::Status s) {
  if (s.ok()) return s;
  return arrow::Status(s.code(), s.message(), std::make_shared<RequestErrorDetail>());
}

bool isRequestError(const arrow::Status& s) {
  if (s.ok()) return false;
  const auto& d = s.detail();
  return d != nullptr && std::string_view(d->type_id()) == RequestErrorDetail::kTypeId;
}

}  // namespace krn::data
