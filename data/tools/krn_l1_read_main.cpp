// krn_l1_read — read one (symbol, kind, range) out of L1 through
// ClickHouseL1Store, the native-protocol read path (ENC-1771).
//
//   krn_l1_read --symbol S --kind trades|book_events
//               (--day YYYYMMDD | --from-ns N --to-ns N)
//               [--native HOST:PORT] [--expect-rows N] [--complete-only]
//
// It prints which server it resolved (resolveNativeConfig), the isComplete
// verdict for (symbol, kind, range), and then — only if that is complete —
// reads the range, decodes every batch through the canonical decoder
// (decodeTicks / decodeBookEvents), checks the rows arrive in the physical
// sort order, and prints the row count. `--expect-rows` turns the count into
// a gate: the acceptance check is that it equals what `krn_ingest verify`
// prints for the same day.
//
// Exit: 0 read (and the count matched, if given), 1 a finding (L1 is not
// complete for the range, a count mismatch, rows out of order), 2 could not
// run (no server, bad arguments). `--complete-only` stops after the verdict:
// 0 complete, 1 not complete.

#include "krn/data/DatabentoCsv.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/Verdict.hpp"

#include <charconv>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <tuple>

namespace {

constexpr int kClean = 0;
constexpr int kFinding = 1;
constexpr int kCouldNotRun = 2;

struct Args {
  std::optional<std::string> native;
  std::string symbol;
  std::string kind;
  std::optional<std::uint32_t> day;
  std::optional<std::int64_t> fromNs;
  std::optional<std::int64_t> toNs;
  std::optional<std::int64_t> expectRows;
  bool completeOnly = false;
};

template <typename T>
bool parseNum(const char* s, T& out) {
  const auto* end = s + std::strlen(s);
  auto [p, ec] = std::from_chars(s, end, out);
  return ec == std::errc{} && p == end && end != s;
}

void usage() {
  std::cerr << "usage: krn_l1_read --symbol S --kind trades|book_events\n"
               "                   (--day YYYYMMDD | --from-ns N --to-ns N)\n"
               "                   [--native HOST:PORT] [--expect-rows N] "
               "[--complete-only]\n"
               "exit: 0 read, 1 a finding, 2 could not run\n";
}

bool parseArgs(int argc, char** argv, Args& a) {
  for (int i = 1; i < argc; ++i) {
    const std::string f = argv[i];
    auto val = [&]() -> const char* { return i + 1 < argc ? argv[++i] : nullptr; };
    if (f == "--complete-only") {
      a.completeOnly = true;
      continue;
    }
    const char* v = val();
    if (v == nullptr) {
      std::cerr << "krn_l1_read: " << f << " needs a value\n";
      return false;
    }
    if (f == "--native") {
      a.native = v;
    } else if (f == "--symbol") {
      a.symbol = v;
    } else if (f == "--kind") {
      a.kind = v;
    } else if (f == "--day") {
      std::uint32_t d = 0;
      if (!parseNum(v, d)) return false;
      a.day = d;
    } else if (f == "--from-ns") {
      std::int64_t n = 0;
      if (!parseNum(v, n)) return false;
      a.fromNs = n;
    } else if (f == "--to-ns") {
      std::int64_t n = 0;
      if (!parseNum(v, n)) return false;
      a.toNs = n;
    } else if (f == "--expect-rows") {
      std::int64_t n = 0;
      if (!parseNum(v, n)) return false;
      a.expectRows = n;
    } else {
      // Unknown flags are fatal, never dropped (krn_ingest's rule).
      std::cerr << "krn_l1_read: unknown flag " << f << "\n";
      return false;
    }
  }
  if (a.symbol.empty() || a.kind.empty()) return false;
  if (a.day.has_value() == (a.fromNs.has_value() || a.toNs.has_value())) return false;
  if (!a.day && !(a.fromNs && a.toNs)) return false;
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  using namespace krn::data;
  Args a;
  if (!parseArgs(argc, argv, a)) {
    usage();
    return kCouldNotRun;
  }
  RecordKind kind;
  if (a.kind == "trades") {
    kind = RecordKind::Trade;
  } else if (a.kind == "book_events") {
    kind = RecordKind::BookEvent;
  } else {
    std::cerr << "krn_l1_read: --kind must be trades or book_events\n";
    return kCouldNotRun;
  }
  TimeRange range;
  if (a.day) {
    range.fromNs = static_cast<std::int64_t>(csv::midnightUtcNs(*a.day));
    range.toNs = range.fromNs + 86400000000000LL;
  } else {
    range.fromNs = *a.fromNs;
    range.toNs = *a.toNs;
  }

  auto cfg = resolveNativeConfig(a.native);
  if (!cfg.ok()) {
    std::cerr << "krn_l1_read: " << cfg.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cout << "target   : " << cfg->host << ":" << cfg->port << " (" << cfg->how
            << "), database " << cfg->database << "\n"
            << "request  : " << a.symbol << " / " << a.kind << " [" << range.fromNs
            << ", " << range.toNs << ") ns\n";
  const ClickHouseL1Store store(*cfg);

  auto c = store.isComplete(a.symbol, kind, range);
  if (!c.ok()) {
    std::cerr << "krn_l1_read: " << c.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cout << "complete : " << (c->complete ? "yes" : "NO") << " (resolved "
            << c->resolved << " recorded window(s), " << c->survived
            << " surviving state=1)";
  if (c->gap) std::cout << ", first uncovered [" << c->gap->fromNs << ", " << c->gap->toNs << ")";
  std::cout << "\n";
  if (a.completeOnly) return c->complete ? kClean : kFinding;

  Selection sel;
  sel.symbols = {a.symbol};
  sel.range = range;
  sel.kind = kind;
  auto stream = store.select(sel);
  if (!stream.ok()) {
    std::cerr << "krn_l1_read: " << stream.status().ToString() << "\n";
    return exitCodeFor(stream.status());
  }

  SymbolTable symbols;
  SymbolTable venues;
  std::vector<TickRecord> ticks;
  std::vector<BookRecord> books;
  std::int64_t rows = 0;
  std::int64_t batches = 0;
  std::optional<std::tuple<std::int64_t, std::uint64_t>> last;
  bool ordered = true;
  for (;;) {
    auto b = (*stream)->next();
    if (!b.ok()) {
      std::cerr << "krn_l1_read: " << b.status().ToString() << "\n";
      return exitCodeFor(b.status());
    }
    if (!b->has_value()) break;
    const auto& batch = *(*b)->batch;
    arrow::Status st;
    auto check = [&](const RecordHeader& h) {
      const auto k = std::make_tuple(h.tsEventNs, h.providerSeq);
      if (last && k < *last) ordered = false;
      last = k;
    };
    if (kind == RecordKind::Trade) {
      ticks.clear();
      st = decodeTicks(batch, kind, symbols, venues, ticks);
      for (const auto& t : ticks) check(t.header);
    } else {
      books.clear();
      st = decodeBookEvents(batch, symbols, venues, books);
      for (const auto& r : books) check(r.header);
    }
    if (!st.ok()) {
      std::cerr << "krn_l1_read: canonical decode refused a batch: " << st.ToString() << "\n";
      return kFinding;
    }
    rows += batch.num_rows();
    ++batches;
  }
  std::cout << "read     : " << rows << " row(s) in " << batches
            << " batch(es), every batch decoded canonically\n"
            << "order    : " << (ordered ? "(ts_event, provider_seq) ascending" : "OUT OF ORDER")
            << "\n";
  if (!ordered) return kFinding;
  if (a.expectRows) {
    const bool match = *a.expectRows == rows;
    std::cout << "expect   : " << *a.expectRows << " -> " << (match ? "MATCH" : "MISMATCH")
              << "\n";
    if (!match) return kFinding;
  }
  return kClean;
}
