#pragma once
//
// The krn_fill server (ENC-1775): region requests over WebSocket JSON, one
// evaluation at a time, a lossless chunked reply. In `krn_data_replay`; the
// program is `data/tools/krn_fill_main.cpp`.
//
// Design: chart-fill SPEC specs/2026-12-01-chart-fill/SPEC.md D-e (its own
// process), D-l (the wire: `{tree, symbol, ranges}` in krn's request style; a
// lossless chunked reply of (key tuple, fields, watermark) records ending in a
// count, never through krn's coalescing outbox; trust is a private address),
// D-r (no size limits; one evaluation at a time is the known risk), D-s (ii)
// as amended 18:53Z / 18:59Z (not-ingested is answered INSIDE the reply;
// data-gap is retired; `unfillable` is the one data error), §2.4 item 3 (one
// evaluation at a time per process). Field names follow treaty
// `dataplane.v1` region.proto (ENC-1759).
//
// THE WIRE (embassy -> krn_fill, ENC-1782 is the client). JSON text frames.
// Scalars, KeyRanges and StreamKeys are in protojson's mapping of treaty
// `dataplane.v1` (camelCase, int64/uint64 as decimal strings, enums by name),
// so the `region` frame's `keys` and the `end` and `error` objects unmarshal
// as treaty messages ([]StreamKey, RegionEnd, RegionError) with no
// translation. The `region` and `region-records` frames carry `reqId` only;
// the client (embassy) adds the stream and manifest hash it holds for that
// request when it builds treaty's RegionHeader.
//
//   request   {"type":"region-request",
//              "reqId":"…",                       non-empty
//              "symbol":"NVDA",                   the tree's streamKey
//              "tree":{streamKey?, field, pipeline? | node?, emit?},
//              "ranges":[KeyRange…],              optional; absent key = whole range
//              "stream":"…", "manifestHash":"…"}  optional, echoed, never read
//
//   `tree` is one entry of krn's `subscribe` `requests` array (what
//   `tree::buildForRequest` builds). `symbol` sets its `streamKey`; a tree that
//   already names a different streamKey is REJECTED.
//
//   reply     {"type":"region","reqId":"…","keys":[StreamKey…]}
//             {"type":"region-records","reqId":"…","records":[R…]}   0..n frames
//             {"type":"region-end","end":<treaty RegionEnd>}
//     where R = {"key":[StreamKeyScalar…],   one per header key, in order
//                "streamKey":"…", "value":<krn ArgType JSON>,
//                "bucketStartMs":n?, "watermarkNs":n?}
//     R is krn's own `update` frame body (same names, same omissions) plus
//     the key tuple, so the client parses it as it parses live updates.
//     RegionEnd.count is the number of RECORDS over every region-records
//     frame; RegionEnd.notIngested lists the event-time sub-ranges with no
//     history (an open end is INT64_MIN / INT64_MAX).
//
//   or        {"type":"region-error","error":<treaty RegionError>}
//     code REGION_ERROR_CODE_UNFILLABLE  the tree cannot be filled (D-l, D-o)
//          REGION_ERROR_CODE_REJECTED    the request's own fault: a malformed
//                                        frame or range, a tree that does not
//                                        build (`isRequestError`)
//          REGION_ERROR_CODE_FAILED      anything else: the store (a re-ingest
//                                        racing the read included), the
//                                        replay, the process; may be retried
//     DATA_GAP is never sent (ENC-1808). A region-error ends the request.
//
// Every frame of one reply goes to the connection that asked, in order, and
// none is dropped: a connection's send queue has no bound (D-r). Frames of
// different requests on one connection never interleave.
//
// ONE EVALUATION AT A TIME. Requests from every connection join one FIFO and
// a single worker thread evaluates them in arrival order; the rest wait. A
// request whose connection has closed is skipped when its turn comes.
//
// ONE REPLAY PER VIEW (ENC-1897; manager ruling "late join"). A view sends
// its trees as separate requests, back to back (an OHLC chart is four), and
// each would replay the same rows. Two requests are COMPATIBLE when they name
// the same symbol and the same ranges. The worker evaluates them together in
// one `evaluateRegions` call, which shares the replay:
//
//   * BATCHED. When the worker takes a request, it also takes every
//     compatible request directly behind it in the queue (a contiguous run
//     from the head, so the FIFO order is kept).
//   * LATE JOIN. A compatible request that arrives while a batch is being
//     evaluated, with nothing queued (so nothing it would overtake), joins
//     the batch: the evaluation is cancelled at the next venue message of its
//     replay (ReplaySource::setCancel) and restarts with the newcomer. The
//     work thrown away is what was done since the previous request of the
//     view arrived. No clock is read: the trigger is the arrival itself.
//   * THE BOUND, N = `maxRestarts` (default 4). After N restarts the batch
//     is closed: it runs to the end, and a compatible newcomer waits in the
//     queue for the next one. So a steady trickle can delay a batch by at
//     most N partial evaluations, never starve it. Why 4: one OHLC view needs
//     3 (its second, third and fourth trees), so 4 covers a candle view plus
//     one overlay tree arriving one by one, while the first requester waits
//     at most 4 discarded partial replays before its own complete one.
//   * A KNOWN COST. Compatibility is judged on the wire (symbol, ranges),
//     before the tree is analysed; the evaluator shares a replay only when
//     the warm-up span and grid also match. A joiner that turns out not to
//     share (an overlay with a longer warm-up) still restarts the batch, and
//     is then evaluated after it in the same call: the restart's partial work
//     is lost, within the bound above.
//   * A throw inside the evaluator fails only the requests it was evaluating
//     (one request in step 1-3, a replay group in the rest), never the batch.
//
// Replies go out in the batch's order, which is arrival order, each exactly
// what the request alone would get (`evaluateRegions` is byte-identical per
// request), so batching changes when a reply is sent and nothing in it.
//
// NO WALL CLOCK. Nothing here reads a clock; the evaluator is data-driven.
//

#include <arrow/result.h>
#include <arrow/status.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <rapidjson/document.h>

#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/RegionEvaluator.hpp"

namespace krn::data {

// The base port: `KRN_FILL_PORT` if set, else 4001 + STACK_PORT_OFFSET. 4001
// is in no stack's table. It is 1 mod 10 while `wt.mjs` reserves offsets in
// multiples of 10, so a reserved stack never lands on another's krn_fill port
// through the bases that end in 0 (krn's 4000 included); a hand-set offset
// that is not a multiple of 10 can collide, as any base can.
constexpr std::uint16_t kFillBasePort = 4001;

// One parsed region request.
struct FillRequest {
  std::string                 reqId;
  std::string                 stream;         // echoed only
  std::string                 manifestHash;   // echoed only
  rapidjson::Document         tree;           // streamKey set from `symbol`
  std::vector<RegionKeyRange> ranges;
};

// Parses one request frame. Invalid names the rule broken. `reqIdOut` gets the
// request id whenever the frame got far enough to have one, so a rejection
// can still be attributed.
arrow::Result<FillRequest> parseFillRequest(const std::string& text, std::string& reqIdOut);

// treaty RegionErrorCode names.
enum class FillErrorCode { Unfillable, Rejected, Failed };
const char* fillErrorCodeName(FillErrorCode c) noexcept;

// The frames answering one request, in order: a reply (header, ceil(n/chunk)
// record frames, end) or one region-error. `chunkRecords` >= 1.
std::vector<std::string> encodeFillReply(const FillRequest& req, const RegionResult& r,
                                         std::size_t chunkRecords);
std::string encodeFillError(const std::string& reqId, const std::string& stream,
                            const std::string& manifestHash, FillErrorCode code,
                            const std::string& message);

// The evaluator's status, mapped: the request's own fault (`isRequestError`)
// -> REJECTED, anything else -> FAILED.
FillErrorCode fillErrorCodeFor(const arrow::Status& st) noexcept;

struct FillServerOptions {
  std::string            bind = "127.0.0.1";   // D-l: trust is a private address
  std::uint16_t          port = 0;             // 0 = the OS picks; see port()
  std::size_t            chunkRecords = 1000;  // records per region-records frame
  // Late-join restarts per batch (ONE REPLAY PER VIEW above). 0 turns late
  // join off; queued compatible requests are still batched.
  unsigned               maxRestarts = 4;
  RegionEvaluatorOptions evaluator{};
};

// The server. `l1` must outlive it, and is used only by the worker thread.
class FillServer {
public:
  FillServer(const IL1Store& l1, FillServerOptions opts);
  ~FillServer();
  FillServer(const FillServer&) = delete;
  FillServer& operator=(const FillServer&) = delete;

  // Binds, listens and starts the network and worker threads. Invalid when
  // the address cannot be bound.
  arrow::Status start();
  // Waits for the evaluation in flight (it cannot be cancelled), drops the
  // queue, then closes the listener and every connection. A reply not yet
  // written when its connection closes is cut off: it never ends in a
  // region-end, so the client drops it whole (treaty "ONE REPLY, ONE INGEST")
  // and treats the lost connection as FAILED, as for every queued request.
  // Idempotent; the destructor calls it.
  void stop();

  std::uint16_t port() const noexcept;
  // Requests queued or being evaluated, over every connection.
  std::size_t pending() const;
  // Open connections (accepted and not yet seen to close).
  std::size_t connections() const;
  // Evaluations finished (answered with a reply or an error), since start.
  // A queued request whose connection closed before its turn is not one.
  std::uint64_t served() const;
  // Batches evaluated to the end (one `evaluateRegions` call each that was
  // not cancelled), and late-join restarts, since start.
  std::uint64_t evaluations() const;
  std::uint64_t restarts() const;

  struct Impl;

private:
  std::unique_ptr<Impl> impl_;
};

// The listening port for krn_fill's main: an explicit value wins, then
// KRN_FILL_PORT, then kFillBasePort + STACK_PORT_OFFSET. `how` says which.
arrow::Result<std::uint16_t> resolveFillPort(const std::optional<std::string>& explicitPort,
                                             std::string& how);

}  // namespace krn::data
