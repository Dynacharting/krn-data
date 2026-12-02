// The region evaluator (ENC-1774). Design: krn/data/RegionEvaluator.hpp.
#include "krn/data/RegionEvaluator.hpp"

#include <algorithm>
#include <cmath>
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

// One replay engine with the tree built on it (§2.4 "How the replay is
// driven"): a fresh ReplaySource, a WarmupLedger on Deps::warmup, and a
// Responder whose send callback is the capture point (upstream of the lossy
// outbox, so the capture is lossless).
class Engine {
public:
  enum class Warmth { Warm, Cold, Unreported };

  // Every failure is a Status, never an exception out of `evaluateRegion`: a
  // second live engine in the process (ReplaySource's claim), a throwing
  // plugin factory or registerWith.
  static arrow::Result<std::unique_ptr<Engine>> make(const RegionEvaluatorOptions& opts) {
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
    return e;
  }

  ~Engine() {
    for (auto& n : chain_.keepAlive) {
      if (n) n->shutdown();
    }
    if (chain_.head) chain_.head->shutdown();
    if (responder_) responder_->shutdown();
    chain_ = tree::BuiltChain{};
    responder_.reset();
    src_.reset();   // releases the process for the next engine
  }

  Engine(const Engine&)            = delete;
  Engine& operator=(const Engine&) = delete;

  arrow::Status build(const rapidjson::Value& tree) {
    ledger_ = std::make_shared<engine::WarmupLedger>(cfg_);
    tree::Deps deps = src_->deps();
    deps.warmup = ledger_;
    responder_ = std::make_shared<nodes::Responder>(
        [this](const server::RequestKey&, const StreamValue& sv) { out_.push_back(sv); },
        server::RequestKey{std::string("region")});
    try {
      chain_ = tree::buildForRequest(tree, deps, responder_);
    } catch (const std::exception& e) {
      return asRequestError(arrow::Status::Invalid("the tree does not build: ", e.what()));
    }
    return arrow::Status::OK();
  }

  // Replays [from, to) of `symbol`'s `kind` rows; a no-op when empty.
  arrow::Status replay(const IL1Store& l1, const std::string& symbol, RecordKind kind,
                       std::int64_t from, std::int64_t to) {
    if (from >= to) return arrow::Status::OK();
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
    if (st.rows != 0) lastRowTs_ = st.lastTsEventNs;
    // The records of the stream that reached the engine: one frame per
    // trades row, one per MBO venue message (the adapter, ENC-1768).
    frames_ = st.adapter.frames;
    return arrow::Status::OK();
  }

  // Called between replays, on this thread: between values (Fillability.hpp).
  Warmth warmth(std::uint64_t needCount, std::vector<std::string>* unreported) const {
    const auto s = ledger_->status();
    if (!s.unreported.empty()) {
      if (unreported) *unreported = s.unreported;
      return Warmth::Unreported;
    }
    if (frames_ < needCount || !s.pending.empty()) return Warmth::Cold;
    return Warmth::Warm;
  }

  const std::vector<StreamValue>& captured() const noexcept { return out_; }
  std::uint64_t rows() const noexcept { return rows_; }
  // The event time of the last row that reached the engine, if any did.
  std::optional<std::int64_t> lastRowTs() const noexcept { return lastRowTs_; }

private:
  explicit Engine(const RegionEvaluatorOptions& opts) : cfg_(opts.engine) {}

  util::Config                          cfg_;
  std::unique_ptr<ReplaySource>         src_;
  std::shared_ptr<engine::WarmupLedger> ledger_;
  std::shared_ptr<nodes::Responder>     responder_;
  tree::BuiltChain                      chain_;
  std::vector<StreamValue>              out_;
  std::uint64_t                         rows_   = 0;
  std::uint64_t                         frames_ = 0;
  std::optional<std::int64_t>           lastRowTs_;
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

arrow::Result<RegionResult> evaluateRegion(const IL1Store& l1, const RegionRequest& req,
                                           const RegionEvaluatorOptions& opts) {
  if (!inFillProcess()) {
    return arrow::Status::Invalid(
        "the region evaluator runs only in the krn_fill process: call enterFillProcess() "
        "first (chart fill SPEC D-e, §2.4 item 3)");
  }
  if (req.tree == nullptr || !req.tree->IsObject()) {
    return asRequestError(arrow::Status::Invalid("a region request carries no tree object"));
  }
  const rapidjson::Value& tree = *req.tree;
  const auto sk = tree.FindMember("streamKey");
  if (sk == tree.MemberEnd() || !sk->value.IsString() || sk->value.GetStringLength() == 0) {
    return asRequestError(arrow::Status::Invalid("the tree names no streamKey"));
  }
  const std::string symbol = sk->value.GetString();

  RegionResult res;

  // ---- 2. fillability: the walk, against a registered engine --------------
  engine::FillAnalysis fa;
  {
    // The plugins' computers and providers are what the walk judges, so they
    // must be registered first: a ReplaySource does exactly that.
    ARROW_ASSIGN_OR_RAISE(auto probe, Engine::make(opts));
    fa = engine::analyzeFill(tree, opts.engine);
    try {
      res.keys = tree::resolveOutputKeys(tree);
    } catch (const std::exception& e) {
      if (fa.fillable()) return asRequestError(arrow::Status::Invalid("the tree does not build: ", e.what()));
    }
  }
  for (const auto& r : fa.refusals) res.refusals.push_back(describe(r));

  int etIdx = -1;
  for (std::size_t i = 0; i < res.keys.size(); ++i) {
    if (res.keys[i].eventTime) etIdx = static_cast<int>(i);
  }
  if (fa.fillable() && etIdx < 0) {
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
    return res;
  }

  const OutputKey& et = res.keys[static_cast<std::size_t>(etIdx)];
  if (!et.grid || et.grid->arm != OutputKeyScalar::Arm::Int64 || et.grid->i64 <= 0) {
    return asRequestError(arrow::Status::Invalid("the event-time key '", et.name,
                                  "' declares no positive int64 grid"));
  }
  const std::int64_t g = et.grid->i64;

  // ---- the requested ranges (treaty KeyRange) ------------------------------
  std::int64_t lo = kMin;
  std::int64_t hi = kMax;
  // The other keys' ranges, applied to the outputs at the end (D-l: only the
  // event-time key reaches L1). Indexed into res.keys.
  struct KeyFilter {
    std::size_t     idx;
    OutputKeyScalar lo, hi;
  };
  std::vector<KeyFilter> keyFilters;
  {
    std::set<std::string> named;
    for (const auto& r : req.ranges) {
      const auto it = std::find_if(res.keys.begin(), res.keys.end(),
                                   [&](const OutputKey& k) { return k.name == r.key; });
      if (it == res.keys.end()) {
        return asRequestError(arrow::Status::Invalid("a range names the key '", r.key,
                                      "', which the stream does not declare"));
      }
      if (!named.insert(r.key).second) {
        return asRequestError(arrow::Status::Invalid("a range names the key '", r.key, "' twice"));
      }
      if (it->kind != OutputKey::Kind::Ordered) {
        return asRequestError(arrow::Status::Invalid("the key '", r.key, "' is categorical, not rangeable"));
      }
      const auto want = it->dtype == OutputKey::Dtype::Int64 ? OutputKeyScalar::Arm::Int64
                                                             : OutputKeyScalar::Arm::Float64;
      if (r.lo.arm != want || r.hi.arm != want) {
        return asRequestError(arrow::Status::Invalid("a bound of the key '", r.key,
                                      "' does not match its dtype"));
      }
      if (want == OutputKeyScalar::Arm::Float64 &&
          (!std::isfinite(r.lo.f64) || !std::isfinite(r.hi.f64))) {
        return asRequestError(arrow::Status::Invalid("a bound of the key '", r.key, "' is not finite"));
      }
      const bool inverted = want == OutputKeyScalar::Arm::Int64 ? r.lo.i64 > r.hi.i64
                                                                : r.lo.f64 > r.hi.f64;
      if (inverted) return asRequestError(arrow::Status::Invalid("the range of the key '", r.key, "' has lo > hi"));
      if (it->eventTime) {
        lo = r.lo.i64;
        hi = r.hi.i64;
        continue;
      }
      if (it->grid) {
        const OutputKeyScalar& gr = *it->grid;
        const bool ok = gr.arm == want && (want == OutputKeyScalar::Arm::Int64
                                               ? gr.i64 > 0
                                               : std::isfinite(gr.f64) && gr.f64 > 0.0);
        if (!ok) {
          return asRequestError(arrow::Status::Invalid(
              "the key '", r.key,
              "' declares a grid that is not a positive finite value of its dtype"));
        }
      }
      keyFilters.push_back(
          KeyFilter{static_cast<std::size_t>(it - res.keys.begin()), r.lo, r.hi});
    }
  }

  // ---- 3. the event-time range and the plan --------------------------------
  ARROW_ASSIGN_OR_RAISE(const RecordKind kind, chooseL1Kind(sources));
  const std::int64_t span = std::max<std::int64_t>(0, fa.warmup.spanNs);

  // Where the request left an end unbounded, the data bounds it: what L1 holds.
  std::int64_t evLo = lo;
  std::int64_t evHi = hi;
  if (lo == kMin || hi == kMax) {
    ARROW_ASSIGN_OR_RAISE(const Completeness all,
                          l1.isComplete(symbol, kind, TimeRange{kMin, kMax}));
    const auto runs = mergeIntervals(all.covered);
    if (runs.empty()) {
      res.notIngested.push_back(EventTimeRange{lo, hi});
      return res;
    }
    if (lo == kMin) evLo = std::max(evLo, runs.front().fromNs);
    if (hi == kMax) evHi = std::min(evHi, runs.back().toNs - 1);
  }
  // Keep the bucket arithmetic away from the int64 ends.
  constexpr std::int64_t kEdge = std::int64_t{1} << 62;
  constexpr std::int64_t kMaxGrid = std::int64_t{1} << 60;
  if (evLo <= evHi && (evLo < -kEdge || evHi > kEdge || g > kMaxGrid)) {
    return asRequestError(arrow::Status::Invalid("the event-time range [", evLo, ", ", evHi,
                                  "] is too close to the int64 bounds to bucket"));
  }

  std::vector<Interval> computed;   // bucket spans computed warm, half-open
  if (evLo <= evHi) {
    const std::int64_t dataFrom = floorTo(evLo, g);
    const std::int64_t dataTo   = floorTo(evHi, g) + g;

    ARROW_ASSIGN_OR_RAISE(
        const Completeness c,
        l1.isComplete(symbol, kind, TimeRange{satSub(dataFrom, span), dataTo}));
    PlanRequest pr;
    pr.symbol       = symbol;
    pr.region       = TimeRange{dataFrom, dataTo};
    pr.warmupSpanNs = span;
    pr.sources      = sources;
    ARROW_ASSIGN_OR_RAISE(const L1Plan plan, planFromCoverage(pr, c.covered));
    const std::vector<Interval> runs = mergeIntervals(c.covered);

    // ---- 4-6. each segment, in a fresh engine ------------------------------
    for (const ReplaySegment& seg : plan.segments) {
      const std::int64_t b0   = ceilTo(seg.answers.fromNs, g);
      const std::int64_t bEnd = floorTo(seg.answers.toNs, g);
      if (b0 >= bEnd) continue;   // no whole bucket inside this run
      const auto runIt = std::find_if(runs.begin(), runs.end(), [&](const Interval& r) {
        return r.fromNs <= seg.selection.range.fromNs && seg.selection.range.toNs <= r.toNs;
      });
      if (runIt == runs.end()) {
        return arrow::Status::Invalid("a planned segment lies in no run of coverage");
      }
      const Interval run = *runIt;

      std::int64_t start = seg.selection.range.fromNs;
      std::vector<std::string> unreported;
      bool unfillable = false;

      // One attempt per replay start. Each attempt is a fresh engine from
      // `start`: the ledger at the region's lower edge first (it covers a
      // bucket that is SILENT because a node upstream was cold, which no
      // output can mark), then the region itself, where every output carries
      // its warm/cold bit (ENC-1839, M4). While the ledger is unsatisfied, or
      // any region bucket holds a cold output, the start moves back by one
      // whole ingested window and the attempt is redone. When the data runs
      // out, what is still cold is no data (D-p, Nick 18:59Z).
      for (;;) {
        std::unique_ptr<Engine> eng;
        ARROW_ASSIGN_OR_RAISE(eng, Engine::make(opts));
        ++res.stats.engines;
        ARROW_RETURN_NOT_OK(eng->build(tree));
        ARROW_RETURN_NOT_OK(eng->replay(l1, symbol, kind, start, b0));
        std::int64_t at = std::max(start, b0);
        std::optional<std::int64_t> warmFrom;
        const std::int64_t wider = widenOneWindow(start, run, c.survivingWindows);
        const auto w = eng->warmth(fa.warmup.count, &unreported);
        if (w == Engine::Warmth::Unreported) { unfillable = true; break; }
        if (w == Engine::Warmth::Warm) {
          warmFrom = b0;
        } else if (wider < start) {
          ++res.stats.widenings;
          res.stats.rows += eng->rows();
          start = wider;
          continue;
        } else {
          // The data ran out before the ledger was satisfied: a bucket at a
          // time, and every bucket before the first warm boundary is no data.
          for (std::int64_t b = b0; b < bEnd; b += g) {
            ARROW_RETURN_NOT_OK(eng->replay(l1, symbol, kind, b, b + g));
            at = b + g;
            const auto wb = eng->warmth(fa.warmup.count, &unreported);
            if (wb == Engine::Warmth::Unreported) { unfillable = true; break; }
            if (wb == Engine::Warmth::Warm) { warmFrom = b + g; break; }
          }
          if (unfillable) break;
        }

        if (!warmFrom || *warmFrom >= bEnd) {
          res.stats.rows += eng->rows();
          break;
        }

        // A window hands a bucket on when a later value arrives, and a
        // bucket's value can travel through every window of the tree before
        // it reaches the output. So the replay goes on past the last bucket
        // by the tree's summed window span (D-p's own depth) and one bucket
        // more, inside the run, in one read.
        const std::int64_t tailEnd = std::min(run.toNs, satAdd(satAdd(bEnd, span), g));
        ARROW_RETURN_NOT_OK(eng->replay(l1, symbol, kind, at, std::max(bEnd, tailEnd)));

        // ---- cold region buckets (ENC-1839's bit) ---------------------------
        // A region bucket holding ANY cold output is cold, whatever its other
        // keys: a cold value's other keys may differ from live's as well.
        std::set<std::int64_t> cold;
        std::optional<std::int64_t> maxKey;
        std::vector<std::pair<std::vector<OutputKeyScalar>, const StreamValue*>> keyed;
        keyed.reserve(eng->captured().size());
        for (const StreamValue& sv : eng->captured()) {
          ARROW_ASSIGN_OR_RAISE(auto key, readOutputKey(res.keys, sv));
          const std::int64_t v = key[static_cast<std::size_t>(etIdx)].i64;
          maxKey = maxKey ? std::max(*maxKey, v) : v;
          if (v < *warmFrom || v >= bEnd) continue;          // not computed here
          if (!regionKeepsBucket(v, g, lo, hi)) continue;    // outside the region
          if (!sv.warm) cold.insert(floorTo(v, g));
          keyed.emplace_back(std::move(key), &sv);
        }
        if (!cold.empty() && wider < start) {
          ++res.stats.widenings;
          res.stats.rows += eng->rows();
          start = wider;
          continue;
        }

        // ---- the filter ----------------------------------------------------
        // Only warm outputs are records, and a cold bucket returns none of its
        // outputs: it is answered as no data below, never as a partial bucket.
        for (auto& [key, sv] : keyed) {
          const std::int64_t v = key[static_cast<std::size_t>(etIdx)].i64;
          if (cold.count(floorTo(v, g)) != 0) continue;
          const bool inOthers =
              std::all_of(keyFilters.begin(), keyFilters.end(), [&](const KeyFilter& f) {
                return regionKeepsKey(res.keys[f.idx], key[f.idx], f.lo, f.hi);
              });
          if (!inOthers) continue;   // outside another key's range
          res.records.push_back(RegionRecord{std::move(key), *sv});
        }
        // SETTLED: a bucket is computed when every input it depends on was
        // ingested (treaty RegionEnd.not_ingested), and the value that hands
        // it on is one of them. A bucket [b, b + g) is settled when the
        // stream has emitted at or after it (its key, or a later one), or
        // when a ROW at or after b + g + span reached the engine (every
        // window's hand-on has had its later value; a replayed range with no
        // rows hands nothing on, so the range alone settles nothing). Past
        // both, at the end of the data in a run, a bucket that emitted
        // nothing may only not have been handed on: no data, not empty.
        std::int64_t settledEnd = *warmFrom;
        if (maxKey) settledEnd = std::max(settledEnd, *maxKey + g);
        if (auto last = eng->lastRowTs()) {
          settledEnd = std::max(settledEnd, floorTo(satSub(*last, span), g));
        }
        settledEnd = std::min(settledEnd, bEnd);
        // Computed: [warmFrom, settledEnd) minus the cold buckets, which are
        // no data (the data ran out before they warmed).
        std::int64_t from = *warmFrom;
        for (const std::int64_t b : cold) {
          if (b >= settledEnd) break;
          if (b > from) computed.push_back(Interval{from, b});
          from = std::max(from, b + g);
        }
        if (settledEnd > from) computed.push_back(Interval{from, settledEnd});
        res.stats.rows += eng->rows();
        break;
      }
      if (unfillable) {
        res = RegionResult{};
        res.unfillable = true;
        for (const auto& n : unreported) {
          res.refusals.push_back("node " + n +
                                 ": it declares reportsWarmup but does not report "
                                 "(INode::warmupSatisfied), so its warm-up cannot be judged");
        }
        return res;
      }

      if (warmFrom && *warmFrom < bEnd) {
        // A window hands a bucket on when a later value arrives, and a
        // bucket's value can travel through every window of the tree before
        // it reaches the output. So the replay goes on past the last bucket
        // by the tree's summed window span (D-p's own depth) and one bucket
        // more, inside the run, in one read.
        const std::int64_t tailEnd = std::min(run.toNs, satAdd(satAdd(bEnd, span), g));
        ARROW_RETURN_NOT_OK(eng->replay(l1, symbol, kind, at, std::max(bEnd, tailEnd)));
        at = std::max({at, bEnd, tailEnd});

        // ---- the filter ----------------------------------------------------
        std::optional<std::int64_t> maxKey;
        for (const StreamValue& sv : eng->captured()) {
          ARROW_ASSIGN_OR_RAISE(auto key, readOutputKey(res.keys, sv));
          const std::int64_t v = key[static_cast<std::size_t>(etIdx)].i64;
          maxKey = maxKey ? std::max(*maxKey, v) : v;
          if (v < *warmFrom || v >= bEnd) continue;   // not computed warm here
          if (!regionKeepsBucket(v, g, lo, hi)) continue;   // outside the region
          const bool inOthers =
              std::all_of(keyFilters.begin(), keyFilters.end(), [&](const KeyFilter& f) {
                return regionKeepsKey(res.keys[f.idx], key[f.idx], f.lo, f.hi);
              });
          if (!inOthers) continue;   // outside another key's range
          res.records.push_back(RegionRecord{std::move(key), sv});
        }
        // SETTLED: a bucket is computed when every input it depends on was
        // ingested (treaty RegionEnd.not_ingested), and the value that hands
        // it on is one of them. A bucket [b, b + g) is settled when the
        // stream has emitted at or after it (its key, or a later one), or
        // when a ROW at or after b + g + span reached the engine (every
        // window's hand-on has had its later value; a replayed range with no
        // rows hands nothing on, so the range alone settles nothing). Past
        // both, at the end of the data in a run, a bucket that emitted
        // nothing may only not have been handed on: no data, not empty.
        std::int64_t settledEnd = *warmFrom;
        if (maxKey) settledEnd = std::max(settledEnd, *maxKey + g);
        if (auto last = eng->lastRowTs()) {
          settledEnd = std::max(settledEnd, floorTo(satSub(*last, span), g));
        }
        settledEnd = std::min(settledEnd, bEnd);
        if (settledEnd > *warmFrom) computed.push_back(Interval{*warmFrom, settledEnd});
      }
      res.stats.rows += eng->rows();
    }
  }

  // ---- 7. not ingested: [lo, hi] minus the computed bucket spans ------------
  std::sort(computed.begin(), computed.end(),
            [](const Interval& a, const Interval& b) { return a.fromNs < b.fromNs; });
  std::int64_t cursor = lo;
  bool done = false;
  for (const Interval& s : computed) {
    if (s.fromNs > cursor) {
      const std::int64_t end = std::min(hi, s.fromNs - 1);
      if (cursor <= end) res.notIngested.push_back(EventTimeRange{cursor, end});
    }
    if (s.toNs > hi) { done = true; break; }   // s.toNs - 1 >= hi: the rest is computed
    cursor = std::max(cursor, s.toNs);
  }
  if (!done && cursor <= hi) res.notIngested.push_back(EventTimeRange{cursor, hi});
  return res;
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
