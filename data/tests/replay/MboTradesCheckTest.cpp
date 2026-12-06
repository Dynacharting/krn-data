// ENC-1777: the light D-i check's derivation and matching (MboTradesCheck.hpp).

#include "krn/data/MboTradesCheck.hpp"

#include <gtest/gtest.h>

namespace {

namespace mt = krn::data::mbotrades;
using krn::Aggressor;
using krn::feed::MboRecord;
using krn::feed::RecordBookAction;
using krn::feed::RecordSide;

constexpr std::int64_t kPx = 180'120'000'000;   // 180.12 at 1e-9

MboRecord row(RecordBookAction a, std::uint64_t orderId, std::uint64_t size,
              Aggressor agg = Aggressor::Unknown, RecordSide side = RecordSide::None) {
  MboRecord m;
  m.tsEventNs = 1'000;
  m.providerSeq = 7;
  m.symbolId = 1;
  m.action = a;
  m.side = side;
  m.aggressor = agg;
  m.price = kPx;
  m.size = size;
  m.orderId = orderId;
  return m;
}

mt::Trade trade(std::int64_t ts, std::uint64_t size, Aggressor a = Aggressor::Buy,
                std::int64_t price = kPx) {
  mt::Trade t;
  t.tsNs = ts;
  t.price = price;
  t.size = size;
  t.aggressor = a;
  return t;
}

TEST(MboTradesCheck, TAndFOfOneExecutionAreOneTrade) {
  // The T (order id 0) and the F on the resting order 42, plus the resting
  // order's own Delete: one execution, so one trade.
  const std::vector<MboRecord> msg{
      row(RecordBookAction::Trade, 0, 100, Aggressor::Buy),
      row(RecordBookAction::Trade, 42, 100, Aggressor::Unknown, RecordSide::Ask),
      row(RecordBookAction::Delete, 42, 0, Aggressor::Unknown, RecordSide::Ask)};
  const auto t = mt::deriveFromMessage(msg, "NVDA");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_EQ(t[0].tsNs, 1'000);
  EXPECT_EQ(t[0].price, kPx);
  EXPECT_EQ(t[0].size, 100u);
  EXPECT_EQ(t[0].aggressor, Aggressor::Buy);
  EXPECT_TRUE(t[0].withRestingOrder);
}

TEST(MboTradesCheck, AMessageWithoutExecutionsDerivesNothing) {
  const std::vector<MboRecord> msg{
      row(RecordBookAction::Add, 5, 100, Aggressor::Unknown, RecordSide::Bid)};
  EXPECT_TRUE(mt::deriveFromMessage(msg, "NVDA").empty());
}

TEST(MboTradesCheck, ATradesRowIsOneTrade) {
  krn::feed::TradeRecord r;
  r.tsEventNs = 2'000;
  r.price = kPx;
  r.size = 3;
  r.aggressor = Aggressor::Sell;
  const auto t = mt::fromTradesRow(r, "NVDA");
  ASSERT_EQ(t.size(), 1u);
  EXPECT_EQ(t[0], trade(2'000, 3, Aggressor::Sell));
}

TEST(MboTradesCheck, ThreePassesAndTheResidue) {
  const std::vector<mt::Trade> mbo{
      trade(10, 1),                       // exact
      trade(20, 2, Aggressor::Buy),       // aggressor differs
      trade(30, 3),                       // near: table has it at 35
      trade(40, 4),                       // too far: table has it at 400
      trade(50, 5),                       // only MBO
  };
  const std::vector<mt::Trade> table{
      trade(10, 1), trade(20, 2, Aggressor::Sell), trade(35, 3),
      trade(60, 6),                       // only table
      trade(400, 4),
  };
  const auto d = mt::compare(mbo, table, /*toleranceNs=*/10);
  EXPECT_EQ(d.mboTrades, 5u);
  EXPECT_EQ(d.tableTrades, 5u);
  EXPECT_EQ(d.mboVolume, 15u);
  EXPECT_EQ(d.tableVolume, 16u);
  EXPECT_EQ(d.exact, 1u);
  EXPECT_EQ(d.aggressorOnly, 1u);
  EXPECT_EQ(d.near, 1u);
  EXPECT_EQ(d.nearMaxAbsDtNs, 5);
  ASSERT_EQ(d.onlyMbo.size(), 2u);
  EXPECT_EQ(d.onlyMbo[0].size, 4u);
  EXPECT_EQ(d.onlyMbo[1].size, 5u);
  ASSERT_EQ(d.onlyTable.size(), 2u);
  EXPECT_EQ(d.onlyTable[0].size, 6u);
  EXPECT_EQ(d.onlyTable[1].size, 4u);
}

TEST(MboTradesCheck, NearPicksTheNearestCandidate) {
  const std::vector<mt::Trade> mbo{trade(100, 1)};
  const std::vector<mt::Trade> table{trade(92, 1), trade(103, 1)};
  const auto d = mt::compare(mbo, table, 10);
  EXPECT_EQ(d.near, 1u);
  EXPECT_EQ(d.nearMaxAbsDtNs, 3);
  ASSERT_EQ(d.onlyTable.size(), 1u);
  EXPECT_EQ(d.onlyTable[0].tsNs, 92);
}

TEST(MboTradesCheck, MinuteBars) {
  constexpr std::int64_t kMin = 60'000'000'000LL;
  const std::vector<mt::Trade> a{trade(1, 1, Aggressor::Buy, 10), trade(2, 1, Aggressor::Buy, 30),
                                 trade(3, 1, Aggressor::Buy, 20), trade(kMin + 1, 2)};
  const auto bars = mt::minuteBars(a);
  ASSERT_EQ(bars.size(), 2u);
  const mt::Bar& b = bars.at(0);
  EXPECT_EQ(b.open, 10);
  EXPECT_EQ(b.high, 30);
  EXPECT_EQ(b.low, 10);
  EXPECT_EQ(b.close, 20);
  EXPECT_EQ(b.volume, 3u);
  EXPECT_EQ(b.count, 3u);

  // Same trades, the last two of minute 0 swapped: the close differs.
  const std::vector<mt::Trade> c{trade(1, 1, Aggressor::Buy, 10), trade(3, 1, Aggressor::Buy, 20),
                                 trade(2, 1, Aggressor::Buy, 30), trade(kMin + 1, 2),
                                 trade(2 * kMin, 1)};
  const auto d = mt::compare(a, c, 0);
  EXPECT_EQ(d.barsBoth, 2u);
  EXPECT_EQ(d.barsEqual, 1u);
  ASSERT_EQ(d.barsDiffering.size(), 1u);
  EXPECT_EQ(d.barsDiffering[0], 0);
  EXPECT_EQ(d.barsOnlyTable, 1u);
  EXPECT_EQ(d.barsOnlyMbo, 0u);
}

}  // namespace
