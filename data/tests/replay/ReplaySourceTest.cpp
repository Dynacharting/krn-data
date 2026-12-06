// ReplaySource (ENC-1773). Chart fill SPEC D-l, §2.4.
//
// The gate: an NVDA day of `trades`, read as canonical L1 batches, replayed
// twice through two separate engines, gives byte-identical captured output,
// and no plugin armed a timer. The data is the delivered NVDA trades job
// (KRN_DATA_NVDA_TRADES_JOB) and, for book_events, the retained MSFT sample;
// a missing file FAILS the case, never skips it.
#include "ReplayTestSupport.hpp"

#include <gtest/gtest.h>
#include <iostream>
#include <rapidjson/document.h>

#include <boost/asio/steady_timer.hpp>

#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <limits>
#include <memory>
#include <string>
#include <vector>

#include "krn/TreeBuilder.hpp"
#include "krn/data/ReplayCapture.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/data/Verdict.hpp"
#include "krn/engine/EventComputerRegistry.hpp"
#include "krn/market/MarketConnector.hpp"
#include "krn/nodes/Responder.hpp"

using namespace krn;
using namespace krn::data;
using krn::data::replaytest::MemL1Store;

namespace {

constexpr std::int64_t kDayNs = 86'400'000'000'000LL;
// 2026-10-27 00:00:00 UTC, the NVDA trades day IngestDbnJobTest decodes.
constexpr std::int64_t k1027 = 1'793'059'200'000'000'000LL;

// A scratch directory under TMPDIR, removed on destruction.
class Scratch {
public:
  Scratch() {
    static int n = 0;
    path_ = std::filesystem::temp_directory_path() /
            ("krn-replay-test-" + std::to_string(::getpid()) + "-" + std::to_string(n++));
    std::filesystem::create_directories(path_);
  }
  ~Scratch() {
    std::error_code ec;
    std::filesystem::remove_all(path_, ec);
  }
  std::string dir() const { return path_.string(); }

private:
  std::filesystem::path path_;
};

// The trees the gate runs: a raw field, two event-time windows, a sampled
// pulse, and two values the market plugin's tick computer derives (`macd_line` raw, so a
// duplicated computer shows, and `sma_5` windowed; without them the gate
// cannot see the plugin's own compute).
// Keep in step with tools/krn_replay_main.cpp.
std::vector<std::string> gateRequests(const std::string& sym, bool book) {
  std::vector<std::string> r = {
      R"({"key":1,"streamKey":")" + sym + R"(","field":"lastPrice"})",
      R"({"key":6,"streamKey":")" + sym + R"(","field":"macd_line"})",
      R"({"key":7,"streamKey":")" + sym +
          R"(","field":"sma_5","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})",
      R"({"key":2,"streamKey":")" + sym +
          R"(","field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})",
      R"({"key":3,"streamKey":")" + sym +
          R"(","field":"volume","pipeline":[{"type":"TumblingWindow","periodMs":300000},{"type":"VectorReducer","fn":"sum"}]})",
      R"({"key":4,"streamKey":")" + sym +
          R"(","field":"lastPrice","node":{"type":"BucketTime","ms":60000,"child":{"type":"AtomicAccessor","streamKey":")" +
          sym + R"(","field":"volume"}}})",
  };
  if (book) {
    r.push_back(R"({"key":5,"streamKey":")" + sym +
                R"(","field":"lastPrice","node":{"type":"BucketTime","ms":1000,"child":{"type":"AtomicAccessor","streamKey":")" +
                sym + R"(","field":"ob.best.bid.price"}}})");
  }
  return r;
}

struct RunResult {
  std::string   bytes;
  std::uint64_t values = 0;
  ReplayStats   stats;
  ReplaySource::IoWork io;
  std::int64_t  firstRawEventTimeNs = 0;
};

// One fresh engine: build the trees, replay, capture at the Responder.
bool gReviewHook = false; std::size_t gReviewHookCalls = 0;
RunResult runOnce(const IL1Store& l1, const Selection& sel, bool book) {
  RunResult out;
  ReplayCapture cap;
  ReplayCapture raw;   // key 1 alone, to check the event time stamp
  ReplaySource src(ReplaySource::Options{});
  std::size_t hookCalls = 0;
  if (gReviewHook) src.setBeforeMessage([&](std::int64_t) { ++hookCalls; });
  std::vector<tree::BuiltChain> chains;
  for (const auto& json : gateRequests(sel.symbols.front(), book)) {
    rapidjson::Document d;
    d.Parse(json.c_str());
    EXPECT_FALSE(d.HasParseError()) << json;
    const int key = d["key"].GetInt();
    auto send = cap.sendFn();
    auto rawSend = raw.sendFn();
    auto responder = std::make_shared<nodes::Responder>(
        [send, rawSend, key](const server::RequestKey& k, const StreamValue& sv) {
          send(k, sv);
          if (key == 1) rawSend(k, sv);
        },
        server::RequestKey{key});
    chains.push_back(tree::buildForRequest(d, src.deps(), responder));
  }
  auto st = src.replay(l1, sel);
  EXPECT_TRUE(st.ok()) << st.status().ToString();
  if (st.ok()) out.stats = *st;
  out.io = src.pendingIoWork();
  gReviewHookCalls = hookCalls;
  for (auto& c : chains) {
    for (auto& n : c.keepAlive) if (n) n->shutdown();
    if (c.head) c.head->shutdown();
  }
  out.bytes  = cap.bytes();
  out.values = cap.values();
  const std::string rb = raw.bytes();
  // Layout: 'i', int64 key, u64 len + symbol, int64 bucket, int64 eventTime.
  if (rb.size() > 1 + 8 + 8) {
    std::uint64_t len = 0;
    std::memcpy(&len, rb.data() + 9, 8);
    std::memcpy(&out.firstRawEventTimeNs, rb.data() + 9 + 8 + len + 8, 8);
  }
  return out;
}

TickRecord trade(SymbolTable& syms, SymbolTable& venues, const std::string& sym,
                 std::int64_t ts, std::uint64_t seq, std::int64_t px, std::uint64_t sz) {
  TickRecord t;
  t.header.tsEventNs   = ts;
  t.header.tsRecvNs    = ts;
  t.header.providerSeq = seq;
  t.header.symbolId    = syms.intern(sym);
  t.header.venueId     = venues.intern("XNAS");
  t.kind  = RecordKind::Trade;
  t.price = px;
  t.size  = sz;
  return t;
}

}  // namespace

// ---------------------------------------------------------------------------
// The acceptance gate
// ---------------------------------------------------------------------------

TEST(ReplaySource, AnNvdaTradesDayReplayedTwiceIsByteIdentical) {
  const std::string zst =
      std::string(KRN_DATA_NVDA_TRADES_JOB) + "/xnas-itch-20261027.trades.dbn.zst";
  ASSERT_TRUE(std::filesystem::exists(zst))
      << zst << " is missing. Point -DKRN_DATA_NVDA_TRADES_JOB=<dir> at the delivered "
                "NVDA trades job (ENC-1640); this case fails rather than skips.";
  SymbolTable syms, venues;
  Scratch scratch;
  auto dec = replaytest::decodeDbnZst(zst, scratch.dir(), syms, venues);
  ASSERT_TRUE(dec.ok()) << dec.status().ToString();
  ASSERT_GT(dec->trades.size(), 10'000u) << "a real trading day";
  const std::size_t n = dec->trades.size();

  MemL1Store l1(syms, venues);
  l1.addTrades(std::move(dec->trades));
  Selection sel;
  sel.symbols = {"NVDA"};
  sel.range   = TimeRange{k1027, k1027 + kDayNs};
  sel.kind    = RecordKind::Trade;

  const RunResult a = runOnce(l1, sel, /*book=*/false);
  const RunResult b = runOnce(l1, sel, /*book=*/false);

  EXPECT_EQ(a.stats.rows, n) << "every row of the day reached the adapter";
  EXPECT_GT(a.stats.batches, 1u) << "read as many canonical batches, not one";
  EXPECT_EQ(a.stats.adapter.trades, n) << "one trade tick per trades row";
  EXPECT_EQ(a.stats.adapter.unknownSymbol, 0u);
  EXPECT_GT(a.values, n) << "the trees emitted (raw lastPrice alone gives one per row)";
  EXPECT_FALSE(a.bytes.empty());
  EXPECT_EQ(a.values, b.values);
  EXPECT_TRUE(a.bytes == b.bytes) << "two replays of one day differ (" << a.bytes.size()
                                  << " vs " << b.bytes.size() << " bytes)";
  EXPECT_EQ(a.firstRawEventTimeNs, a.stats.firstTsEventNs)
      << "a value carries its row's ts_event (ENC-1760)";
  EXPECT_GE(a.stats.firstTsEventNs, k1027);
  EXPECT_FALSE(a.io.any()) << "a plugin armed a timer or posted work: handlersRun="
                           << a.io.handlersRun << " pending=" << a.io.pending;
  EXPECT_FALSE(b.io.any());
}

TEST(ReplaySource, TheMsftSampleBookEventsReplayedTwiceIsByteIdentical) {
  const std::string dbn = std::string(KRN_DATA_SAMPLE_DIR) + "/xnas-itch-20220610.mbo.dbn";
  ASSERT_TRUE(std::filesystem::exists(dbn))
      << dbn << " is missing (ENC-1506's retained sample); this case fails rather than skips.";
  SymbolTable syms, venues;
  auto dec = replaytest::decodeDbnFile(dbn, syms, venues);
  ASSERT_TRUE(dec.ok()) << dec.status().ToString();
  ASSERT_FALSE(dec->book.empty());
  const std::size_t n = dec->book.size();

  MemL1Store l1(syms, venues);
  l1.batchRows = 97;   // many batches, cut mid-message
  l1.addBook(std::move(dec->book));
  Selection sel;
  sel.symbols = {"MSFT"};
  sel.range   = TimeRange{0, std::numeric_limits<std::int64_t>::max()};
  sel.kind    = RecordKind::BookEvent;

  const RunResult a = runOnce(l1, sel, /*book=*/true);
  const RunResult b = runOnce(l1, sel, /*book=*/true);
  EXPECT_EQ(a.stats.rows, n);
  EXPECT_EQ(a.stats.adapter.mboRecords, n);
  EXPECT_GT(a.stats.adapter.trades, 0u) << "executions became trade ticks";
  EXPECT_GT(a.stats.adapter.pairedFills, 0u) << "T+F pairs folded (ENC-1768)";
  EXPECT_GT(a.values, 0u);
  EXPECT_TRUE(a.bytes == b.bytes);
  EXPECT_FALSE(a.io.any());
  EXPECT_FALSE(b.io.any());

  // The store returns a message's rows in any order (ClickHouse sort-key
  // ties); the replay must not care. Two different permutations of every
  // tied group, against the unpermuted run.
  for (std::uint32_t seed : {1u, 7u}) {
    l1.shuffleTiesSeed = seed;
    const RunResult s = runOnce(l1, sel, /*book=*/true);
    EXPECT_EQ(s.stats.rows, n);
    EXPECT_TRUE(s.bytes == a.bytes) << "tie permutation " << seed << " changed the output";
  }
}

// Order-sensitive ties: several `trades` rows of one (ts_event, provider_seq)
// tick `lastPrice` in the order they reach the adapter. Whatever order the
// store returns them in, the engine sees one order.
TEST(ReplaySource, TiedRowsReachTheEngineInOneOrderWhateverTheStoreReturns) {
  std::vector<std::vector<double>> seen;
  for (std::uint32_t seed : {0u, 1u, 2u, 3u, 4u, 5u}) {
    SymbolTable syms, venues;
    MemL1Store l1(syms, venues);
    l1.shuffleTiesSeed = seed;
    std::vector<TickRecord> v;
    for (int i = 0; i < 6; ++i) {   // six prints in one message
      v.push_back(trade(syms, venues, "AAA", 1000, 77, (100 + i) * 1'000'000'000LL,
                        static_cast<std::uint64_t>(10 + i)));
    }
    v.push_back(trade(syms, venues, "AAA", 2000, 78, 200'000'000'000LL, 1));
    l1.addTrades(v);
    ReplaySource src(ReplaySource::Options{});
    struct Prices final : INode {
      std::vector<double> px;
      void onValue(const StreamValue& sv) override { px.push_back(std::get<double>(sv.value)); }
      void shutdown() noexcept override {}
    };
    auto p = std::make_shared<Prices>();
    src.dispatcher().registerListener("AAA", "lastPrice", p);
    auto st = src.replay(l1, Selection{{"AAA"}, TimeRange{0, 10'000}, RecordKind::Trade, {}});
    ASSERT_TRUE(st.ok()) << st.status().ToString();
    ASSERT_EQ(p->px.size(), 7u);
    EXPECT_EQ(p->px.back(), 200.0) << "the later message still comes last";
    seen.push_back(p->px);
  }
  for (std::size_t i = 1; i < seen.size(); ++i) {
    EXPECT_EQ(seen[i], seen[0]) << "store tie order " << i << " changed the engine's order";
  }
}

// The gate discriminates: one row of one message changed by one price unit
// (1e-9) changes the captured bytes. Without this, "identical" could mean
// "insensitive".
TEST(ReplaySource, OneChangedRowChangesTheCapturedBytes) {
  const std::string dbn = std::string(KRN_DATA_SAMPLE_DIR) + "/xnas-itch-20220610.mbo.dbn";
  ASSERT_TRUE(std::filesystem::exists(dbn)) << dbn << " is missing; fails rather than skips.";
  Selection sel{{"MSFT"}, TimeRange{0, std::numeric_limits<std::int64_t>::max()},
                RecordKind::BookEvent, {}};
  std::string base;
  for (int variant = 0; variant < 2; ++variant) {
    SymbolTable syms, venues;
    auto dec = replaytest::decodeDbnFile(dbn, syms, venues);
    ASSERT_TRUE(dec.ok()) << dec.status().ToString();
    if (variant == 1) {
      bool changed = false;
      for (auto& r : dec->book) {
        if (r.action == BookAction::Trade && r.orderId == 0 && r.price != kNoPrice) {
          r.price += 1;   // one aggressor (T) row, one unit
          changed = true;
          break;
        }
      }
      ASSERT_TRUE(changed) << "the sample has a T row to change";
    }
    MemL1Store l1(syms, venues);
    l1.addBook(std::move(dec->book));
    const RunResult r = runOnce(l1, sel, /*book=*/true);
    ASSERT_GT(r.values, 0u);
    if (variant == 0) {
      base = r.bytes;
    } else {
      EXPECT_FALSE(r.bytes == base) << "a changed row left the capture unchanged";
    }
  }
}

// Parked config keys reach the plugin, as in krn_host (load -> registerWith
// -> dispatchPendingKeys). A field map whose price alias matches nothing
// silences the market computer's TA values while the raw field still flows.
TEST(ReplaySource, ConfigKeysReachThePluginAsInLive) {
  Scratch scratch;
  const std::string ini = scratch.dir() + "/replay.conf";
  {
    std::ofstream f(ini);
    f << "market.source.priceFields=noSuchField\n";
  }
  auto countsWith = [&](bool useIni) {
    SymbolTable syms, venues;
    MemL1Store l1(syms, venues);
    std::vector<TickRecord> v;
    for (int i = 1; i <= 60; ++i) {
      v.push_back(trade(syms, venues, "AAA", i * 1'000'000'000LL, static_cast<std::uint64_t>(i),
                        (100 + i) * 1'000'000'000LL, 10));
    }
    l1.addTrades(v);
    ReplaySource::Options o;
    if (useIni) {
      EXPECT_TRUE(o.engine.loadFromFile(ini));
    }
    ReplaySource src(std::move(o));
    struct Count final : INode {
      int n = 0;
      void onValue(const StreamValue&) override { ++n; }
      void shutdown() noexcept override {}
    };
    auto macd = std::make_shared<Count>();
    auto last = std::make_shared<Count>();
    src.dispatcher().registerListener("AAA", "macd_line", macd);
    src.dispatcher().registerListener("AAA", "lastPrice", last);
    auto st = src.replay(l1, Selection{{"AAA"}, TimeRange{0, 1'000'000'000'000LL},
                                       RecordKind::Trade, {}});
    EXPECT_TRUE(st.ok()) << st.status().ToString();
    return std::make_pair(macd->n, last->n);
  };
  const auto def = countsWith(false);
  const auto cfg = countsWith(true);
  EXPECT_GT(def.first, 0) << "default field map: the computer derives macd_line";
  EXPECT_EQ(def.second, 60);
  EXPECT_EQ(cfg.first, 0) << "market.source.priceFields was not dispatched to the plugin";
  EXPECT_EQ(cfg.second, 60) << "the raw field still flows";
}

// ---------------------------------------------------------------------------
// The no-timer assertion has teeth
// ---------------------------------------------------------------------------

TEST(ReplaySource, PendingIoWorkSeesAnArmedTimer) {
  ReplaySource src(ReplaySource::Options{});
  EXPECT_FALSE(src.pendingIoWork().any()) << "registerWith alone arms nothing";
  boost::asio::steady_timer t(src.io());
  t.expires_at(boost::asio::steady_timer::time_point::max());   // no clock read
  t.async_wait([](const boost::system::error_code&) {});
  const auto w = src.pendingIoWork();
  EXPECT_TRUE(w.pending) << "an armed timer is outstanding work";
  t.cancel();
  src.pendingIoWork();   // runs the cancelled handler
  EXPECT_FALSE(src.pendingIoWork().any());
}

TEST(ReplaySource, RegisterWithRanOnTheMarketPlugin) {
  ReplaySource src(ReplaySource::Options{});
  ASSERT_NE(src.market().orderBooks(), nullptr) << "registerWith ran";
  ASSERT_NE(src.market().flow(), nullptr);
}

// ---------------------------------------------------------------------------
// Process-wide registries: one engine at a time, fresh each time
// ---------------------------------------------------------------------------

TEST(ReplaySource, ASecondLiveEngineIsRefused) {
  auto a = std::make_unique<ReplaySource>(ReplaySource::Options{});
  EXPECT_THROW(ReplaySource{ReplaySource::Options{}}, std::logic_error);
  a.reset();
  EXPECT_NO_THROW(ReplaySource{ReplaySource::Options{}});
}

TEST(ReplaySource, EachEngineHasExactlyOneTickComputerFactory) {
  for (int i = 0; i < 3; ++i) {
    ReplaySource src(ReplaySource::Options{});
    EXPECT_EQ(engine::EventComputerRegistry::factoryCount("tick"), 1u)
        << "engine " << i << ": a second factory would double every computed value";
  }
}

// ---------------------------------------------------------------------------
// Order, refusals
// ---------------------------------------------------------------------------

TEST(ReplaySource, TwoSymbolsAreMergedInEventTimeOrder) {
  SymbolTable syms, venues;
  MemL1Store l1(syms, venues);
  l1.batchRows = 2;
  // AAA at 1,3,5 and BBB at 2,3,4; at ts 3 the tie goes by provider_seq.
  l1.addTrades({trade(syms, venues, "AAA", 1, 10, 1'000'000'000, 1),
                trade(syms, venues, "AAA", 3, 31, 2'000'000'000, 1),
                trade(syms, venues, "AAA", 5, 50, 3'000'000'000, 1),
                trade(syms, venues, "BBB", 2, 20, 4'000'000'000, 1),
                trade(syms, venues, "BBB", 3, 30, 5'000'000'000, 1),
                trade(syms, venues, "BBB", 4, 40, 6'000'000'000, 1)});
  ReplaySource src(ReplaySource::Options{});
  std::vector<std::int64_t> seen;
  struct Probe final : INode {
    std::vector<std::int64_t>* out;
    explicit Probe(std::vector<std::int64_t>* o) : out(o) {}
    void onValue(const StreamValue& sv) override { out->push_back(sv.eventTimeNs); }
    void shutdown() noexcept override {}
  };
  auto pa = std::make_shared<Probe>(&seen);
  auto pb = std::make_shared<Probe>(&seen);
  src.dispatcher().registerListener("AAA", "lastPrice", pa);
  src.dispatcher().registerListener("BBB", "lastPrice", pb);
  Selection sel;
  sel.symbols = {"BBB", "AAA"};
  sel.range   = TimeRange{0, 100};
  sel.kind    = RecordKind::Trade;
  auto st = src.replay(l1, sel);
  ASSERT_TRUE(st.ok()) << st.status().ToString();
  EXPECT_EQ(st->rows, 6u);
  EXPECT_EQ(l1.selects, 2u) << "one select per symbol";
  EXPECT_EQ(seen, (std::vector<std::int64_t>{1, 2, 3, 3, 4, 5}));
}

TEST(ReplaySource, AStoreOutOfOrderIsAFinding) {
  SymbolTable syms, venues;
  MemL1Store l1(syms, venues);
  l1.keepOrder = true;
  l1.addTrades({trade(syms, venues, "AAA", 5, 1, 1'000'000'000, 1),
                trade(syms, venues, "AAA", 4, 2, 1'000'000'000, 1)});
  ReplaySource src(ReplaySource::Options{});
  Selection sel{{"AAA"}, TimeRange{0, 100}, RecordKind::Trade, {}};
  auto st = src.replay(l1, sel);
  ASSERT_FALSE(st.ok());
  EXPECT_TRUE(isFinding(st.status())) << st.status().ToString();
}

TEST(ReplaySource, AnIncompleteSymbolRefusesBeforeAnyRowReachesTheEngine) {
  SymbolTable syms, venues;
  MemL1Store l1(syms, venues);
  l1.addTrades({trade(syms, venues, "AAA", 1, 1, 1'000'000'000, 1),
                trade(syms, venues, "BBB", 2, 2, 1'000'000'000, 1)});
  l1.incomplete.insert("BBB");
  ReplaySource src(ReplaySource::Options{});
  Selection sel{{"AAA", "BBB"}, TimeRange{0, 100}, RecordKind::Trade, {}};
  auto st = src.replay(l1, sel);
  ASSERT_FALSE(st.ok());
  EXPECT_TRUE(isFinding(st.status())) << st.status().ToString();
  EXPECT_EQ(src.market().orderBooks() != nullptr, true);
  // Nothing was applied: the adapter saw no record.
  Selection ok{{"AAA"}, TimeRange{0, 100}, RecordKind::Trade, {}};
  auto st2 = src.replay(l1, ok);
  ASSERT_TRUE(st2.ok());
  EXPECT_EQ(st2->adapter.tradeRecords, 1u) << "only the second replay's one row";
}

TEST(ReplaySource, BothTablesInOneEngineAreRefused) {
  SymbolTable syms, venues;
  MemL1Store l1(syms, venues);
  l1.addTrades({trade(syms, venues, "AAA", 1, 1, 1'000'000'000, 1)});
  ReplaySource src(ReplaySource::Options{});
  ASSERT_TRUE(src.replay(l1, Selection{{"AAA"}, TimeRange{0, 100}, RecordKind::Trade, {}}).ok());
  auto st = src.replay(l1, Selection{{"AAA"}, TimeRange{0, 100}, RecordKind::BookEvent, {}});
  ASSERT_FALSE(st.ok());
  EXPECT_TRUE(st.status().IsInvalid()) << st.status().ToString();
}

TEST(ReplaySource, MalformedSelectionsAreRefused) {
  SymbolTable syms, venues;
  MemL1Store l1(syms, venues);
  ReplaySource src(ReplaySource::Options{});
  EXPECT_TRUE(src.replay(l1, Selection{{}, TimeRange{0, 1}, RecordKind::Trade, {}})
                  .status().IsInvalid());
  EXPECT_TRUE(src.replay(l1, Selection{{"A"}, TimeRange{0, 1}, RecordKind::Quote, {}})
                  .status().IsInvalid());
  EXPECT_TRUE(src.replay(l1, Selection{{"A"}, TimeRange{0, 1}, RecordKind::Trade, {"price"}})
                  .status().IsInvalid());
  EXPECT_TRUE(src.replay(l1, Selection{{"A", "A"}, TimeRange{0, 1}, RecordKind::Trade, {}})
                  .status().IsInvalid());
  EXPECT_EQ(l1.selects, 0u) << "refused before anything was read";
}

// ---------------------------------------------------------------------------
// The field-for-field copies into the adapter's mirrors
// ---------------------------------------------------------------------------

TEST(ReplaySource, BookRecordCopiesEveryFieldTheAdapterReads) {
  BookRecord r;
  r.header.tsEventNs = 123; r.header.providerSeq = 456; r.header.symbolId = 7;
  r.action = BookAction::Update; r.side = data::Side::Ask; r.aggressor = data::Aggressor::Sell;
  r.price = 1'500'000'000; r.size = 9; r.orderId = 11; r.priority = 12; r.epoch = 13;
  const auto m = toMboRecord(r);
  EXPECT_EQ(m.tsEventNs, 123); EXPECT_EQ(m.providerSeq, 456u); EXPECT_EQ(m.symbolId, 7u);
  EXPECT_EQ(m.action, feed::RecordBookAction::Update);
  EXPECT_EQ(m.side, feed::RecordSide::Ask);
  EXPECT_EQ(m.aggressor, krn::Aggressor::Sell);
  EXPECT_EQ(m.price, 1'500'000'000); EXPECT_EQ(m.size, 9u); EXPECT_EQ(m.orderId, 11u);
  EXPECT_EQ(m.priority, 12u); EXPECT_EQ(m.epoch, 13u);
  r.price = kNoPrice; r.side = data::Side::None; r.action = BookAction::Clear;
  const auto m2 = toMboRecord(r);
  EXPECT_EQ(m2.price, feed::kRecordNoPrice);
  EXPECT_EQ(m2.side, feed::RecordSide::None);
  EXPECT_EQ(m2.action, feed::RecordBookAction::Clear);
}

TEST(ReplaySource, TickRecordCopiesEveryFieldTheAdapterReads) {
  TickRecord r;
  r.header.tsEventNs = 5; r.header.providerSeq = 6; r.header.symbolId = 3;
  r.price = 2'000'000'000; r.size = 4; r.aggressor = data::Aggressor::Buy;
  const auto t = toTradeRecord(r);
  EXPECT_EQ(t.tsEventNs, 5); EXPECT_EQ(t.providerSeq, 6u); EXPECT_EQ(t.symbolId, 3u);
  EXPECT_EQ(t.price, 2'000'000'000); EXPECT_EQ(t.size, 4u);
  EXPECT_EQ(t.aggressor, krn::Aggressor::Buy);
}

TEST(ReplaySource, ReviewHookChangesNothingOnMbo) {
  const std::string dbn = std::string(KRN_DATA_SAMPLE_DIR) + "/xnas-itch-20220610.mbo.dbn";
  SymbolTable syms, venues;
  auto dec = replaytest::decodeDbnFile(dbn, syms, venues);
  ASSERT_TRUE(dec.ok());
  MemL1Store l1(syms, venues);
  l1.batchRows = 97;
  l1.addBook(std::move(dec->book));
  Selection sel;
  sel.symbols = {"MSFT"};
  sel.range   = TimeRange{0, std::numeric_limits<std::int64_t>::max()};
  sel.kind    = RecordKind::BookEvent;
  gReviewHook = false;
  const RunResult a = runOnce(l1, sel, true);
  gReviewHook = true;
  const RunResult b = runOnce(l1, sel, true);
  l1.shuffleTiesSeed = 7;
  const RunResult c = runOnce(l1, sel, true);
  gReviewHook = false;
  EXPECT_TRUE(a.bytes == b.bytes);
  EXPECT_TRUE(a.bytes == c.bytes);
  EXPECT_EQ(a.stats.adapter.frames, b.stats.adapter.frames);
  EXPECT_EQ(a.stats.adapter.trades, b.stats.adapter.trades);
  EXPECT_EQ(a.stats.adapter.pairedFills, b.stats.adapter.pairedFills);
  EXPECT_EQ(a.stats.rows, b.stats.rows);
  std::cout << "rows=" << a.stats.rows << " frames=" << a.stats.adapter.frames << " hookCalls=" << gReviewHookCalls << " values=" << a.values << "\n";
}
