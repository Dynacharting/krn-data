#pragma once
//
// Test support for the region evaluator (ENC-1774): an in-memory L1 with
// RECORDED ingest windows (so the read rule, the planner's runs and the
// evaluator's whole-window widening all see real `krn.ingest_windows`
// shapes), synthetic trades, and four test-only node types registered the
// way a plugin registers its own: a fill declaration, an output-key
// declaration and a builder, and no change anywhere in the fill path (P0).
//

#include <arrow/result.h>
#include <arrow/status.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "krn/OutputKey.hpp"
#include "krn/StreamValue.hpp"
#include "krn/TreeBuilder.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/IngestWindows.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/TickRecord.hpp"
#include "krn/engine/FillDeclaration.hpp"
#include "krn/engine/NodeTypeRegistry.hpp"
#include "krn/engine/SymbolTable.hpp"
#include "krn/nodes/INode.hpp"
#include "replay/ReplayTestSupport.hpp"

namespace krn::data::filltest {

constexpr std::int64_t kSecNs = 1'000'000'000LL;
constexpr std::int64_t kMinNs = 60 * kSecNs;
// 2026-10-27 13:30:00 UTC: a minute-aligned start for the synthetic day.
constexpr std::int64_t kT0 = 1'793'059'200'000'000'000LL + 13 * 3600 * kSecNs + 30 * kMinNs;

// L1 in memory with recorded windows. `isComplete` is THE read rule
// (IngestWindows.hpp) over the recorded windows, all state = 1.
class WindowedL1Store final : public IL1Store {
public:
  WindowedL1Store(SymbolTable& symbols, SymbolTable& venues) : symbols_(symbols), venues_(venues) {}

  std::vector<Interval> windows;   // recorded, each [from, to), state = 1
  std::size_t batchRows = 97;      // small, so a replay reads many batches

  void addTrades(std::vector<TickRecord> rows) {
    for (auto& r : rows) trades_[symbols_.name(r.header.symbolId)].push_back(r);
    for (auto& [s, v] : trades_) {
      std::stable_sort(v.begin(), v.end(), [](const TickRecord& a, const TickRecord& b) {
        return a.header.tsEventNs != b.header.tsEventNs ? a.header.tsEventNs < b.header.tsEventNs
                                                        : a.header.providerSeq < b.header.providerSeq;
      });
    }
  }

  std::string_view name() const noexcept override { return "windowed-mem-l1"; }

  arrow::Result<Completeness> isComplete(std::string_view, RecordKind,
                                         TimeRange range) const override {
    ++completenessAsks;
    std::vector<IngestWindowRow> rows;
    for (const auto& w : windows) rows.push_back(IngestWindowRow{w.fromNs, w.toNs, 1, 1});
    return krn::data::isComplete(rows, range.fromNs, range.toNs);
  }

  arrow::Result<std::unique_ptr<IBlockStream>> select(const Selection& sel) const override {
    ++selects;
    if (sel.range.toNs <= sel.range.fromNs) return arrow::Status::Invalid("empty range");
    for (const auto& s : sel.symbols) {
      ARROW_ASSIGN_OR_RAISE(auto c, isComplete(s, sel.kind, sel.range));
      ARROW_RETURN_NOT_OK(completenessRefusal(s, sel.kind, sel.range, c));
    }
    if (sel.kind != RecordKind::Trade) return arrow::Status::Invalid("only trades here");
    std::vector<CanonicalBatch> out;
    for (const auto& s : sel.symbols) {
      auto it = trades_.find(s);
      if (it == trades_.end()) continue;
      std::vector<TickRecord> part;
      for (const auto& r : it->second) {
        if (r.header.tsEventNs < sel.range.fromNs || r.header.tsEventNs >= sel.range.toNs) continue;
        part.push_back(r);
        if (part.size() == batchRows) {
          ARROW_ASSIGN_OR_RAISE(auto b, encodeTrades(part, symbols_, venues_));
          out.push_back(CanonicalBatch{RecordKind::Trade, b});
          part.clear();
        }
      }
      if (!part.empty()) {
        ARROW_ASSIGN_OR_RAISE(auto b, encodeTrades(part, symbols_, venues_));
        out.push_back(CanonicalBatch{RecordKind::Trade, b});
      }
    }
    return std::make_unique<replaytest::VecStream>(std::move(out));
  }

  mutable std::size_t selects = 0;
  mutable std::size_t completenessAsks = 0;

private:
  SymbolTable& symbols_;
  SymbolTable& venues_;
  std::map<std::string, std::vector<TickRecord>> trades_;
};

// One trade a second over [from, to), price (n + 1) dollars for the n-th
// second after `kT0`, so a bucket's max is its last trade's index + 1.
inline std::vector<TickRecord> tradesEverySecond(SymbolTable& syms, SymbolTable& venues,
                                                 const std::string& sym, std::int64_t from,
                                                 std::int64_t to) {
  std::vector<TickRecord> v;
  for (std::int64_t t = from; t < to; t += kSecNs) {
    TickRecord r;
    r.header.tsEventNs   = t;
    r.header.tsRecvNs    = t;
    r.header.providerSeq = static_cast<std::uint64_t>((t - kT0) / kSecNs) + 1;
    r.header.symbolId    = syms.intern(sym);
    r.header.venueId     = venues.intern("XNAS");
    r.kind  = RecordKind::Trade;
    r.price = ((t - kT0) / kSecNs + 1) * 1'000'000'000LL;
    r.size  = 100;
    v.push_back(r);
  }
  return v;
}

// ---------------------------------------------------------------------------
// Test-only node types, as a plugin registers them
// ---------------------------------------------------------------------------
//
//   FillTestBucket   {periodMs, warmValues}: stamps each value with its
//                    event-time bucket and passes it on at once (so a bucket
//                    emits once per value), declares the event-time key, and
//                    REPORTS warm-up: satisfied once it has seen `warmValues`
//                    values. A node whose warm-up cannot be planned (M4).
//   FillTestSilent   the same, but declares reportsWarmup and never answers.
//   FillTestPriced   {periodMs, tick}: the same as FillTestBucket, and also
//                    declares an ORDERED FLOAT64 `price` key on grid `tick`
//                    (an (H)-shaped second key) and stamps its value on the
//                    ENC-1834 carrier: the input value floored to the tick.
//   FillTestUnpriced declares the same `price` key and never stamps it.
//   FillTestColdFirst {periodMs, warmValues, coldFrom}: as FillTestBucket, but
//                    its outputs after the first `coldFrom` (default 0) and
//                    before the `warmValues`-th are COLD (StreamValue::warm, ENC-1839)
//                    and it neither reports nor declares any history, so the
//                    ledger and the planned count never see it: only the bit
//                    on its outputs says those buckets are cold (ENC-1901).
class FillTestBucketNode final : public INode {
public:
  enum class Price { None, Stamped, Declared };

  FillTestBucketNode(std::int64_t periodMs, std::uint64_t warmValues, bool silent, Price price,
                     double tick, std::shared_ptr<INode> down, std::uint64_t coldFrom = 0)
      : periodMs_(periodMs), warm_(warmValues), coldFrom_(coldFrom), silent_(silent),
        price_(price), tick_(tick), down_(std::move(down)) {}

  void onValue(const StreamValue& sv) override {
    // ENC-1839: a history node counts only warm inputs, and emits cold until
    // its declared history was built from them (FillDeclaration::tracksWarmth).
    if (sv.warm) ++seen_;
    StreamValue o = sv;
    o.warm = sv.warm && (seen_ <= coldFrom_ || seen_ >= warm_);
    o.keys.clear();   // a bucketing node starts a fresh key set (StreamValue.hpp)
    std::int64_t ms = sv.eventTimeNs / 1'000'000;
    std::int64_t q = ms / periodMs_;
    if (ms % periodMs_ != 0 && ms < 0) --q;
    o.bucketStartMs = q * periodMs_;
    if (price_ == Price::Stamped) {
      double v = 0.0;
      if (const double* d = std::get_if<double>(&sv.value)) v = *d;
      if (const int* i = std::get_if<int>(&sv.value)) v = *i;
      o.keys.push_back(KeyValue{"price", OutputKeyScalar::ofFloat64(std::floor(v / tick_) * tick_)});
    }
    if (down_) down_->onValue(o);
  }
  void shutdown() noexcept override {}
  std::optional<bool> warmupSatisfied() const noexcept override {
    if (silent_) return std::nullopt;
    return seen_ >= warm_;
  }

private:
  std::int64_t           periodMs_;
  std::uint64_t          warm_;
  std::uint64_t          coldFrom_;   // outputs coldFrom_+1 .. warm_-1 are cold
  bool                   silent_;
  Price                  price_;
  double                 tick_;
  std::uint64_t          seen_ = 0;
  std::shared_ptr<INode> down_;
};

inline void registerFillTestNodeTypes() {
  auto period = [](const rapidjson::Value& s) -> std::int64_t {
    return s.HasMember("periodMs") ? s["periodMs"].GetInt64() : 60000;
  };
  auto warm = [](const rapidjson::Value& s) -> std::uint64_t {
    return s.HasMember("warmValues") ? s["warmValues"].GetUint64() : 0;
  };
  auto tick = [](const rapidjson::Value& s) -> double {
    return s.HasMember("tick") ? s["tick"].GetDouble() : 0.25;
  };
  auto coldFrom = [](const rapidjson::Value& s) -> std::uint64_t {
    return s.HasMember("coldFrom") ? s["coldFrom"].GetUint64() : 0;
  };
  using Price = FillTestBucketNode::Price;
  for (const char* t : {"FillTestBucket", "FillTestSilent", "FillTestPriced", "FillTestUnpriced",
                        "FillTestColdFirst"}) {
    const bool  coldFirst = std::string(t) == "FillTestColdFirst";
    const bool  silent = std::string(t) == "FillTestSilent" || coldFirst;
    const Price price  = std::string(t) == "FillTestPriced"     ? Price::Stamped
                         : std::string(t) == "FillTestUnpriced" ? Price::Declared
                                                                : Price::None;
    const bool priced = price != Price::None;
    engine::NodeTypeRegistry::registerNodeType(
        t, [=](const rapidjson::Value& spec, const std::string&, const tree::Deps&,
               std::shared_ptr<INode> down) -> std::shared_ptr<INode> {
          return std::make_shared<FillTestBucketNode>(period(spec), warm(spec), silent, price,
                                                      tick(spec), std::move(down),
                                                      coldFirst ? coldFrom(spec) : 0);
        });
    engine::NodeTypeRegistry::declareFill(
        t, coldFirst ? engine::FillDeclaration::replayableWith()
                     : engine::FillDeclaration::replayableReportingWarmup().trackingWarmth());
    engine::NodeTypeRegistry::declareOutputKeys(t, [=](const rapidjson::Value& spec) {
      std::vector<OutputKey> keys{OutputKey::eventTimeBucket(period(spec))};
      if (priced) {
        OutputKey p;
        p.name  = "price";
        p.dtype = OutputKey::Dtype::Float64;
        p.kind  = OutputKey::Kind::Ordered;
        p.grid  = OutputKeyScalar::ofFloat64(tick(spec));
        keys.push_back(p);
      }
      return keys;
    });
  }
}

}  // namespace krn::data::filltest
