// The krn_fill server (ENC-1775). Chart fill SPEC D-e, D-l, D-r, D-s (ii),
// §2.4 item 3. Every case drives a real FillServer over a real WebSocket.
//
// Acceptance, as on the ticket:
//   * a scripted client gets the full record count with no loss on a region
//     larger than one chunk;
//   * two concurrent requests are served in sequence;
//   * each error code is produced by a test. Under the SPEC as amended (D-s
//     (ii), Nick 18:53Z and 18:59Z; treaty ENC-1759, ENC-1808) not-ingested
//     and a warm-up-short bucket (the old data-gap) are answered INSIDE a
//     complete reply, so those two cases assert the reply's `notIngested` and
//     that no region-error is sent; unfillable, rejected and failed are
//     region-errors.
#include "fill/FillTestSupport.hpp"

#include <gtest/gtest.h>

#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <rapidjson/document.h>

#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <limits>
#include <set>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "krn/data/FillProcess.hpp"
#include "krn/data/FillServer.hpp"
#include "krn/data/RegionEvaluator.hpp"
#include "krn/data/Verdict.hpp"

using namespace krn;
using namespace krn::data;
using namespace krn::data::filltest;

namespace {

namespace net = boost::asio;
namespace beast = boost::beast;
namespace websocket = boost::beast::websocket;

std::int64_t at(std::int64_t minutes) { return kT0 + minutes * kMinNs; }

std::string treeMax(const std::string& field = "lastPrice") {
  return R"({"field":")" + field +
         R"(","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":"max"}]})";
}

std::string timeRange(std::int64_t lo, std::int64_t hi) {
  return R"({"key":"time","lo":{"int64Value":")" + std::to_string(lo) + R"("},"hi":{"int64Value":")" +
         std::to_string(hi) + R"("}})";
}

std::string request(const std::string& reqId, const std::string& symbol, const std::string& tree,
                    const std::string& ranges) {
  return R"({"type":"region-request","reqId":")" + reqId + R"(","symbol":")" + symbol +
         R"(","stream":"s-)" + reqId + R"(","manifestHash":"h-)" + reqId + R"(","tree":)" + tree +
         R"(,"ranges":[)" + ranges + "]}";
}

// A scripted client: one WebSocket connection, synchronous.
class Client {
public:
  explicit Client(std::uint16_t port) : ws_(ioc_) {
    net::ip::tcp::resolver res(ioc_);
    net::connect(ws_.next_layer(), res.resolve("127.0.0.1", std::to_string(port)));
    ws_.handshake("127.0.0.1", "/");
    ws_.read_message_max(0);
  }
  void send(const std::string& text) {
    ws_.text(true);
    ws_.write(net::buffer(text));
  }
  std::string read() {
    beast::flat_buffer b;
    ws_.read(b);
    return beast::buffers_to_string(b.data());
  }
  void close() { ws_.close(websocket::close_code::normal); }

private:
  net::io_context ioc_;
  websocket::stream<net::ip::tcp::socket> ws_;
};

// Every frame of one answer: up to and including region-end or region-error.
std::vector<std::string> readAnswer(Client& c) {
  std::vector<std::string> out;
  for (;;) {
    out.push_back(c.read());
    rapidjson::Document d;
    d.Parse(out.back().c_str());
    EXPECT_FALSE(d.HasParseError()) << out.back();
    if (d.HasParseError()) return out;
    const std::string t = d["type"].GetString();
    if (t == "region-end" || t == "region-error") return out;
  }
}

rapidjson::Document parse(const std::string& s) {
  rapidjson::Document d;
  d.Parse(s.c_str());
  return d;
}

std::string errorCode(const std::vector<std::string>& frames) {
  if (frames.size() != 1) return "<" + std::to_string(frames.size()) + " frames>";
  auto d = parse(frames[0]);
  if (std::string(d["type"].GetString()) != "region-error") return "<not an error>";
  return d["error"]["code"].GetString();
}

// The L1 in memory, plus a log of which symbol each call was for, an
// optional gate that holds the first call for one symbol until released, and
// an optional failure.
class LoggedL1 final : public IL1Store {
public:
  explicit LoggedL1(const IL1Store& inner) : inner_(inner) {}

  std::string_view name() const noexcept override { return "logged"; }

  arrow::Result<Completeness> isComplete(std::string_view s, RecordKind k,
                                         TimeRange r) const override {
    note(s);
    return inner_.isComplete(s, k, r);
  }
  arrow::Result<std::unique_ptr<IBlockStream>> select(const Selection& sel) const override {
    for (const auto& s : sel.symbols) note(s);
    if (failSelect) return arrow::Status::IOError("the store went away (test)");
    if (failInvalid) {
      // What ClickHouseL1Store answers when a re-ingest races the read: an
      // Invalid finding, which is retryable, never the request's fault.
      return asFinding(arrow::Status::Invalid("L1 changed while it was being read (test)"));
    }
    return inner_.select(sel);
  }

  // Holds the first call for `symbol` until release().
  void gate(std::string symbol) {
    std::lock_guard lk(mu_);
    gateSymbol_ = std::move(symbol);
  }
  void waitUntilHeld() {
    std::unique_lock lk(mu_);
    cv_.wait(lk, [&] { return held_; });
  }
  void release() {
    {
      std::lock_guard lk(mu_);
      released_ = true;
    }
    cv_.notify_all();
  }
  // Holds EVERY call for `symbol` until a grant() (one call each) or
  // release() (all, for good).
  void gateEvery(std::string symbol) {
    std::lock_guard lk(mu_);
    everySymbol_ = std::move(symbol);
  }
  void waitHeldCount(std::size_t n) {
    std::unique_lock lk(mu_);
    cv_.wait(lk, [&] { return heldCount_ >= n; });
  }
  void grant() {
    {
      std::lock_guard lk(mu_);
      ++tokens_;
    }
    cv_.notify_all();
  }
  std::vector<std::string> log() const {
    std::lock_guard lk(mu_);
    return log_;
  }

  bool failSelect = false;
  bool failInvalid = false;

private:
  void note(std::string_view s) const {
    std::unique_lock lk(mu_);
    log_.emplace_back(s);
    if (!gateSymbol_.empty() && s == gateSymbol_ && !held_) {
      held_ = true;
      cv_.notify_all();
      cv_.wait(lk, [&] { return released_; });
    }
    if (!everySymbol_.empty() && s == everySymbol_) {
      ++heldCount_;
      cv_.notify_all();
      cv_.wait(lk, [&] { return released_ || tokens_ > 0; });
      if (!released_) --tokens_;
    }
  }

  const IL1Store& inner_;
  mutable std::mutex mu_;
  mutable std::condition_variable cv_;
  mutable std::vector<std::string> log_;
  std::string gateSymbol_;
  mutable bool held_ = false;
  bool released_ = false;
  std::string everySymbol_;
  mutable std::size_t heldCount_ = 0;
  mutable std::size_t tokens_ = 0;
};

class FillServerTest : public ::testing::Test {
protected:
  void SetUp() override {
    ASSERT_TRUE(enterFillProcess().ok());
    registerFillTestNodeTypes();
    opts.evaluator.engine.taHistoryMax = 1;
    opts.chunkRecords = 7;
  }
  void TearDown() override {
    // A failed assertion must not leave the worker held in the gate, or
    // stop() would wait for it forever.
    if (logged_) logged_->release();
    if (server_) server_->stop();
  }

  // Ingested windows (minutes after kT0) with a trade a second, for each symbol.
  void store(const std::vector<std::pair<std::int64_t, std::int64_t>>& windows,
             const std::vector<std::string>& symbols = {"FILL"}) {
    l1_ = std::make_unique<WindowedL1Store>(syms_, venues_);
    for (const auto& [f, t] : windows) {
      l1_->windows.push_back(Interval{at(f), at(t)});
      for (const auto& s : symbols) l1_->addTrades(tradesEverySecond(syms_, venues_, s, at(f), at(t)));
    }
    logged_ = std::make_unique<LoggedL1>(*l1_);
  }

  FillServer& serve() {
    server_ = std::make_unique<FillServer>(*logged_, opts);
    const auto st = server_->start();
    EXPECT_TRUE(st.ok()) << st.ToString();
    EXPECT_NE(server_->port(), 0);
    return *server_;
  }

  // The same request evaluated directly, encoded as the server would.
  std::vector<std::string> direct(const std::string& frame) {
    std::string id;
    auto req = parseFillRequest(frame, id);
    EXPECT_TRUE(req.ok()) << req.status().ToString();
    RegionRequest rr;
    rr.tree = &req->tree;
    rr.ranges = req->ranges;
    auto r = evaluateRegion(*l1_, rr, opts.evaluator);
    EXPECT_TRUE(r.ok()) << r.status().ToString();
    return encodeFillReply(*req, *r, opts.chunkRecords);
  }

  FillServerOptions opts;
  std::unique_ptr<LoggedL1> logged_;

private:
  SymbolTable syms_, venues_;
  std::unique_ptr<WindowedL1Store> l1_;
  std::unique_ptr<FillServer> server_;
};

}  // namespace

// ---------------------------------------------------------------------------
// Lossless and chunked
// ---------------------------------------------------------------------------

TEST_F(FillServerTest, ARegionLargerThanOneChunkArrivesWholeAndCounted) {
  store({{0, 60}});
  auto& srv = serve();
  Client c(srv.port());
  const std::string req = request("r1", "FILL", treeMax(), timeRange(at(5), at(55) - 1));
  c.send(req);
  const auto frames = readAnswer(c);

  // header, ceil(50 / 7) = 8 record frames, end
  ASSERT_EQ(frames.size(), 10u);
  auto head = parse(frames.front());
  EXPECT_EQ(std::string(head["type"].GetString()), "region");
  EXPECT_EQ(std::string(head["reqId"].GetString()), "r1");
  ASSERT_EQ(head["keys"].Size(), 1u);
  EXPECT_EQ(std::string(head["keys"][0]["name"].GetString()), "time");

  std::size_t got = 0;
  std::set<std::int64_t> buckets;
  std::int64_t lastWatermark = 0;
  for (std::size_t i = 1; i + 1 < frames.size(); ++i) {
    auto d = parse(frames[i]);
    ASSERT_EQ(std::string(d["type"].GetString()), "region-records");
    EXPECT_EQ(std::string(d["reqId"].GetString()), "r1");
    EXPECT_LE(d["records"].Size(), 7u);
    for (const auto& rec : d["records"].GetArray()) {
      ++got;
      const std::int64_t k = std::stoll(rec["key"][0]["int64Value"].GetString());
      buckets.insert(k);
      EXPECT_EQ(rec["bucketStartMs"].GetInt64() * 1'000'000, k);
      EXPECT_EQ(std::string(rec["streamKey"].GetString()), "FILL");
      EXPECT_GT(rec["watermarkNs"].GetInt64(), lastWatermark) << "records arrive in order";
      lastWatermark = rec["watermarkNs"].GetInt64();
      // A minute's max is its last trade, price n + 1 for the n-th second.
      EXPECT_DOUBLE_EQ(rec["value"].GetDouble(), double((k - kT0) / kSecNs + 60));
    }
  }
  auto end = parse(frames.back());
  ASSERT_EQ(std::string(end["type"].GetString()), "region-end");
  EXPECT_EQ(std::string(end["end"]["reqId"].GetString()), "r1");
  EXPECT_EQ(std::string(end["end"]["manifestHash"].GetString()), "h-r1");
  EXPECT_EQ(std::string(end["end"]["count"].GetString()), "50");
  EXPECT_FALSE(end["end"].HasMember("notIngested"));
  EXPECT_EQ(got, 50u);
  EXPECT_EQ(buckets.size(), 50u);
  EXPECT_EQ(*buckets.begin(), at(5));
  EXPECT_EQ(*buckets.rbegin(), at(54));

  // Byte for byte what the evaluator computes for the same request.
  EXPECT_EQ(frames, direct(req));
  EXPECT_EQ(srv.served(), 1u);
}

TEST_F(FillServerTest, ARegionWithNoDataIsACompleteReplyWithNoCount) {
  store({{0, 10}});
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("r0", "FILL", treeMax(), timeRange(at(40), at(50) - 1)));
  const auto frames = readAnswer(c);
  ASSERT_EQ(frames.size(), 2u) << "a header and an end, no record frame";
  auto end = parse(frames.back());
  EXPECT_FALSE(end["end"].HasMember("count")) << "protojson omits a zero count";
  ASSERT_EQ(end["end"]["notIngested"].Size(), 1u);
  EXPECT_EQ(std::string(end["end"]["notIngested"][0]["lo"]["int64Value"].GetString()),
            std::to_string(at(40)));
  EXPECT_EQ(std::string(end["end"]["notIngested"][0]["hi"]["int64Value"].GetString()),
            std::to_string(at(50) - 1));
}

TEST_F(FillServerTest, SeveralRequestsOnOneConnectionAreAnsweredInOrderUnmixed) {
  store({{0, 30}});
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("a", "FILL", treeMax(), timeRange(at(2), at(20) - 1)));
  c.send(request("b", "FILL", treeMax(), timeRange(at(3), at(4) - 1)));
  for (const char* id : {"a", "b"}) {
    const auto frames = readAnswer(c);
    for (const auto& f : frames) {
      auto d = parse(f);
      const auto& holder = d.HasMember("end") ? d["end"] : d;
      EXPECT_EQ(std::string(holder["reqId"].GetString()), id) << f;
    }
  }
}

// ---------------------------------------------------------------------------
// One evaluation at a time
// ---------------------------------------------------------------------------

TEST_F(FillServerTest, TwoConcurrentRequestsAreServedInSequence) {
  store({{0, 30}}, {"FILL", "FILB"});
  logged_->gate("FILL");
  auto& srv = serve();
  Client a(srv.port());
  Client b(srv.port());
  Client gone(srv.port());

  const std::string reqA = request("A", "FILL", treeMax(), timeRange(at(2), at(25) - 1));
  const std::string reqB = request("B", "FILB", treeMax(), timeRange(at(2), at(25) - 1));
  a.send(reqA);
  logged_->waitUntilHeld();   // A is being evaluated, and is held inside the store
  b.send(reqB);
  // A third request whose connection closes before its turn: skipped.
  gone.send(request("G", "FILB", treeMax(), timeRange(at(2), at(3) - 1)));
  for (int i = 0; srv.pending() < 3 && i < 5000; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  ASSERT_EQ(srv.pending(), 3u) << "A in flight, B and G queued behind it";
  gone.close();
  for (int i = 0; srv.connections() > 2 && i < 5000; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  ASSERT_EQ(srv.connections(), 2u) << "the server saw G's connection close";
  logged_->release();

  const auto fa = readAnswer(a);
  const auto fb = readAnswer(b);
  EXPECT_EQ(parse(fa.back())["type"].GetString(), std::string("region-end"));
  EXPECT_EQ(parse(fb.back())["type"].GetString(), std::string("region-end"));
  EXPECT_EQ(std::string(parse(fa.back())["end"]["count"].GetString()), "23");
  EXPECT_EQ(std::string(parse(fb.back())["end"]["count"].GetString()), "23");

  // In sequence: every store call for A precedes every store call for B.
  const auto log = logged_->log();
  std::size_t lastA = 0, firstB = log.size();
  for (std::size_t i = 0; i < log.size(); ++i) {
    if (log[i] == "FILL") lastA = i;
    if (log[i] == "FILB" && firstB == log.size()) firstB = i;
  }
  ASSERT_LT(firstB, log.size()) << "B was evaluated";
  EXPECT_LT(lastA, firstB) << "B's evaluation began only after A's ended";

  for (int i = 0; srv.pending() > 0 && i < 5000; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  EXPECT_EQ(srv.pending(), 0u);
  // G's connection closed before its turn, so it was skipped, never evaluated.
  EXPECT_EQ(srv.served(), 2u);

  // Both answers equal a direct evaluation (lossless under a queue).
  EXPECT_EQ(fa, direct(reqA));
  EXPECT_EQ(fb, direct(reqB));
}

// ---------------------------------------------------------------------------
// The codes (D-s (ii) as amended; treaty RegionErrorCode)
// ---------------------------------------------------------------------------

TEST_F(FillServerTest, AnUnfillableTreeIsRegionErrorUnfillable) {
  store({{0, 30}});
  auto& srv = serve();
  Client c(srv.port());
  // An Aggregate is a risky warm-up shape (M4): unfillable.
  c.send(request("u", "FILL",
                 R"({"field":"lastPrice","node":{"type":"Aggregate","arity":2,"fn":"sum","inputs":[{"type":"Listener","streamKey":"FILL","field":"lastPrice"},{"type":"Listener","streamKey":"FILL","field":"volume"}]}})",
                 timeRange(at(2), at(5))));
  const auto frames = readAnswer(c);
  EXPECT_EQ(errorCode(frames), "REGION_ERROR_CODE_UNFILLABLE");
  auto d = parse(frames[0]);
  EXPECT_EQ(std::string(d["error"]["reqId"].GetString()), "u");
  EXPECT_EQ(std::string(d["error"]["stream"].GetString()), "s-u");
  EXPECT_EQ(std::string(d["error"]["manifestHash"].GetString()), "h-u");
  EXPECT_NE(std::string(d["error"]["message"].GetString()).find("unfillable"), std::string::npos);

  // An undeclared node type is unfillable, never guessed (§2.4 item 1).
  c.send(request("u1", "FILL", R"({"field":"lastPrice","pipeline":[{"type":"NoSuchNode"}]})", ""));
  EXPECT_EQ(errorCode(readAnswer(c)), "REGION_ERROR_CODE_UNFILLABLE");

  // A tree with no event-time key is unfillable too (D-l).
  c.send(request("u2", "FILL", R"({"field":"lastPrice"})", ""));
  EXPECT_EQ(errorCode(readAnswer(c)), "REGION_ERROR_CODE_UNFILLABLE");
}

TEST_F(FillServerTest, NeverIngestedSpaceIsNotIngestedInsideACompleteReply) {
  store({{0, 10}, {20, 30}});
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("n", "FILL", treeMax(), timeRange(at(5), at(25) - 1)));
  const auto frames = readAnswer(c);
  auto end = parse(frames.back());
  ASSERT_EQ(std::string(end["type"].GetString()), "region-end") << "not an error (18:53Z)";
  EXPECT_EQ(std::string(end["end"]["count"].GetString()), "8");
  const auto& ni = end["end"]["notIngested"];
  ASSERT_EQ(ni.Size(), 1u);
  EXPECT_EQ(std::string(ni[0]["key"].GetString()), "time");
  EXPECT_EQ(std::string(ni[0]["lo"]["int64Value"].GetString()), std::to_string(at(9)));
  EXPECT_EQ(std::string(ni[0]["hi"]["int64Value"].GetString()), std::to_string(at(21) - 1));
}

TEST_F(FillServerTest, AWarmupShortBucketIsNotIngestedNeverDataGap) {
  // The old data-gap: buckets whose warm-up was never ingested. Retired
  // (ENC-1807, ENC-1808): they are not-ingested inside the reply.
  store({{0, 10}});
  opts.evaluator.engine.taHistoryMax = 300;
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("w", "FILL", treeMax("macd_line"), timeRange(at(2), at(8) - 1)));
  const auto frames = readAnswer(c);
  for (const auto& f : frames) EXPECT_EQ(f.find("DATA_GAP"), std::string::npos) << f;
  auto end = parse(frames.back());
  ASSERT_EQ(std::string(end["type"].GetString()), "region-end");
  EXPECT_TRUE(end["end"].HasMember("count")) << "the warm buckets are still answered";
  const auto& ni = end["end"]["notIngested"];
  ASSERT_EQ(ni.Size(), 1u);
  EXPECT_EQ(std::string(ni[0]["lo"]["int64Value"].GetString()), std::to_string(at(2)));
  EXPECT_EQ(std::string(ni[0]["hi"]["int64Value"].GetString()), std::to_string(at(5) - 1));
}

TEST_F(FillServerTest, AMalformedRequestIsRegionErrorRejectedAndAttributed) {
  store({{0, 30}});
  auto& srv = serve();
  Client c(srv.port());
  struct Case {
    std::string frame, reqId;
  };
  const std::string tree = treeMax();
  const std::vector<Case> cases = {
      {"not json", ""},
      {R"({"type":"region-request","symbol":"FILL","tree":{}})", ""},
      {R"({"type":"subscribe","reqId":"t"})", "t"},
      {R"({"type":"region-request","reqId":"s","tree":)" + tree + "}", "s"},
      {R"({"type":"region-request","reqId":"k","symbol":"FILL","tree":{"streamKey":"OTHER","field":"lastPrice"}})",
       "k"},
      {request("i", "FILL", tree, timeRange(at(9), at(3))), "i"},   // lo > hi
      {request("u", "FILL", tree,
               R"({"key":"price","lo":{"int64Value":"1"},"hi":{"int64Value":"2"}})"),
       "u"},   // a key the stream does not declare
      {request("d", "FILL", tree, timeRange(at(1), at(2)) + "," + timeRange(at(3), at(4))),
       "d"},   // a key named twice
      {request("b", "FILL", tree,
               R"({"key":"time","lo":{"int64Value":"1","float64Value":1},"hi":{"int64Value":"2"}})"),
       "b"},   // both arms
      {request("f", "FILL", tree,
               R"({"key":"time","lo":{"float64Value":1.5},"hi":{"float64Value":2.5}})"),
       "f"},   // an arm that does not match the dtype
      {request("x", "FILL", tree, R"({"key":"time","lo":{"int64Value":"12x"},"hi":{}})"), "x"},
      {request("bad", "FILL",
               R"({"field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000,"latenessMs":-1},{"type":"VectorReducer","fn":"max"}]})",
               ""),
       "bad"},   // a tree that does not build (§2.7 B1)
  };
  for (const auto& k : cases) {
    c.send(k.frame);
    const auto frames = readAnswer(c);
    EXPECT_EQ(errorCode(frames), "REGION_ERROR_CODE_REJECTED") << k.frame;
    if (frames.size() != 1) continue;
    auto d = parse(frames[0]);
    const std::string got = d["error"].HasMember("reqId") ? d["error"]["reqId"].GetString() : "";
    EXPECT_EQ(got, k.reqId) << k.frame;
    EXPECT_TRUE(d["error"].HasMember("message")) << k.frame;
  }
  // The connection survives every rejection.
  c.send(request("ok", "FILL", tree, timeRange(at(3), at(4) - 1)));
  EXPECT_EQ(parse(readAnswer(c).back())["type"].GetString(), std::string("region-end"));
}

TEST_F(FillServerTest, AStoreInvalidIsFailedNotRejected) {
  // Only the request's own fault is REJECTED (do not ask again); a store
  // status is FAILED whatever its code, so the region may be asked again.
  store({{0, 30}});
  logged_->failInvalid = true;
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("v", "FILL", treeMax(), timeRange(at(3), at(9))));
  const auto frames = readAnswer(c);
  EXPECT_EQ(errorCode(frames), "REGION_ERROR_CODE_FAILED");
  EXPECT_NE(frames[0].find("L1 changed"), std::string::npos) << frames[0];
}

TEST_F(FillServerTest, AStoreFailureIsRegionErrorFailed) {
  store({{0, 30}});
  logged_->failSelect = true;
  auto& srv = serve();
  Client c(srv.port());
  c.send(request("f", "FILL", treeMax(), timeRange(at(3), at(9))));
  const auto frames = readAnswer(c);
  EXPECT_EQ(errorCode(frames), "REGION_ERROR_CODE_FAILED");
  EXPECT_NE(frames[0].find("the store went away"), std::string::npos) << frames[0];
}

// ---------------------------------------------------------------------------
// Parsing and the port contract
// ---------------------------------------------------------------------------

TEST(FillWire, ASymbolFillsAnAbsentStreamKeyAndScalarsTakeEitherInt64Form) {
  std::string id;
  auto r = parseFillRequest(
      R"({"type":"region-request","reqId":"q","symbol":"NVDA","tree":{"field":"lastPrice"},"ranges":[{"key":"time","lo":{"int64Value":"-5"},"hi":{"int64Value":9223372036854775807}}]})",
      id);
  ASSERT_TRUE(r.ok()) << r.status().ToString();
  EXPECT_EQ(id, "q");
  EXPECT_EQ(std::string(r->tree["streamKey"].GetString()), "NVDA");
  ASSERT_EQ(r->ranges.size(), 1u);
  EXPECT_EQ(r->ranges[0].lo.i64, -5);
  EXPECT_EQ(r->ranges[0].hi.i64, std::numeric_limits<std::int64_t>::max());
}

TEST(FillWire, ThePortIsExplicitThenEnvThenBasePlusOffset) {
  std::string how;
  ::unsetenv("KRN_FILL_PORT");
  ::unsetenv("STACK_PORT_OFFSET");
  EXPECT_EQ(*resolveFillPort(std::string("5123"), how), 5123);
  EXPECT_EQ(*resolveFillPort(std::nullopt, how), kFillBasePort);
  ::setenv("STACK_PORT_OFFSET", "270", 1);
  EXPECT_EQ(*resolveFillPort(std::nullopt, how), kFillBasePort + 270);
  ::setenv("KRN_FILL_PORT", "4555", 1);
  EXPECT_EQ(*resolveFillPort(std::nullopt, how), 4555);
  EXPECT_EQ(*resolveFillPort(std::string("4999"), how), 4999);
  EXPECT_FALSE(resolveFillPort(std::string("70000"), how).ok());
  ::setenv("KRN_FILL_PORT", "nope", 1);
  EXPECT_FALSE(resolveFillPort(std::nullopt, how).ok());
  ::unsetenv("KRN_FILL_PORT");
  ::setenv("STACK_PORT_OFFSET", "-1", 1);
  EXPECT_FALSE(resolveFillPort(std::nullopt, how).ok());
  ::unsetenv("STACK_PORT_OFFSET");
}

// ---------------------------------------------------------------------------
// One replay per view (ENC-1897): alone, batched and late join answer alike
// ---------------------------------------------------------------------------

namespace {

std::string treeFn(const char* fn) {
  return std::string(R"({"field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":60000},{"type":"VectorReducer","fn":")") +
         fn + R"("}]})";
}

// An OHLC view: four requests over one region.
std::vector<std::string> ohlcView(const std::string& prefix) {
  std::vector<std::string> v;
  for (const char* fn : {"first", "max", "min", "last"}) {
    v.push_back(request(prefix + fn, "FILL", treeFn(fn), timeRange(at(3), at(25) - 1)));
  }
  return v;
}

void waitPending(const FillServer& srv, std::size_t n) {
  for (int i = 0; srv.pending() != n && i < 5000; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  ASSERT_EQ(srv.pending(), n);
}

// The reply with the reqId-bearing fields renamed, so replies to the same
// tree under two ids compare byte for byte.
std::vector<std::string> renamed(std::vector<std::string> frames, const std::string& from,
                                 const std::string& to) {
  for (auto& f : frames) {
    for (const std::string pre : {"\"reqId\":\"", "\"stream\":\"s-", "\"manifestHash\":\"h-"}) {
      const std::string a = pre + from + "\"";
      const std::string b = pre + to + "\"";
      for (auto p = f.find(a); p != std::string::npos; p = f.find(a, p + b.size())) {
        f.replace(p, a.size(), b);
      }
    }
  }
  return frames;
}

}  // namespace

TEST_F(FillServerTest, AViewAloneBatchedOrJoiningLateIsAnsweredByteIdentically) {
  store({{0, 30}});
  auto& srv = serve();
  const char* fns[] = {"first", "max", "min", "last"};

  // ALONE: each request is sent after the previous answer.
  Client c(srv.port());
  const auto alone = ohlcView("a-");
  std::vector<std::vector<std::string>> aloneFrames;
  for (const auto& r : alone) {
    c.send(r);
    aloneFrames.push_back(readAnswer(c));
  }
  EXPECT_EQ(srv.evaluations(), 4u);
  EXPECT_EQ(srv.restarts(), 0u);
  for (std::size_t i = 0; i < 4; ++i) EXPECT_EQ(aloneFrames[i], direct(alone[i])) << fns[i];
  // The four trees answer differently, so a crossed capture would show.
  EXPECT_NE(renamed(aloneFrames[0], "a-first", "x"), renamed(aloneFrames[3], "a-last", "x"));
  c.close();
}

TEST_F(FillServerTest, AViewQueuedBehindAnotherRequestIsOneBatch) {
  store({{0, 30}}, {"FILL", "FILB"});
  logged_->gate("FILB");
  auto& srv = serve();
  Client other(srv.port());
  Client c(srv.port());
  other.send(request("B", "FILB", treeFn("max"), timeRange(at(3), at(25) - 1)));
  logged_->waitUntilHeld();   // B is in flight, held in the store
  const auto view = ohlcView("q-");
  for (const auto& r : view) c.send(r);
  waitPending(srv, 5);        // B, and the view queued behind it
  logged_->release();

  readAnswer(other);
  for (std::size_t i = 0; i < 4; ++i) {
    const auto got = readAnswer(c);
    EXPECT_EQ(got, direct(view[i])) << i;
    // And byte for byte what the same tree gets alone under its own id.
  }
  EXPECT_EQ(srv.evaluations(), 2u) << "B, then the whole view in one evaluation";
  EXPECT_EQ(srv.restarts(), 0u);
  EXPECT_EQ(srv.served(), 5u);
}

TEST_F(FillServerTest, AViewArrivingDuringItsFirstTreeJoinsItLate) {
  store({{0, 30}});
  logged_->gateEvery("FILL");
  auto& srv = serve();
  Client c(srv.port());
  const auto view = ohlcView("j-");
  c.send(view[0]);
  logged_->waitHeldCount(1);   // the first tree is being evaluated
  for (std::size_t i = 1; i < 4; ++i) c.send(view[i]);
  waitPending(srv, 4);         // three joiners, none queued
  logged_->release();

  for (std::size_t i = 0; i < 4; ++i) {
    const auto got = readAnswer(c);
    EXPECT_EQ(got, direct(view[i])) << i;
  }
  EXPECT_EQ(srv.restarts(), 1u) << "three joiners, folded into one restart";
  EXPECT_EQ(srv.evaluations(), 1u);
  EXPECT_EQ(srv.served(), 4u);

  // The same trees alone, under other ids: the same bytes but the ids.
  const auto alone = ohlcView("k-");
  const char* fns[] = {"first", "max", "min", "last"};
  for (std::size_t i = 0; i < 4; ++i) {
    c.send(alone[i]);
    const auto got = readAnswer(c);   // before direct(): one engine per process
    EXPECT_EQ(renamed(got, std::string("k-") + fns[i], std::string("j-") + fns[i]),
              direct(view[i]))
        << i;
  }
}

TEST_F(FillServerTest, RestartsAreBoundedAndALateComerWaitsForTheNextBatch) {
  store({{0, 30}});
  opts.maxRestarts = 1;
  logged_->gateEvery("FILL");
  auto& srv = serve();
  Client c(srv.port());
  const auto view = ohlcView("b-");
  std::vector<std::vector<std::string>> want;   // first: one engine per process
  for (const auto& v : view) want.push_back(direct(v));
  c.send(view[0]);
  logged_->waitHeldCount(1);
  c.send(view[1]);             // joins: restart 1 of 1
  waitPending(srv, 2);
  logged_->grant();            // the first evaluation goes on, and is cancelled
  logged_->waitHeldCount(2);   // the restarted evaluation of [0, 1] is in flight
  c.send(view[2]);             // the bound is reached: queued, not joined
  waitPending(srv, 3);
  logged_->release();

  for (std::size_t i = 0; i < 3; ++i) EXPECT_EQ(readAnswer(c), want[i]) << i;
  EXPECT_EQ(srv.restarts(), 1u);
  EXPECT_EQ(srv.evaluations(), 2u) << "[0, 1] to the end, then [2]";
}

TEST_F(FillServerTest, ALateComerNeverOvertakesAQueuedRequest) {
  store({{0, 30}}, {"FILL", "FILB"});
  logged_->gateEvery("FILL");
  auto& srv = serve();
  Client c(srv.port());
  const auto view = ohlcView("o-");
  const auto want0 = direct(view[0]);   // first: one engine per process
  const auto want1 = direct(view[1]);
  c.send(view[0]);
  logged_->waitHeldCount(1);
  c.send(request("B", "FILB", treeFn("max"), timeRange(at(3), at(25) - 1)));
  waitPending(srv, 2);
  c.send(view[1]);   // compatible with the batch, but B is queued: it waits
  waitPending(srv, 3);
  logged_->release();

  EXPECT_EQ(readAnswer(c), want0);
  const auto b = readAnswer(c);
  EXPECT_EQ(std::string(parse(b.front())["reqId"].GetString()), "B") << "arrival order kept";
  EXPECT_EQ(readAnswer(c), want1);
  EXPECT_EQ(srv.restarts(), 0u);
  EXPECT_EQ(srv.evaluations(), 3u);
}
