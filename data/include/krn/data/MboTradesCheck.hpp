// MboTradesCheck — the light check of chart fill D-i (ENC-1777): trades
// derived from MBO executions against the `trades` table for the same day.
//
// Light by ruling (SPEC 2026-12-01-chart-fill §D-i, §2.5: "just
// experimental"): it reports, it gates nothing. A tree that needs the book
// reads book_events only and takes its trades from the MBO executions, so the
// question is how far those trades are from the ones a trades-only tree reads.
//
// Both sides go through krn-common's own RecordAdapter, the code a replay runs
// (`translateMessage` for one venue message of MBO rows, `translateTrade` for
// one trades row), so what is compared is the ObTradeEvent the engine would
// see, not a re-derivation of it.
//
// Matching is in three passes, each over what the previous left:
//   1. exact:     (ts_event, price, size, aggressor)
//   2. aggressor: (ts_event, price, size), the aggressor differing
//   3. near:      (price, size) with |ts_event difference| <= toleranceNs,
//                 nearest first in time order
// What is left after pass 3 is reported row by row (up to a cap).
//
// Bars: 1-minute OHLCV bars over each side's trades in (ts_event, arrival)
// order, compared bar for bar — the shape a chart fill draws.
#pragma once

#include "krn/feed/RecordAdapter.hpp"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace krn::data::mbotrades {

// One trade as the engine sees it: the ObTradeEvent's fields, the price back
// in the records' 1e-9 fixed point so it keys exactly.
struct Trade {
  std::int64_t  tsNs = 0;
  std::int64_t  price = 0;    // 1e-9 fixed
  std::uint64_t size = 0;
  krn::Aggressor aggressor = krn::Aggressor::Unknown;
  bool          withRestingOrder = false;   // an F was part of it (MBO side only)

  bool operator==(const Trade&) const = default;
};

// The trades RecordAdapter derives from one venue message's MBO rows.
std::vector<Trade> deriveFromMessage(const std::vector<feed::MboRecord>& rows,
                                     const std::string& symbol);
// The trade RecordAdapter makes of one trades row (empty: refused, no price).
std::vector<Trade> fromTradesRow(const feed::TradeRecord& r, const std::string& symbol);

struct Bar {
  std::int64_t  open = 0, high = 0, low = 0, close = 0;   // 1e-9 fixed
  std::uint64_t volume = 0;
  std::uint64_t count = 0;
  bool operator==(const Bar&) const = default;
};
// Minute bars keyed by the minute's start (ns). Input in arrival order.
std::map<std::int64_t, Bar> minuteBars(const std::vector<Trade>& trades);

struct Diff {
  std::uint64_t mboTrades = 0, tableTrades = 0;
  std::uint64_t mboVolume = 0, tableVolume = 0;
  std::uint64_t exact = 0;
  std::uint64_t aggressorOnly = 0;   // pass 2
  std::uint64_t near = 0;            // pass 3
  std::int64_t  nearMaxAbsDtNs = 0;
  std::vector<Trade> onlyMbo;        // unmatched after pass 3, in time order
  std::vector<Trade> onlyTable;
  std::uint64_t barsBoth = 0, barsEqual = 0, barsOnlyMbo = 0, barsOnlyTable = 0;
  std::vector<std::int64_t> barsDiffering;   // minute starts, both sides present
};

Diff compare(const std::vector<Trade>& mbo, const std::vector<Trade>& table,
             std::int64_t toleranceNs);

}  // namespace krn::data::mbotrades
