#include "krn/data/MboTradesCheck.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <deque>
#include <tuple>
#include <variant>

namespace krn::data::mbotrades {

namespace {

std::int64_t toFixed(double px) {
  return static_cast<std::int64_t>(
      std::llround(px * static_cast<double>(feed::kRecordPriceScale)));
}

std::vector<Trade> tradesOf(const std::vector<feed::FeedEvent>& frame) {
  std::vector<Trade> out;
  for (const auto& ev : frame) {
    const auto* t = std::get_if<feed::ObTradeEvent>(&ev);
    if (t == nullptr) continue;
    out.push_back(Trade{static_cast<std::int64_t>(t->timestampNs), toFixed(t->price), t->size,
                        t->aggressor, t->restingOrderId.has_value()});
  }
  return out;
}

using FullKey = std::tuple<std::int64_t, std::int64_t, std::uint64_t, int>;
using TsKey = std::tuple<std::int64_t, std::int64_t, std::uint64_t>;

FullKey fullKey(const Trade& t) {
  return {t.tsNs, t.price, t.size, static_cast<int>(t.aggressor)};
}
TsKey tsKey(const Trade& t) { return {t.tsNs, t.price, t.size}; }

// Removes from `a` and `b` every pair equal under `key`, counting them.
// Order within each side is kept.
template <typename KeyFn>
std::uint64_t matchOut(std::vector<Trade>& a, std::vector<Trade>& b, KeyFn key) {
  using K = decltype(key(a.front()));
  std::map<K, std::uint64_t> bCount;
  for (const auto& t : b) ++bCount[key(t)];
  std::map<K, std::uint64_t> taken;
  std::vector<Trade> aLeft;
  for (const auto& t : a) {
    auto it = bCount.find(key(t));
    if (it != bCount.end() && it->second > 0) {
      --it->second;
      ++taken[key(t)];
    } else {
      aLeft.push_back(t);
    }
  }
  std::uint64_t n = 0;
  std::vector<Trade> bLeft;
  for (const auto& t : b) {
    auto it = taken.find(key(t));
    if (it != taken.end() && it->second > 0) {
      --it->second;
      ++n;
    } else {
      bLeft.push_back(t);
    }
  }
  a = std::move(aLeft);
  b = std::move(bLeft);
  return n;
}

}  // namespace

std::vector<Trade> deriveFromMessage(const std::vector<feed::MboRecord>& rows,
                                     const std::string& symbol) {
  return tradesOf(feed::RecordAdapter::translateMessage(rows, symbol, nullptr));
}

std::vector<Trade> fromTradesRow(const feed::TradeRecord& r, const std::string& symbol) {
  return tradesOf(feed::RecordAdapter::translateTrade(r, symbol, nullptr));
}

std::map<std::int64_t, Bar> minuteBars(const std::vector<Trade>& trades) {
  constexpr std::int64_t kMinute = 60'000'000'000LL;
  std::map<std::int64_t, Bar> bars;
  for (const auto& t : trades) {
    const std::int64_t m = t.tsNs - (t.tsNs % kMinute);
    auto [it, fresh] = bars.try_emplace(m);
    Bar& b = it->second;
    if (fresh) {
      b.open = b.high = b.low = t.price;
    }
    b.high = std::max(b.high, t.price);
    b.low = std::min(b.low, t.price);
    b.close = t.price;
    b.volume += t.size;
    ++b.count;
  }
  return bars;
}

Diff compare(const std::vector<Trade>& mbo, const std::vector<Trade>& table,
             std::int64_t toleranceNs) {
  Diff d;
  d.mboTrades = mbo.size();
  d.tableTrades = table.size();
  for (const auto& t : mbo) d.mboVolume += t.size;
  for (const auto& t : table) d.tableVolume += t.size;

  std::vector<Trade> a = mbo;
  std::vector<Trade> b = table;
  d.exact = matchOut(a, b, fullKey);
  d.aggressorOnly = matchOut(a, b, tsKey);

  // Pass 3: (price, size) within the tolerance, greedy in time order, the
  // nearest candidate first. Both residues stay sorted by ts (they are
  // subsequences of time-ordered input).
  std::map<std::pair<std::int64_t, std::uint64_t>, std::deque<std::size_t>> byPs;
  for (std::size_t i = 0; i < b.size(); ++i) byPs[{b[i].price, b[i].size}].push_back(i);
  std::vector<bool> bUsed(b.size(), false);
  std::vector<Trade> aLeft;
  for (const auto& t : a) {
    auto it = byPs.find({t.price, t.size});
    bool matched = false;
    if (it != byPs.end()) {
      auto& q = it->second;
      while (!q.empty() && (bUsed[q.front()] || b[q.front()].tsNs < t.tsNs - toleranceNs)) {
        q.pop_front();
      }
      std::size_t best = 0;
      std::int64_t bestDt = toleranceNs + 1;
      for (std::size_t j : q) {
        if (bUsed[j]) continue;
        const std::int64_t dt = std::llabs(b[j].tsNs - t.tsNs);
        if (b[j].tsNs > t.tsNs + toleranceNs) break;
        if (dt < bestDt) {
          bestDt = dt;
          best = j;
        }
      }
      if (bestDt <= toleranceNs) {
        bUsed[best] = true;
        ++d.near;
        d.nearMaxAbsDtNs = std::max(d.nearMaxAbsDtNs, bestDt);
        matched = true;
      }
    }
    if (!matched) aLeft.push_back(t);
  }
  d.onlyMbo = std::move(aLeft);
  for (std::size_t j = 0; j < b.size(); ++j) {
    if (!bUsed[j]) d.onlyTable.push_back(b[j]);
  }

  const auto mb = minuteBars(mbo);
  const auto tb = minuteBars(table);
  for (const auto& [m, bar] : mb) {
    auto it = tb.find(m);
    if (it == tb.end()) {
      ++d.barsOnlyMbo;
      continue;
    }
    ++d.barsBoth;
    if (bar == it->second) {
      ++d.barsEqual;
    } else {
      d.barsDiffering.push_back(m);
    }
  }
  for (const auto& [m, bar] : tb) {
    if (mb.find(m) == mb.end()) ++d.barsOnlyTable;
  }
  return d;
}

}  // namespace krn::data::mbotrades
