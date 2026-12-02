// The krn_fill server (ENC-1775). See FillServer.hpp for the wire.
#include "krn/data/FillServer.hpp"

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/strand.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/websocket.hpp>

#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cmath>
#include <condition_variable>
#include <cstdlib>
#include <deque>
#include <exception>
#include <iostream>
#include <mutex>
#include <set>
#include <string_view>
#include <thread>
#include <utility>

#include "krn/OutputKey.hpp"
#include "krn/util/JsonUtil.hpp"

namespace krn::data {

namespace {

using Writer = rapidjson::Writer<rapidjson::StringBuffer>;

bool parseI64(std::string_view s, std::int64_t& out) {
  if (s.empty()) return false;
  const auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
  return ec == std::errc{} && p == s.data() + s.size();
}

// A treaty StreamKeyScalar in protojson: exactly one of `int64Value` (a
// decimal string, or a JSON integer as protojson also accepts) and
// `float64Value` (a JSON number).
arrow::Result<OutputKeyScalar> parseScalar(const rapidjson::Value& v, const std::string& what) {
  if (!v.IsObject()) return arrow::Status::Invalid(what, " is not a StreamKeyScalar object");
  const auto i = v.FindMember("int64Value");
  const auto f = v.FindMember("float64Value");
  const bool hasI = i != v.MemberEnd();
  const bool hasF = f != v.MemberEnd();
  if (hasI == hasF) {
    return arrow::Status::Invalid(what, " sets ", hasI ? "both arms" : "no arm",
                                  " (exactly one of int64Value, float64Value)");
  }
  if (v.MemberCount() != 1) return arrow::Status::Invalid(what, " has a member that is not an arm");
  if (hasI) {
    std::int64_t n = 0;
    if (i->value.IsString()) {
      if (!parseI64({i->value.GetString(), i->value.GetStringLength()}, n)) {
        return arrow::Status::Invalid(what, ".int64Value is not a decimal int64");
      }
    } else if (i->value.IsInt64()) {
      n = i->value.GetInt64();
    } else {
      return arrow::Status::Invalid(what, ".int64Value is not an int64");
    }
    return OutputKeyScalar::ofInt64(n);
  }
  if (!f->value.IsNumber()) return arrow::Status::Invalid(what, ".float64Value is not a number");
  const double d = f->value.GetDouble();
  if (!std::isfinite(d)) return arrow::Status::Invalid(what, ".float64Value is not finite");
  return OutputKeyScalar::ofFloat64(d);
}

void writeScalar(Writer& w, const OutputKeyScalar& s) {
  w.StartObject();
  if (s.arm == OutputKeyScalar::Arm::Int64) {
    const std::string v = std::to_string(s.i64);
    w.Key("int64Value");
    w.String(v.c_str(), static_cast<rapidjson::SizeType>(v.size()));
  } else {
    w.Key("float64Value");
    util::writeDoubleJson(w, s.f64);
  }
  w.EndObject();
}

void writeStr(Writer& w, const char* key, const std::string& v) {
  w.Key(key);
  w.String(v.c_str(), static_cast<rapidjson::SizeType>(v.size()));
}

// Optional echoed strings: protojson omits an empty string.
void writeStrIf(Writer& w, const char* key, const std::string& v) {
  if (!v.empty()) writeStr(w, key, v);
}

std::optional<std::string> optString(const rapidjson::Value& doc, const char* name,
                                     std::string& err) {
  const auto it = doc.FindMember(name);
  if (it == doc.MemberEnd()) return std::string{};
  if (!it->value.IsString()) {
    err = std::string("'") + name + "' is not a string";
    return std::nullopt;
  }
  return std::string(it->value.GetString(), it->value.GetStringLength());
}

}  // namespace

// ---------------------------------------------------------------------------
// The wire
// ---------------------------------------------------------------------------

arrow::Result<FillRequest> parseFillRequest(const std::string& text, std::string& reqIdOut) {
  reqIdOut.clear();
  rapidjson::Document doc;
  doc.Parse(text.c_str(), text.size());
  if (doc.HasParseError() || !doc.IsObject()) {
    return arrow::Status::Invalid("the frame is not a JSON object");
  }
  // The id first, so every later rejection is attributed.
  const auto idIt = doc.FindMember("reqId");
  if (idIt != doc.MemberEnd() && idIt->value.IsString()) {
    reqIdOut.assign(idIt->value.GetString(), idIt->value.GetStringLength());
  }
  const auto ty = doc.FindMember("type");
  if (ty == doc.MemberEnd() || !ty->value.IsString()) {
    return arrow::Status::Invalid("missing 'type'");
  }
  if (std::string_view(ty->value.GetString(), ty->value.GetStringLength()) != "region-request") {
    return arrow::Status::Invalid("unknown type '", ty->value.GetString(),
                                  "' (krn_fill answers only region-request)");
  }
  if (reqIdOut.empty()) return arrow::Status::Invalid("'reqId' is missing, not a string or empty");

  FillRequest req;
  req.reqId = reqIdOut;
  std::string err;
  auto stream = optString(doc, "stream", err);
  if (!stream) return arrow::Status::Invalid(err);
  auto hash = optString(doc, "manifestHash", err);
  if (!hash) return arrow::Status::Invalid(err);
  req.stream = std::move(*stream);
  req.manifestHash = std::move(*hash);

  const auto sym = doc.FindMember("symbol");
  if (sym == doc.MemberEnd() || !sym->value.IsString() || sym->value.GetStringLength() == 0) {
    return arrow::Status::Invalid("'symbol' is missing, not a string or empty");
  }
  const std::string symbol(sym->value.GetString(), sym->value.GetStringLength());

  const auto tr = doc.FindMember("tree");
  if (tr == doc.MemberEnd() || !tr->value.IsObject()) {
    return arrow::Status::Invalid("'tree' is missing or not an object");
  }
  req.tree.CopyFrom(tr->value, req.tree.GetAllocator());
  const auto sk = req.tree.FindMember("streamKey");
  if (sk != req.tree.MemberEnd()) {
    if (!sk->value.IsString() ||
        std::string_view(sk->value.GetString(), sk->value.GetStringLength()) != symbol) {
      return arrow::Status::Invalid("the tree's streamKey does not equal 'symbol' ('", symbol,
                                    "')");
    }
  } else {
    req.tree.AddMember("streamKey", rapidjson::Value(symbol.c_str(), req.tree.GetAllocator()),
                       req.tree.GetAllocator());
  }

  const auto rg = doc.FindMember("ranges");
  if (rg != doc.MemberEnd() && !rg->value.IsNull()) {   // protojson: null is absent
    if (!rg->value.IsArray()) return arrow::Status::Invalid("'ranges' is not an array");
    std::size_t i = 0;
    for (const auto& r : rg->value.GetArray()) {
      const std::string at = "ranges[" + std::to_string(i++) + "]";
      if (!r.IsObject()) return arrow::Status::Invalid(at, " is not a KeyRange object");
      const auto k = r.FindMember("key");
      if (k == r.MemberEnd() || !k->value.IsString() || k->value.GetStringLength() == 0) {
        return arrow::Status::Invalid(at, ".key is missing, not a string or empty");
      }
      const auto lo = r.FindMember("lo");
      const auto hi = r.FindMember("hi");
      if (lo == r.MemberEnd() || hi == r.MemberEnd()) {
        return arrow::Status::Invalid(at, " leaves lo or hi unset");
      }
      ARROW_ASSIGN_OR_RAISE(auto l, parseScalar(lo->value, at + ".lo"));
      ARROW_ASSIGN_OR_RAISE(auto h, parseScalar(hi->value, at + ".hi"));
      req.ranges.push_back(
          RegionKeyRange{std::string(k->value.GetString(), k->value.GetStringLength()), l, h});
    }
  }
  return req;
}

const char* fillErrorCodeName(FillErrorCode c) noexcept {
  switch (c) {
    case FillErrorCode::Unfillable: return "REGION_ERROR_CODE_UNFILLABLE";
    case FillErrorCode::Rejected:   return "REGION_ERROR_CODE_REJECTED";
    case FillErrorCode::Failed:     return "REGION_ERROR_CODE_FAILED";
  }
  return "REGION_ERROR_CODE_FAILED";
}

FillErrorCode fillErrorCodeFor(const arrow::Status& st) noexcept {
  return isRequestError(st) ? FillErrorCode::Rejected : FillErrorCode::Failed;
}

std::string encodeFillError(const std::string& reqId, const std::string& stream,
                            const std::string& manifestHash, FillErrorCode code,
                            const std::string& message) {
  rapidjson::StringBuffer sb;
  Writer w(sb);
  w.StartObject();
  w.Key("type");
  w.String("region-error");
  w.Key("error");
  w.StartObject();
  writeStrIf(w, "reqId", reqId);
  writeStrIf(w, "stream", stream);
  writeStrIf(w, "manifestHash", manifestHash);
  w.Key("code");
  w.String(fillErrorCodeName(code));
  writeStrIf(w, "message", message);
  w.EndObject();
  w.EndObject();
  return std::string(sb.GetString(), sb.GetSize());
}

std::vector<std::string> encodeFillReply(const FillRequest& req, const RegionResult& r,
                                         std::size_t chunkRecords) {
  if (r.unfillable) {
    std::string msg = "unfillable:";
    for (const auto& s : r.refusals) msg += " " + s + ";";
    return {encodeFillError(req.reqId, req.stream, req.manifestHash, FillErrorCode::Unfillable,
                            msg)};
  }
  if (chunkRecords == 0) chunkRecords = 1;
  std::vector<std::string> frames;

  {  // the header
    rapidjson::StringBuffer sb;
    Writer w(sb);
    w.StartObject();
    w.Key("type");
    w.String("region");
    writeStr(w, "reqId", req.reqId);
    w.Key("keys");
    writeOutputKeysJson(w, r.keys);
    w.EndObject();
    frames.emplace_back(sb.GetString(), sb.GetSize());
  }

  for (std::size_t at = 0; at < r.records.size(); at += chunkRecords) {
    const std::size_t end = std::min(r.records.size(), at + chunkRecords);
    rapidjson::StringBuffer sb;
    Writer w(sb);
    w.StartObject();
    w.Key("type");
    w.String("region-records");
    writeStr(w, "reqId", req.reqId);
    w.Key("records");
    w.StartArray();
    for (std::size_t i = at; i < end; ++i) {
      const RegionRecord& rec = r.records[i];
      w.StartObject();
      w.Key("key");
      w.StartArray();
      for (const auto& k : rec.key) writeScalar(w, k);
      w.EndArray();
      // krn's update frame body (ClientSession's sendFn), same omissions.
      writeStr(w, "streamKey", rec.value.symbol);
      w.Key("value");
      util::writeArgTypeJson(w, rec.value.value);
      if (rec.value.bucketStartMs != 0) {
        w.Key("bucketStartMs");
        w.Int64(rec.value.bucketStartMs);
      }
      if (rec.value.watermarkNs != 0) {
        w.Key("watermarkNs");
        w.Int64(rec.value.watermarkNs);
      }
      w.EndObject();
    }
    w.EndArray();
    w.EndObject();
    frames.emplace_back(sb.GetString(), sb.GetSize());
  }

  {  // the end: treaty RegionEnd in protojson
    std::string etName;
    for (const auto& k : r.keys) {
      if (k.eventTime) etName = k.name;
    }
    rapidjson::StringBuffer sb;
    Writer w(sb);
    w.StartObject();
    w.Key("type");
    w.String("region-end");
    w.Key("end");
    w.StartObject();
    writeStr(w, "reqId", req.reqId);
    writeStrIf(w, "manifestHash", req.manifestHash);
    if (!r.records.empty()) {
      const std::string n = std::to_string(r.records.size());
      writeStr(w, "count", n);
    }
    if (!r.notIngested.empty()) {
      w.Key("notIngested");
      w.StartArray();
      for (const auto& n : r.notIngested) {
        w.StartObject();
        writeStr(w, "key", etName);
        w.Key("lo");
        writeScalar(w, OutputKeyScalar::ofInt64(n.lo));
        w.Key("hi");
        writeScalar(w, OutputKeyScalar::ofInt64(n.hi));
        w.EndObject();
      }
      w.EndArray();
    }
    w.EndObject();
    w.EndObject();
    frames.emplace_back(sb.GetString(), sb.GetSize());
  }
  return frames;
}

// ---------------------------------------------------------------------------
// The server
// ---------------------------------------------------------------------------

namespace net = boost::asio;
namespace beast = boost::beast;
namespace websocket = boost::beast::websocket;
using tcp = net::ip::tcp;

namespace {

class Session;

struct Job {
  std::weak_ptr<Session> session;
  FillRequest            req;
};

bool sameScalar(const OutputKeyScalar& a, const OutputKeyScalar& b) {
  if (a.arm != b.arm) return false;
  return a.arm == OutputKeyScalar::Arm::Int64 ? a.i64 == b.i64 : a.f64 == b.f64;
}

// ONE REPLAY PER VIEW (header): the same symbol (the tree's streamKey, which
// parseFillRequest set from it) and the same ranges, in the same order.
bool compatible(const FillRequest& a, const FillRequest& b) {
  const auto sa = a.tree.FindMember("streamKey");
  const auto sb = b.tree.FindMember("streamKey");
  if (sa == a.tree.MemberEnd() || sb == b.tree.MemberEnd() || !sa->value.IsString() ||
      !sb->value.IsString() || sa->value != sb->value) {
    return false;
  }
  if (a.ranges.size() != b.ranges.size()) return false;
  for (std::size_t i = 0; i < a.ranges.size(); ++i) {
    const auto& p = a.ranges[i];
    const auto& q = b.ranges[i];
    if (p.key != q.key || !sameScalar(p.lo, q.lo) || !sameScalar(p.hi, q.hi)) return false;
  }
  return true;
}

}  // namespace

struct FillServer::Impl {
  Impl(const IL1Store& l1, FillServerOptions o) : l1(l1), opts(std::move(o)) {}

  const IL1Store&   l1;
  FillServerOptions opts;

  net::io_context ioc{1};
  bool closing = false;   // the network thread's own: set by stop()'s close step
  std::uint64_t acceptErrors = 0;   // the network thread's own
  std::optional<tcp::acceptor> acceptor;
  std::thread ioThread;
  std::thread worker;
  std::atomic<std::uint16_t> boundPort{0};

  mutable std::mutex mu;
  std::condition_variable cv;
  std::deque<Job> queue;
  bool inFlight = false;
  bool stopping = false;
  bool started = false;
  std::uint64_t servedCount = 0;
  std::uint64_t evaluationCount = 0;
  std::uint64_t restartCount = 0;

  // The batch being evaluated (the worker's; `batchHead` is read under `mu`
  // by submit), whether it still takes late joiners, the joiners so far, and
  // the flag that cancels its replay.
  const FillRequest* batchHead = nullptr;
  bool joinOpen = false;
  std::vector<Job> joiners;
  std::atomic<bool> cancel{false};
  std::size_t batchSize = 0;   // requests in the batch in flight

  mutable std::mutex sessionsMu;
  std::vector<std::weak_ptr<Session>> sessions;

  void doAccept();
  void submit(const std::shared_ptr<Session>& s, std::string text);
  void workerLoop();
};

namespace {

// One connection. Every member is touched only on its strand.
class Session : public std::enable_shared_from_this<Session> {
public:
  Session(tcp::socket sock, FillServer::Impl& srv) : ws_(std::move(sock)), srv_(srv) {}

  void run() {
    ws_.read_message_max(0);  // D-r: no size limits in v1
    ws_.async_accept([self = shared_from_this()](beast::error_code ec) {
      if (ec) return;
      self->doRead();
    });
  }

  // Appends frames to the send queue, in order, from any thread. Lossless:
  // the queue has no bound.
  void sendAll(std::vector<std::string> frames) {
    net::post(ws_.get_executor(), [self = shared_from_this(), f = std::move(frames)]() mutable {
      if (self->closed_) return;
      for (auto& s : f) self->out_.push_back(std::move(s));
      self->pump();
    });
  }

  void close() {
    net::post(ws_.get_executor(), [self = shared_from_this()] {
      if (self->closed_) return;
      self->closed_ = true;
      self->gone_ = true;
      // Keep the front frame while a write is in flight: the write still
      // refers to it until its handler runs.
      self->out_.erase(self->out_.begin() + (self->writing_ && !self->out_.empty() ? 1 : 0),
                       self->out_.end());
      beast::error_code ec;
      beast::get_lowest_layer(self->ws_).socket().shutdown(tcp::socket::shutdown_both, ec);
      beast::get_lowest_layer(self->ws_).socket().close(ec);
    });
  }

  bool closed() const noexcept { return gone_.load(); }

private:
  void doRead() {
    ws_.async_read(buf_, [self = shared_from_this()](beast::error_code ec, std::size_t) {
      if (ec) {
        self->closed_ = true;
        self->gone_ = true;
        return;
      }
      std::string text = beast::buffers_to_string(self->buf_.data());
      self->buf_.consume(self->buf_.size());
      self->srv_.submit(self, std::move(text));
      self->doRead();
    });
  }

  void pump() {
    if (writing_ || out_.empty() || closed_) return;
    writing_ = true;
    ws_.text(true);
    ws_.async_write(net::buffer(out_.front()),
                    [self = shared_from_this()](beast::error_code ec, std::size_t) {
                      self->writing_ = false;
                      if (ec || self->closed_) {
                        self->closed_ = true;
                        self->gone_ = true;
                        self->out_.clear();
                        return;
                      }
                      self->out_.pop_front();
                      self->pump();
                    });
  }

  websocket::stream<beast::tcp_stream> ws_;
  FillServer::Impl& srv_;
  beast::flat_buffer buf_;
  std::deque<std::string> out_;
  bool writing_ = false;
  bool closed_ = false;
  std::atomic<bool> gone_{false};
};

}  // namespace

void FillServer::Impl::doAccept() {
  acceptor->async_accept(net::make_strand(ioc), [this](beast::error_code ec, tcp::socket sock) {
    if (closing || !acceptor->is_open()) {
      // stop() has closed every connection it knows of; one accepted in the
      // same instant is closed here, so nothing keeps run() alive.
      beast::error_code ignored;
      sock.close(ignored);
      return;
    }
    if (ec) {
      // A transient accept error (out of descriptors, an aborted handshake)
      // never ends the loop: the listening socket stays open, so a server
      // that stopped accepting would leave clients hanging at the upgrade.
      // Logged at the 1st, 2nd, 4th, 8th... consecutive error, not each one.
      ++acceptErrors;
      if ((acceptErrors & (acceptErrors - 1)) == 0) {
        std::cerr << "krn_fill: accept: " << ec.message() << " (" << acceptErrors
                  << " in a row)\n";
      }
      net::post(ioc, [this] { doAccept(); });
      return;
    }
    acceptErrors = 0;
    auto s = std::make_shared<Session>(std::move(sock), *this);
    {
      std::lock_guard lk(sessionsMu);
      std::erase_if(sessions, [](const std::weak_ptr<Session>& w) { return w.expired(); });
      sessions.push_back(s);
    }
    s->run();
    doAccept();
  });
}

void FillServer::Impl::submit(const std::shared_ptr<Session>& s, std::string text) {
  std::string reqId;
  auto req = parseFillRequest(text, reqId);
  if (!req.ok()) {
    // Answered at once: nothing to evaluate, so it waits for nothing.
    s->sendAll({encodeFillError(reqId, "", "", FillErrorCode::Rejected, req.status().message())});
    return;
  }
  {
    std::lock_guard lk(mu);
    if (stopping) return;
    // LATE JOIN (header): only with nothing queued, so it overtakes nobody.
    if (joinOpen && queue.empty() && batchHead != nullptr && compatible(*batchHead, *req)) {
      joiners.push_back(Job{s, std::move(*req)});
      cancel.store(true, std::memory_order_relaxed);
      return;
    }
    queue.push_back(Job{s, std::move(*req)});
  }
  cv.notify_one();
}

void FillServer::Impl::workerLoop() {
  auto gone = [](const Job& j) {
    auto s = j.session.lock();
    return !s || s->closed();
  };
  for (;;) {
    // The batch: the head of the queue and every compatible request directly
    // behind it (ONE REPLAY PER VIEW, header).
    std::vector<Job> batch;
    {
      std::unique_lock lk(mu);
      cv.wait(lk, [&] { return stopping || !queue.empty(); });
      if (stopping) {
        queue.clear();
        return;
      }
      batch.push_back(std::move(queue.front()));
      queue.pop_front();
      while (!queue.empty() && compatible(batch.front().req, queue.front().req)) {
        batch.push_back(std::move(queue.front()));
        queue.pop_front();
      }
      inFlight = true;
      batchSize = batch.size();
    }
    // A request whose asker has gone is skipped: nobody to answer.
    std::erase_if(batch, gone);

    std::vector<arrow::Result<RegionResult>> results;
    unsigned restarts = 0;
    while (!batch.empty()) {
      {
        std::lock_guard lk(mu);
        batchHead = &batch.front().req;
        batchSize = batch.size();
        joinOpen  = restarts < opts.maxRestarts;
        cancel.store(false, std::memory_order_relaxed);
      }
      std::vector<RegionRequest> rr(batch.size());
      for (std::size_t i = 0; i < batch.size(); ++i) {
        rr[i].tree   = &batch[i].req.tree;
        rr[i].ranges = batch[i].req.ranges;
      }
      arrow::Result<std::vector<arrow::Result<RegionResult>>> r =
          arrow::Status::UnknownError("not evaluated");
      try {
        r = evaluateRegions(l1, rr, opts.evaluator, &cancel);
      } catch (const std::exception& e) {
        r = arrow::Status::UnknownError("the evaluator threw: ", e.what());
      } catch (...) {
        r = arrow::Status::UnknownError("the evaluator threw");
      }

      std::lock_guard lk(mu);
      joinOpen  = false;
      batchHead = nullptr;
      if (!r.ok() && r.status().IsCancelled() && cancel.load(std::memory_order_relaxed)) {
        // LATE JOIN: start again with the newcomers, at the back, in order.
        ++restartCount;
        ++restarts;
        // A joiner whose asker has gone is not worth a restart's work. When
        // stopping, the evaluation in flight still finishes (stop()'s
        // contract) without the joiners, which stop() drops with the queue.
        if (!stopping) {
          for (auto& j : joiners) {
            if (!gone(j)) batch.push_back(std::move(j));
          }
        }
        joiners.clear();
        batchSize = batch.size();
        continue;
      }
      // A joiner that arrived after the evaluation ended was not in it: it
      // goes back to the head of the queue, where it arrived (it joined only
      // with nothing queued, so everything queued since came after it).
      for (auto it = joiners.rbegin(); it != joiners.rend(); ++it) {
        queue.push_front(std::move(*it));
      }
      joiners.clear();
      ++evaluationCount;
      if (r.ok()) {
        results = std::move(*r);
      } else {
        results.assign(batch.size(), r.status());
      }
      break;
    }

    // The replies, in the batch's (arrival) order.
    for (std::size_t i = 0; i < batch.size() && i < results.size(); ++i) {
      const Job& job = batch[i];
      std::vector<std::string> frames;
      if (results[i].ok()) {
        frames = encodeFillReply(job.req, *results[i], opts.chunkRecords);
      } else {
        const arrow::Status& st = results[i].status();
        frames = {encodeFillError(job.req.reqId, job.req.stream, job.req.manifestHash,
                                  fillErrorCodeFor(st), st.ToString())};
      }
      if (auto s = job.session.lock()) s->sendAll(std::move(frames));
    }
    {
      std::lock_guard lk(mu);
      inFlight = false;
      batchSize = 0;
      servedCount += std::min(batch.size(), results.size());
    }
  }
}

FillServer::FillServer(const IL1Store& l1, FillServerOptions opts)
    : impl_(std::make_unique<Impl>(l1, std::move(opts))) {}

FillServer::~FillServer() { stop(); }

arrow::Status FillServer::start() {
  Impl& m = *impl_;
  if (m.started) return arrow::Status::Invalid("the server was started already");
  beast::error_code ec;
  const auto addr = net::ip::make_address(m.opts.bind, ec);
  if (ec) return arrow::Status::Invalid("'", m.opts.bind, "' is not an IP address");
  const tcp::endpoint ep(addr, m.opts.port);
  m.acceptor.emplace(m.ioc);
  m.acceptor->open(ep.protocol(), ec);
  if (!ec) m.acceptor->set_option(net::socket_base::reuse_address(true), ec);
  if (!ec) m.acceptor->bind(ep, ec);
  if (!ec) m.acceptor->listen(net::socket_base::max_listen_connections, ec);
  if (ec) {
    return arrow::Status::Invalid("cannot listen on ", m.opts.bind, ":", m.opts.port, ": ",
                                  ec.message());
  }
  m.boundPort = m.acceptor->local_endpoint().port();
  m.started = true;
  m.doAccept();
  m.worker = std::thread([&m] { m.workerLoop(); });
  m.ioThread = std::thread([&m] { m.ioc.run(); });
  return arrow::Status::OK();
}

void FillServer::stop() {
  Impl& m = *impl_;
  {
    std::lock_guard lk(m.mu);
    if (!m.started || m.stopping) return;
    m.stopping = true;
  }
  m.cv.notify_all();
  if (m.worker.joinable()) m.worker.join();  // the evaluation in flight finishes
  // Close the acceptor and every connection on the network thread; with no
  // socket left, every pending operation completes and `run()` returns, so
  // nothing outlives the io_context.
  net::post(m.ioc, [&m] {
    m.closing = true;
    beast::error_code ec;
    m.acceptor->close(ec);
    std::lock_guard lk(m.sessionsMu);
    for (auto& w : m.sessions) {
      if (auto s = w.lock()) s->close();
    }
  });
  if (m.ioThread.joinable()) m.ioThread.join();
}

std::uint16_t FillServer::port() const noexcept { return impl_->boundPort.load(); }

std::size_t FillServer::pending() const {
  std::lock_guard lk(impl_->mu);
  return impl_->queue.size() + (impl_->inFlight ? impl_->batchSize : 0) + impl_->joiners.size();
}

std::uint64_t FillServer::evaluations() const {
  std::lock_guard lk(impl_->mu);
  return impl_->evaluationCount;
}

std::uint64_t FillServer::restarts() const {
  std::lock_guard lk(impl_->mu);
  return impl_->restartCount;
}

std::size_t FillServer::connections() const {
  std::lock_guard lk(impl_->sessionsMu);
  std::size_t n = 0;
  for (const auto& w : impl_->sessions) {
    if (auto s = w.lock(); s && !s->closed()) ++n;
  }
  return n;
}

std::uint64_t FillServer::served() const {
  std::lock_guard lk(impl_->mu);
  return impl_->servedCount;
}

arrow::Result<std::uint16_t> resolveFillPort(const std::optional<std::string>& explicitPort,
                                             std::string& how) {
  auto asPort = [](std::string_view s, std::int64_t add) -> std::optional<std::uint16_t> {
    std::int64_t n = 0;
    if (!parseI64(s, n) || n < 0 || n + add > 65535) return std::nullopt;
    return static_cast<std::uint16_t>(n + add);
  };
  if (explicitPort) {
    auto p = asPort(*explicitPort, 0);
    if (!p) return arrow::Status::Invalid("--port '", *explicitPort, "' is not a port");
    how = "--port " + *explicitPort;
    return *p;
  }
  if (const char* e = std::getenv("KRN_FILL_PORT"); e != nullptr && *e != '\0') {
    auto p = asPort(e, 0);
    if (!p) return arrow::Status::Invalid("KRN_FILL_PORT='", e, "' is not a port");
    how = std::string("KRN_FILL_PORT=") + e;
    return *p;
  }
  if (const char* o = std::getenv("STACK_PORT_OFFSET"); o != nullptr && *o != '\0') {
    std::int64_t off = 0;
    if (!parseI64(o, off) || off < 0) {
      return arrow::Status::Invalid("STACK_PORT_OFFSET='", o, "' is not a usable offset");
    }
    auto p = asPort(std::to_string(kFillBasePort), off);
    if (!p) return arrow::Status::Invalid("STACK_PORT_OFFSET='", o, "' is not a usable offset");
    how = std::to_string(kFillBasePort) + " + STACK_PORT_OFFSET=" + o;
    return *p;
  }
  how = std::to_string(kFillBasePort) + " (no --port, KRN_FILL_PORT or STACK_PORT_OFFSET)";
  return kFillBasePort;
}

}  // namespace krn::data
