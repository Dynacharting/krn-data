// krn_mbo_trades_check — the light D-i check (ENC-1777): for one (symbol,
// day), trades derived from the MBO executions in book_events against the
// `trades` table, both read out of L1 through ClickHouseL1Store and both
// turned into ObTradeEvents by krn-common's RecordAdapter
// (MboTradesCheck.hpp says how they are matched).
//
//   krn_mbo_trades_check --symbol S --day YYYYMMDD [--native HOST:PORT]
//                        [--tolerance-ns N] [--show N]
//
// It prints a report (counts, volume, the three match passes, the unmatched
// rows, the minute bars). Light by ruling (chart fill SPEC D-i): it gates
// nothing, so a difference is reported, not failed on.
//
// Exit: 0 ran, 2 could not run (no server, bad arguments, a table not
// complete for the day).

#include "krn/data/DatabentoCsv.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/MboTradesCheck.hpp"
#include "krn/data/ReplaySource.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/Verdict.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <tuple>
#include <type_traits>
#include <vector>

namespace {

using namespace krn::data;
namespace mt = krn::data::mbotrades;

constexpr int kRan = 0;
constexpr int kCouldNotRun = 2;

struct Args {
  std::optional<std::string> native;
  std::string symbol;
  std::uint32_t day = 0;
  std::int64_t toleranceNs = 1'000'000;   // 1 ms
  std::size_t show = 20;
};

template <typename T>
bool parseNum(const char* s, T& out) {
  const auto* end = s + std::strlen(s);
  auto [p, ec] = std::from_chars(s, end, out);
  return ec == std::errc{} && p == end && end != s;
}

void usage() {
  std::cerr << "usage: krn_mbo_trades_check --symbol S --day YYYYMMDD [--native HOST:PORT]\n"
               "                            [--tolerance-ns N] [--show N]\n"
               "exit: 0 ran (a report, never a gate), 2 could not run\n";
}

bool parseArgs(int argc, char** argv, Args& a) {
  for (int i = 1; i < argc; ++i) {
    const std::string f = argv[i];
    if (i + 1 >= argc) {
      std::cerr << "krn_mbo_trades_check: " << f << " needs a value\n";
      return false;
    }
    const char* v = argv[++i];
    if (f == "--native") {
      a.native = v;
    } else if (f == "--symbol") {
      a.symbol = v;
    } else if (f == "--day") {
      if (!parseNum(v, a.day)) return false;
    } else if (f == "--tolerance-ns") {
      if (!parseNum(v, a.toleranceNs) || a.toleranceNs < 0) return false;
    } else if (f == "--show") {
      if (!parseNum(v, a.show)) return false;
    } else {
      std::cerr << "krn_mbo_trades_check: unknown flag " << f << "\n";
      return false;
    }
  }
  return !a.symbol.empty() && a.day != 0;
}

const char* aggName(krn::Aggressor a) {
  switch (a) {
    case krn::Aggressor::Buy: return "B";
    case krn::Aggressor::Sell: return "S";
    default: return "N";
  }
}

std::string px(std::int64_t fixed) {
  std::ostringstream o;
  o << std::fixed << std::setprecision(4)
    << static_cast<double>(fixed) / static_cast<double>(krn::feed::kRecordPriceScale);
  return o.str();
}

// Reads every row of (symbol, kind, range), handing each decoded batch to `f`.
template <typename Rec, typename F>
arrow::Status readAll(const ClickHouseL1Store& store, const std::string& symbol,
                      RecordKind kind, TimeRange range, F&& f) {
  ARROW_ASSIGN_OR_RAISE(auto c, store.isComplete(symbol, kind, range));
  ARROW_RETURN_NOT_OK(completenessRefusal(symbol, kind, range, c));
  Selection sel;
  sel.symbols = {symbol};
  sel.range = range;
  sel.kind = kind;
  ARROW_ASSIGN_OR_RAISE(auto stream, store.select(sel));
  SymbolTable symbols;
  SymbolTable venues;
  std::vector<Rec> rows;
  for (;;) {
    ARROW_ASSIGN_OR_RAISE(auto b, stream->next());
    if (!b) break;
    rows.clear();
    if constexpr (std::is_same_v<Rec, TickRecord>) {
      ARROW_RETURN_NOT_OK(decodeTicks(*b->batch, kind, symbols, venues, rows));
    } else {
      ARROW_RETURN_NOT_OK(decodeBookEvents(*b->batch, symbols, venues, rows));
    }
    for (const auto& r : rows) f(r);
  }
  return arrow::Status::OK();
}

void printRows(const char* title, const std::vector<mt::Trade>& rows, std::size_t show) {
  std::cout << title << ": " << rows.size() << "\n";
  for (std::size_t i = 0; i < rows.size() && i < show; ++i) {
    const auto& t = rows[i];
    std::cout << "  ts=" << t.tsNs << " px=" << px(t.price) << " size=" << t.size
              << " aggr=" << aggName(t.aggressor)
              << (t.withRestingOrder ? " (F)" : "") << "\n";
  }
}

}  // namespace

int main(int argc, char** argv) {
  Args a;
  if (!parseArgs(argc, argv, a)) {
    usage();
    return kCouldNotRun;
  }
  TimeRange range;
  range.fromNs = static_cast<std::int64_t>(csv::midnightUtcNs(a.day));
  range.toNs = range.fromNs + 86400000000000LL;

  auto cfg = resolveNativeConfig(a.native);
  if (!cfg.ok()) {
    std::cerr << "krn_mbo_trades_check: " << cfg.status().ToString() << "\n";
    return kCouldNotRun;
  }
  std::cout << "target    : " << cfg->host << ":" << cfg->port << " (" << cfg->how << ")\n"
            << "request   : " << a.symbol << " " << a.day << " [" << range.fromNs << ", "
            << range.toNs << ") ns, near tolerance " << a.toleranceNs << " ns\n";
  const ClickHouseL1Store store(*cfg);

  // MBO side: one venue message = the rows sharing (ts_event, provider_seq),
  // put in a content order so the T/F pairing does not depend on the read.
  std::vector<mt::Trade> mbo;
  std::vector<krn::feed::MboRecord> msg;
  std::uint64_t bookRows = 0, messages = 0;
  auto flush = [&]() {
    if (msg.empty()) return;
    ++messages;
    std::sort(msg.begin(), msg.end(), [](const auto& x, const auto& y) {
      return std::make_tuple(static_cast<int>(x.action), static_cast<int>(x.side),
                             static_cast<int>(x.aggressor), x.price, x.size, x.orderId) <
             std::make_tuple(static_cast<int>(y.action), static_cast<int>(y.side),
                             static_cast<int>(y.aggressor), y.price, y.size, y.orderId);
    });
    for (auto& t : mt::deriveFromMessage(msg, a.symbol)) mbo.push_back(t);
    msg.clear();
  };
  auto st = readAll<BookRecord>(store, a.symbol, RecordKind::BookEvent, range,
                                [&](const BookRecord& r) {
                                  ++bookRows;
                                  auto m = toMboRecord(r);
                                  if (!msg.empty() && (msg.front().tsEventNs != m.tsEventNs ||
                                                       msg.front().providerSeq != m.providerSeq)) {
                                    flush();
                                  }
                                  msg.push_back(m);
                                });
  flush();
  if (!st.ok()) {
    std::cerr << "krn_mbo_trades_check: book_events: " << st.ToString() << "\n";
    return kCouldNotRun;
  }

  std::vector<mt::Trade> table;
  std::uint64_t tradeRows = 0;
  st = readAll<TickRecord>(store, a.symbol, RecordKind::Trade, range, [&](const TickRecord& r) {
    ++tradeRows;
    for (auto& t : mt::fromTradesRow(toTradeRecord(r), a.symbol)) table.push_back(t);
  });
  if (!st.ok()) {
    std::cerr << "krn_mbo_trades_check: trades: " << st.ToString() << "\n";
    return kCouldNotRun;
  }

  std::uint64_t withF = 0;
  for (const auto& t : mbo) withF += t.withRestingOrder ? 1 : 0;
  const auto d = mt::compare(mbo, table, a.toleranceNs);

  std::cout << "book_events rows : " << bookRows << " in " << messages << " messages\n"
            << "trades rows      : " << tradeRows << "\n"
            << "MBO-derived      : " << d.mboTrades << " trades, volume " << d.mboVolume
            << " (" << withF << " with a resting order, i.e. an F)\n"
            << "trades table     : " << d.tableTrades << " trades, volume " << d.tableVolume
            << "\n"
            << "match exact      : " << d.exact << "  (ts_event, price, size, aggressor)\n"
            << "match aggr differ: " << d.aggressorOnly << "  (ts_event, price, size)\n"
            << "match near       : " << d.near << "  (price, size, |dt| <= " << a.toleranceNs
            << " ns; max |dt| " << d.nearMaxAbsDtNs << " ns)\n";
  printRows("only MBO-derived ", d.onlyMbo, a.show);
  printRows("only trades table", d.onlyTable, a.show);
  std::cout << "minute bars      : " << d.barsBoth << " on both sides, " << d.barsEqual
            << " identical (OHLCV + count), " << d.barsOnlyMbo << " only MBO, "
            << d.barsOnlyTable << " only trades\n";
  for (std::size_t i = 0; i < d.barsDiffering.size() && i < a.show; ++i) {
    std::cout << "  differing minute " << d.barsDiffering[i] << "\n";
  }
  return kRan;
}
