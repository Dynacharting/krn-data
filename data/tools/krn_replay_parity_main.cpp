//
// krn_replay_parity — the engine replay parity gate (ENC-1776).
//
// Design: encultured-workspace specs/2026-12-01-chart-fill/SPEC.md §2.5
// "Engine replay parity" and D-o (the hard guarantee is bit-identity,
// parity-tested); docs/data-layer.md §14.2. Engine only: plugin parity is the
// plugin owner's (D-e), so this binary links the engine and krn_data and
// never krn-common's market plugin.
//
// WHAT IT PROVES. One feed-simulator recording, run through the SAME request
// trees twice, gives byte-identical output:
//
//   live    the live session's engine: a Dispatcher on a ThreadPool, one
//           strand per request minted by `buildForRequest`, every message
//           ingested as a JSON tick through `Dispatcher::onTick` from one
//           ingress thread (the shipped server's engine shape), then the pool
//           drained. It is the live ENGINE, fed this gate's own tick stream
//           below, not the market plugin's live ticks (`lastPrice`/`volume`
//           from executions): those are the plugin's parity (D-e).
//   replay  krn_fill's engine (SPEC §2.4): a Dispatcher with NO pool, nodes
//           run inline, every message ingested as an L1 `TickRecord` through
//           `Dispatcher::onRecord` with its `tsEventNs` as the event time.
//
// Each request's values are captured at its Responder (the SPEC §2.4 capture
// point, upstream of the lossy outbox) with `ReplayCapture`, which writes the
// request key, symbol, bucket stamp, event time, watermark and value as raw
// bytes. Requests are compared one by one: under the pool two requests run on
// two strands, so only the order WITHIN a request is a guarantee.
//
// ITS OWN FEED (ENC-1773 ruling, SPEC M13). ReplaySource sends market rows to
// the engine only through the market plugin, so an engine-only tree gets no
// ticks from it. The gate therefore decodes the recording itself, statelessly:
// each message that carries a price (`add_order`, `add_order_mpid`,
// `order_replace`, `trade`) becomes one tick with `price` and `size`
// (`shares`), on the symbol its `stockLocate` names in the recording's
// `stock_directory`. No book is kept: a book is the plugin's. Its event time
// is the recording's own session date (`system_event.date`, UTC midnight,
// feed-simulator ENC-1826) plus the message's `timestamp`. Nothing here reads
// a clock — except the falsification below, on purpose.
//
// The live tick's payload is JSON text written from the feed's own decimal
// (`"price":184.5500`) and parsed at full precision; the replay record's price
// is the same decimal as an exact 1e-9 integer, which `RecordFieldSource`
// divides back. Both are the correctly rounded double of the feed's text.
//
// ANTI-VACUITY (§14.2). Every request must produce values; every windowed
// request must span more than one bucket; the recording must hold ticks for
// more than one symbol. A gate that compares two empty captures is not run.
//
// THE FALSIFICATION (`--falsify-wallclock`, ctest `krn_replay_parity_wallclock`,
// registered WILL_FAIL). The event-time driver is disabled on the live side:
// each live tick is stamped with the wall clock at ingress instead of the
// recording's time, as a receive-clock engine would. It must make the gate red.
// It ASSERTS ITS MUTATION APPLIED: every live tick's stamp must differ from
// its recorded time. A no-op mutation would read exactly like a passing gate,
// so in this mode every outcome other than "mutation applied, outputs differ"
// exits 0, which WILL_FAIL turns red — a could-not-run included.
//
// Not exercised: the live JSON writes `size` as an integer, so the JSON source
// answers `tryGetUint64` where `RecordFieldSource` does not. No builtin tree
// here reads it; a tree that did would need its own case.
//
// Exit codes, normal mode: 0 byte-identical, 1 a finding (a difference, or
// anti-vacuity failed), 2 could not run. `--falsify-wallclock`: 1 only when
// the mutation applied and the outputs differ; 0 otherwise.
//
//   krn_replay_parity <recording.jsonl> [--falsify-wallclock]
//

#include <rapidjson/document.h>
#include <rapidjson/error/en.h>

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "krn/AtomicStore.hpp"
#include "krn/Dispatcher.hpp"
#include "krn/Event.hpp"
#include "krn/FunctionRegistry.hpp"
#include "krn/NodeRegistry.hpp"
#include "krn/StreamValue.hpp"
#include "krn/TreeBuilder.hpp"
#include "krn/data/RecordFieldSource.hpp"
#include "krn/data/ReplayCapture.hpp"
#include "krn/data/TickRecord.hpp"
#include "krn/engine/SymbolTable.hpp"
#include "krn/nodes/Responder.hpp"
#include "krn/rt/ThreadPool.hpp"
#include "krn/util/Config.hpp"

namespace {

using namespace krn;

constexpr int kExitIdentical  = 0;
constexpr int kExitFinding    = 1;
constexpr int kExitCouldNotRun = 2;

// One priced message of the recording, decoded once and fed to both engines.
struct Tick {
  std::string  symbol;
  std::int64_t eventTimeNs = 0;
  std::string  priceText;      // the feed's own decimal, e.g. "184.5500"
  std::int64_t priceFixed = 0; // the same decimal at 1e-9, exact
  std::uint64_t size = 0;
};

struct Recording {
  std::vector<Tick>     ticks;
  std::set<std::string> symbols;
  std::string           sessionDate;
};

// Days since 1970-01-01 of a proleptic Gregorian date (Hinnant's
// days_from_civil). Arithmetic on the recording's date: no clock, no tz.
std::int64_t daysFromCivil(std::int64_t y, unsigned m, unsigned d) {
  y -= m <= 2;
  const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<std::int64_t>(doe) - 719468;
}

std::optional<std::int64_t> midnightUtcNs(const std::string& date) {
  unsigned y = 0, m = 0, d = 0;
  char tail = 0;
  if (date.size() != 10 ||
      std::sscanf(date.c_str(), "%4u-%2u-%2u%c", &y, &m, &d, &tail) != 3 ||
      m < 1 || m > 12 || d < 1 || d > 31) {
    return std::nullopt;
  }
  // Reject a day the month does not have (Feb 31).
  static constexpr unsigned kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  if (d > kDays[m - 1] + (m == 2 && leap ? 1u : 0u)) return std::nullopt;
  return daysFromCivil(y, m, d) * 86'400'000'000'000LL;
}

// "184.5500" -> 184'550'000'000 at 1e-9. Exact: digits only, at most 9
// fractional digits, no sign (feed-simulator prices are unsigned).
std::optional<std::int64_t> fixedFromDecimal(const std::string& s) {
  std::int64_t whole = 0, frac = 0;
  int fracDigits = 0;
  bool dot = false, any = false;
  for (char c : s) {
    if (c == '.') {
      if (dot) return std::nullopt;
      dot = true;
      continue;
    }
    if (c < '0' || c > '9') return std::nullopt;
    any = true;
    if (dot) {
      if (++fracDigits > 9) return std::nullopt;
      frac = frac * 10 + (c - '0');
    } else {
      if (whole > 1'000'000'000LL) return std::nullopt;
      whole = whole * 10 + (c - '0');
    }
  }
  if (!any) return std::nullopt;
  for (int i = fracDigits; i < 9; ++i) frac *= 10;
  return whole * data::kPriceScale + frac;
}

bool isPriced(const std::string& type) {
  return type == "add_order" || type == "add_order_mpid" || type == "order_replace" ||
         type == "trade";
}

// Reads the recording; on failure prints why and returns nullopt.
std::optional<Recording> readRecording(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    std::fprintf(stderr, "krn_replay_parity: cannot open %s\n", path.c_str());
    return std::nullopt;
  }
  Recording rec;
  std::optional<std::int64_t> midnight;
  std::map<std::uint64_t, std::string> locate;
  std::string line;
  std::size_t lineNo = 0;
  while (std::getline(in, line)) {
    ++lineNo;
    if (line.empty()) continue;
    rapidjson::Document m;
    m.Parse(line.c_str());
    auto bad = [&](const char* why) {
      std::fprintf(stderr, "krn_replay_parity: %s:%zu: %s\n", path.c_str(), lineNo, why);
      return std::nullopt;
    };
    if (m.HasParseError() || !m.IsObject()) return bad("not a JSON object");
    if (!m.HasMember("type") || !m["type"].IsString()) return bad("no type");
    const std::string type = m["type"].GetString();
    if (type == "system_event" && m.HasMember("date")) {
      if (!m["date"].IsString()) return bad("system_event.date is not a string");
      if (m.HasMember("tz") && (!m["tz"].IsString() || std::string(m["tz"].GetString()) != "UTC"))
        return bad("system_event.tz is not UTC");
      const auto mid = midnightUtcNs(m["date"].GetString());
      if (!mid) return bad("system_event.date is not YYYY-MM-DD");
      if (midnight && *midnight != *mid) return bad("the session date changes mid-recording");
      midnight = mid;
      rec.sessionDate = m["date"].GetString();
      continue;
    }
    if (type == "stock_directory") {
      if (!m.HasMember("stockLocate") || !m["stockLocate"].IsUint64() ||
          !m.HasMember("stock") || !m["stock"].IsString())
        return bad("stock_directory without stockLocate/stock");
      locate[m["stockLocate"].GetUint64()] = m["stock"].GetString();
      continue;
    }
    if (!isPriced(type)) continue;
    if (!midnight) return bad("a priced message before the session date");
    if (!m.HasMember("stockLocate") || !m["stockLocate"].IsUint64() ||
        !m.HasMember("timestamp") || !m["timestamp"].IsUint64() ||
        m["timestamp"].GetUint64() >= 86'400'000'000'000ULL ||
        !m.HasMember("price") || !m["price"].IsString() ||
        !m.HasMember("shares") || !m["shares"].IsUint64())
      return bad("a priced message without stockLocate/timestamp (ns of one day)/price/shares");
    const auto it = locate.find(m["stockLocate"].GetUint64());
    if (it == locate.end()) return bad("a stockLocate no stock_directory named");
    Tick t;
    t.symbol      = it->second;
    t.eventTimeNs = *midnight + static_cast<std::int64_t>(m["timestamp"].GetUint64());
    t.priceText   = m["price"].GetString();
    const auto px = fixedFromDecimal(t.priceText);
    if (!px) return bad("price is not an unsigned decimal of at most 9 places");
    t.priceFixed = *px;
    t.size       = m["shares"].GetUint64();
    rec.symbols.insert(t.symbol);
    rec.ticks.push_back(std::move(t));
  }
  return rec;
}

// The request trees: engine builtins only, one set per symbol. Each names
// whether it buckets (anti-vacuity: a windowed request spans > 1 bucket).
struct Request {
  std::string json;
  bool        windowed = false;
};

std::vector<Request> requestsFor(const std::string& sym) {
  const std::string k = R"({"streamKey":")" + sym + R"(",)";
  return {
      // the raw field, no window
      {k + R"("field":"price"})", false},
      // event-time tumbling window, reduced
      {k + R"("field":"price","pipeline":[{"type":"TumblingWindow","periodMs":1000},{"type":"VectorReducer","fn":"max"}]})",
       true},
      {k + R"("field":"size","pipeline":[{"type":"TumblingWindow","periodMs":5000},{"type":"VectorReducer","fn":"mean"}]})",
       true},
      // event-time bucket sampling the store (a data-triggered pull read, D-o)
      {k + R"("field":"price","node":{"type":"BucketTime","ms":2000,"child":{"type":"AtomicAccessor","streamKey":")" +
           sym + R"(","field":"size"}}})",
       true},
      // `Interval` on event time (D-f): unkeyed, so not counted as windowed
      {k + R"("field":"price","node":{"type":"Interval","ms":1000,"child":{"type":"Expr","expr":{"ref":"value"}}}})",
       false},
      // a two-input join on one strand
      {k + R"("field":"price","node":{"type":"Aggregate","arity":2,"fn":"sum","inputs":[{"type":"Listener","streamKey":")" +
           sym + R"(","field":"price"},{"type":"Listener","streamKey":")" + sym +
           R"(","field":"size"}]}})",
       false},
  };
}

struct Built {
  std::string                       label;
  bool                              windowed = false;
  std::unique_ptr<data::ReplayCapture> capture;
  std::vector<StreamValue>          values;   // for the diagnostics only
  std::shared_ptr<nodes::Responder> responder;
  tree::BuiltChain                  chain;
};

struct RunResult {
  std::vector<std::unique_ptr<Built>> requests;
  std::uint64_t ticks = 0;
  std::uint64_t mutated = 0;   // live ticks stamped with something other than the recording
};

// Builds every request on `deps()`; throws on a build failure.
template <typename DepsFn>
std::vector<std::unique_ptr<Built>> buildAll(const Recording& rec, DepsFn deps) {
  std::vector<std::unique_ptr<Built>> out;
  int key = 0;
  for (const auto& sym : rec.symbols) {
    for (const auto& r : requestsFor(sym)) {
      auto b = std::make_unique<Built>();
      b->label    = std::to_string(key) + " " + r.json;
      b->windowed = r.windowed;
      b->capture  = std::make_unique<data::ReplayCapture>();
      Built* raw = b.get();
      b->responder = std::make_shared<nodes::Responder>(
          [raw](const server::RequestKey& k, const StreamValue& sv) {
            raw->capture->append(k, sv);
            raw->values.push_back(sv);
          },
          server::RequestKey{key});
      rapidjson::Document doc;
      doc.Parse(r.json.c_str());
      if (doc.HasParseError()) throw std::runtime_error("request JSON does not parse: " + r.json);
      b->chain = tree::buildForRequest(doc, deps(), b->responder);
      out.push_back(std::move(b));
      ++key;
    }
  }
  return out;
}

void teardown(std::vector<std::unique_ptr<Built>>& reqs) {
  for (auto& b : reqs) {
    for (auto& n : b->chain.keepAlive) {
      if (n) n->shutdown();
    }
    if (b->chain.head) b->chain.head->shutdown();
    if (b->responder) b->responder->shutdown();
  }
}

std::int64_t wallClockNs() {
  return std::chrono::duration_cast<std::chrono::nanoseconds>(
             std::chrono::system_clock::now().time_since_epoch())
      .count();
}

// LIVE: pool, a strand per request, JSON ticks through onTick, one ingress
// thread, then drain. `wallclock` is the falsification's mutation.
RunResult runLive(const Recording& rec, bool wallclock) {
  util::Config cfg;
  rt::ThreadPool pool(4);
  AtomicStore    store;
  Dispatcher     disp(&pool, &store, cfg);
  RunResult res;
  res.requests = buildAll(rec, [&] {
    tree::Deps d;
    d.store      = &store;
    d.pool       = &pool;
    d.dispatcher = &disp;
    return d;
  });
  for (const Tick& t : rec.ticks) {
    const std::string text =
        R"({"price":)" + t.priceText + R"(,"size":)" + std::to_string(t.size) + "}";
    auto payload = std::make_shared<rapidjson::Document>();
    payload->Parse<rapidjson::kParseFullPrecisionFlag>(text.c_str());
    if (payload->HasParseError()) throw std::runtime_error("live payload does not parse: " + text);
    Event ev;
    ev.symbol      = t.symbol;
    ev.payload     = std::move(payload);
    ev.eventTimeNs = wallclock ? wallClockNs() : t.eventTimeNs;
    if (ev.eventTimeNs != t.eventTimeNs) ++res.mutated;
    disp.onTick(ev);
    ++res.ticks;
  }
  pool.drain();
  teardown(res.requests);
  pool.drain();
  return res;
}

// REPLAY: no pool, inline, L1 TickRecords through onRecord.
RunResult runReplay(const Recording& rec) {
  util::Config      cfg;
  AtomicStore       store;
  Dispatcher        disp(nullptr, &store, cfg);
  data::SymbolTable symbols;
  for (const auto& s : rec.symbols) symbols.intern(s);
  disp.setSymbolTable(&symbols);
  RunResult res;
  res.requests = buildAll(rec, [&] {
    tree::Deps d;
    d.store      = &store;
    d.pool       = nullptr;
    d.dispatcher = &disp;
    return d;
  });
  std::uint64_t seq = 0;
  for (const Tick& t : rec.ticks) {
    data::TickRecord r;
    r.header.tsEventNs   = t.eventTimeNs;
    r.header.providerSeq = ++seq;
    r.header.symbolId    = symbols.lookup(t.symbol);
    r.kind  = data::RecordKind::Trade;
    r.price = t.priceFixed;
    r.size  = t.size;
    const engine::RecordFieldSource fields(r);
    disp.onRecord(r.header.symbolId, fields, r.header.tsEventNs);
    ++res.ticks;
  }
  teardown(res.requests);
  return res;
}

std::string describe(const StreamValue& sv) {
  std::string v;
  if (const double* d = std::get_if<double>(&sv.value)) {
    char b[64];
    std::snprintf(b, sizeof b, "%.17g", *d);
    v = b;
  } else if (const int* i = std::get_if<int>(&sv.value)) {
    v = std::to_string(*i);
  } else {
    v = "<variant " + std::to_string(sv.value.index()) + ">";
  }
  return sv.symbol + " bucketStartMs=" + std::to_string(sv.bucketStartMs) +
         " eventTimeNs=" + std::to_string(sv.eventTimeNs) +
         " watermarkNs=" + std::to_string(sv.watermarkNs) + " value=" + v;
}

// Compares request by request; prints every difference's first value.
// Returns the number of requests that differ.
int compare(const RunResult& live, const RunResult& replay) {
  int differ = 0;
  for (std::size_t i = 0; i < live.requests.size(); ++i) {
    const Built& a = *live.requests[i];
    const Built& b = *replay.requests[i];
    const std::string ab = a.capture->bytes();
    const std::string bb = b.capture->bytes();
    if (ab == bb) continue;
    ++differ;
    std::printf("DIFFERS  request %s\n         live %llu values, replay %llu values\n",
                a.label.c_str(), static_cast<unsigned long long>(a.capture->values()),
                static_cast<unsigned long long>(b.capture->values()));
    const std::size_t n = std::min(a.values.size(), b.values.size());
    for (std::size_t j = 0; j < n; ++j) {
      const StreamValue& x = a.values[j];
      const StreamValue& y = b.values[j];
      data::ReplayCapture cx, cy;
      cx.append(0, x);
      cy.append(0, y);
      if (cx.bytes() != cy.bytes()) {
        std::printf("         first difference at value %zu\n           live   %s\n           replay %s\n",
                    j, describe(x).c_str(), describe(y).c_str());
        break;
      }
      if (j + 1 == n && a.values.size() != b.values.size()) {
        std::printf("         the first %zu values agree; one side has more\n", n);
      }
    }
    if (n == 0) std::printf("         one side emitted nothing\n");
  }
  return differ;
}

// Anti-vacuity on the replay side (which parity then makes the live side's too).
bool antiVacuous(const Recording& rec, const RunResult& replay) {
  bool ok = true;
  if (rec.symbols.size() < 2) {
    std::printf("VACUOUS  the recording holds %zu symbol(s); the gate needs >= 2\n",
                rec.symbols.size());
    ok = false;
  }
  for (const auto& b : replay.requests) {
    std::set<std::int64_t> buckets;
    for (const auto& sv : b->values) {
      if (sv.bucketStartMs != 0) buckets.insert(sv.bucketStartMs);
    }
    if (b->capture->values() == 0) {
      std::printf("VACUOUS  request %s produced no values\n", b->label.c_str());
      ok = false;
    } else if (b->windowed && buckets.size() < 2) {
      std::printf("VACUOUS  windowed request %s spans %zu bucket(s); needs >= 2\n",
                  b->label.c_str(), buckets.size());
      ok = false;
    }
    for (const auto& sv : b->values) {
      if (sv.eventTimeNs == 0) {
        std::printf("VACUOUS  request %s emitted a value with no event time\n", b->label.c_str());
        ok = false;
        break;
      }
    }
  }
  return ok;
}

int run(const std::string& path, bool falsify) {
  // Under WILL_FAIL any non-zero exit is a pass, so a falsification that could
  // not run must exit 0 (red), never 2.
  const int couldNotRun = falsify ? 0 : kExitCouldNotRun;
  const auto rec = readRecording(path);
  if (!rec) return couldNotRun;
  if (rec->ticks.empty()) {
    std::fprintf(stderr, "krn_replay_parity: %s holds no priced message\n", path.c_str());
    return couldNotRun;
  }
  registerBuiltinFunctions();
  registerBuiltinNodeTypes();

  RunResult live, replay;
  try {
    live   = runLive(*rec, falsify);
    replay = runReplay(*rec);
  } catch (const std::exception& ex) {
    std::fprintf(stderr, "krn_replay_parity: %s\n", ex.what());
    return couldNotRun;
  }

  std::printf("recording %s: session %s, %zu ticks, symbols", path.c_str(),
              rec->sessionDate.c_str(), rec->ticks.size());
  for (const auto& s : rec->symbols) std::printf(" %s", s.c_str());
  std::printf("\n");
  std::uint64_t total = 0;
  for (const auto& b : replay.requests) {
    std::set<std::int64_t> buckets;
    for (const auto& sv : b->values) buckets.insert(sv.bucketStartMs);
    total += b->capture->values();
    std::printf("  request %-3s %6llu values %4zu buckets  %s\n",
                b->label.substr(0, b->label.find(' ')).c_str(),
                static_cast<unsigned long long>(b->capture->values()), buckets.size(),
                b->label.substr(b->label.find(' ') + 1).c_str());
  }
  std::printf("live %llu ticks, replay %llu ticks, %llu values captured on replay\n",
              static_cast<unsigned long long>(live.ticks),
              static_cast<unsigned long long>(replay.ticks),
              static_cast<unsigned long long>(total));

  const bool vacuityOk = antiVacuous(*rec, replay);
  const int differ = compare(live, replay);

  if (falsify) {
    // The mutation must have applied to EVERY live tick, or this run proves
    // nothing about the gate: exit 0, which WILL_FAIL reports red.
    const bool applied = live.ticks > 0 && live.mutated == live.ticks;
    std::printf("falsification (wall clock on live ingress): mutation applied to %llu of %llu ticks: %s\n",
                static_cast<unsigned long long>(live.mutated),
                static_cast<unsigned long long>(live.ticks), applied ? "APPLIED" : "NOT APPLIED");
    if (!applied) return 0;
    if (!vacuityOk) {
      std::printf("falsification: the gate is vacuous, so a red here proves nothing\n");
      return 0;
    }
    if (differ == 0) {
      std::printf("falsification: outputs IDENTICAL under the wall clock; the gate cannot see it\n");
      return 0;
    }
    std::printf("falsification: %d request(s) differ: the gate is red, as it must be\n", differ);
    return kExitFinding;
  }

  if (live.mutated != 0) {
    std::printf("live ingress stamped %llu tick(s) off the recording\n",
                static_cast<unsigned long long>(live.mutated));
    return kExitFinding;
  }
  if (!vacuityOk) return kExitFinding;
  if (differ != 0) {
    std::printf("PARITY FAILED: %d of %zu requests differ\n", differ, live.requests.size());
    return kExitFinding;
  }
  std::printf("PARITY OK: %zu requests byte-identical, live against replay\n",
              live.requests.size());
  return kExitIdentical;
}

}  // namespace

int main(int argc, char** argv) {
  std::string path;
  bool falsify = false;
  for (int i = 1; i < argc; ++i) {
    if (std::string(argv[i]) == "--falsify-wallclock") falsify = true;
  }
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--falsify-wallclock") {
      continue;
    } else if (path.empty() && a.rfind("--", 0) != 0) {
      path = a;
    } else {
      std::fprintf(stderr, "usage: krn_replay_parity <recording.jsonl> [--falsify-wallclock]\n");
      return falsify ? 0 : kExitCouldNotRun;
    }
  }
  if (path.empty()) {
    std::fprintf(stderr, "usage: krn_replay_parity <recording.jsonl> [--falsify-wallclock]\n");
    return falsify ? 0 : kExitCouldNotRun;
  }
  return run(path, falsify);
}
