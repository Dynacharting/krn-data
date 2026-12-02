#include "ReplayTestSupport.hpp"
#include <gtest/gtest.h>
#include <iostream>
#include "krn/data/ReplaySource.hpp"
#include "krn/engine/EventComputerRegistry.hpp"
using namespace krn;
using namespace krn::data;
TEST(TmpDebug, Vwap) {
  for (int run = 0; run < 2; ++run) {
    SymbolTable syms, venues;
    replaytest::MemL1Store l1(syms, venues);
    std::vector<TickRecord> v;
    for (int i = 1; i <= 50; ++i) {
      TickRecord t; t.header.tsEventNs = i * 1'000'000'000LL; t.header.providerSeq = i;
      t.header.symbolId = syms.intern("AAA"); t.header.venueId = venues.intern("XNAS");
      t.price = (100 + i) * 1'000'000'000LL; t.size = 10; v.push_back(t);
    }
    l1.addTrades(v);
    ReplaySource src(ReplaySource::Options{});
    struct P final : INode { std::map<std::string,int>* m; std::string f;
      P(std::map<std::string,int>* m_, std::string f_) : m(m_), f(f_) {}
      void onValue(const StreamValue&) override { (*m)[f]++; } void shutdown() noexcept override {} };
    std::map<std::string,int> counts;
    for (std::string f : {"lastPrice", "vwap", "macd_line", "sma_5", "mean"})
      src.dispatcher().registerListener("AAA", f, std::make_shared<P>(&counts, f));
    auto st = src.replay(l1, Selection{{"AAA"}, TimeRange{0, 1'000'000'000'000LL}, RecordKind::Trade, {}});
    ASSERT_TRUE(st.ok()) << st.status().ToString();
    std::cerr << "run " << run << " factories=" << engine::EventComputerRegistry::factoryCount("tick");
    for (auto& [k, n] : counts) std::cerr << " " << k << "=" << n;
    std::cerr << "\n";
  }
}
