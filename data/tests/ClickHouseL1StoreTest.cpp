// ClickHouseL1Store, the parts that can be wrong without a server (ENC-1771):
// the SQL it sends, the native-block -> canonical-batch conversion, the
// ingest_windows rows it feeds the read rule, and the order of its refusals.
// The live read against the stack ClickHouse is krn_l1_read (not a ctest case:
// a test that skips without a server reads like one that passed, ENC-1095).

#include "krn/data/ClickHouseNative.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/Verdict.hpp"

#include <clickhouse/block.h>
#include <clickhouse/columns/date.h>
#include <clickhouse/columns/lowcardinality.h>
#include <clickhouse/columns/numeric.h>
#include <clickhouse/columns/string.h>

#include <gtest/gtest.h>

#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {

using namespace krn::data;
namespace ch = clickhouse;

std::shared_ptr<ch::ColumnDateTime64> ts(std::vector<std::int64_t> v, std::size_t prec = 9) {
  auto c = std::make_shared<ch::ColumnDateTime64>(prec, "UTC");
  for (auto x : v) c->Append(x);
  return c;
}

template <typename Col, typename T>
std::shared_ptr<Col> num(std::vector<T> v) {
  auto c = std::make_shared<Col>();
  for (auto x : v) c->Append(x);
  return c;
}

std::shared_ptr<ch::ColumnLowCardinalityT<ch::ColumnString>> lc(std::vector<std::string> v) {
  auto c = std::make_shared<ch::ColumnLowCardinalityT<ch::ColumnString>>();
  for (const auto& x : v) c->Append(x);
  return c;
}

// A trades block in DDL order, as the native protocol delivers it.
ch::Block tradesBlock(std::uint8_t bookNeutral = 1) {
  ch::Block b;
  b.AppendColumn("ts_event", ts({100, 200, 300}));
  b.AppendColumn("ts_recv", ts({101, 201, 301}));
  b.AppendColumn("provider_seq", num<ch::ColumnUInt64, std::uint64_t>({7, 8, 9}));
  b.AppendColumn("session_id", num<ch::ColumnUInt32, std::uint32_t>({3, 3, 3}));
  b.AppendColumn("symbol", lc({"NVDA", "MSFT", "NVDA"}));
  b.AppendColumn("instrument_id", num<ch::ColumnUInt32, std::uint32_t>({11, 12, 11}));
  b.AppendColumn("venue", lc({"XNAS", "XNAS", "XNAS"}));
  b.AppendColumn("price", num<ch::ColumnInt64, std::int64_t>({-5, 1000000000, 42}));
  b.AppendColumn("size", num<ch::ColumnUInt64, std::uint64_t>({1, 2, 18446744073709551615ULL}));
  b.AppendColumn("aggressor", num<ch::ColumnUInt8, std::uint8_t>({0, 1, 2}));
  b.AppendColumn("book_neutral", num<ch::ColumnUInt8, std::uint8_t>({0, bookNeutral, 0}));
  b.AppendColumn("trade_id", num<ch::ColumnUInt64, std::uint64_t>({55, 56, 57}));
  b.AppendColumn("flags", num<ch::ColumnUInt16, std::uint16_t>({0, 130, 65535}));
  b.RefreshRowCount();
  return b;
}

ch::Block bookBlock() {
  ch::Block b;
  b.AppendColumn("ts_event", ts({10, 20}));
  b.AppendColumn("ts_recv", ts({11, 21}));
  b.AppendColumn("provider_seq", num<ch::ColumnUInt64, std::uint64_t>({1, 2}));
  b.AppendColumn("session_id", num<ch::ColumnUInt32, std::uint32_t>({1, 1}));
  b.AppendColumn("symbol", lc({"NVDA", "NVDA"}));
  b.AppendColumn("instrument_id", num<ch::ColumnUInt32, std::uint32_t>({11, 11}));
  b.AppendColumn("venue", lc({"XNAS", "XNAS"}));
  b.AppendColumn("action", num<ch::ColumnUInt8, std::uint8_t>({0, 2}));
  b.AppendColumn("side", num<ch::ColumnUInt8, std::uint8_t>({1, 2}));
  b.AppendColumn("aggressor", num<ch::ColumnUInt8, std::uint8_t>({0, 0}));
  b.AppendColumn("price", num<ch::ColumnInt64, std::int64_t>({500, 600}));
  b.AppendColumn("size", num<ch::ColumnUInt64, std::uint64_t>({10, 20}));
  b.AppendColumn("order_id", num<ch::ColumnUInt64, std::uint64_t>({900, 901}));
  b.AppendColumn("priority", num<ch::ColumnUInt64, std::uint64_t>({1, 2}));
  b.AppendColumn("depth", num<ch::ColumnUInt16, std::uint16_t>({0, 0}));
  b.AppendColumn("epoch", num<ch::ColumnUInt32, std::uint32_t>({0, 0}));
  b.AppendColumn("flags", num<ch::ColumnUInt16, std::uint16_t>({0, 0}));
  b.RefreshRowCount();
  return b;
}

Selection nvdaTrades() {
  Selection s;
  s.symbols = {"NVDA"};
  s.range = {1000, 2000};
  s.kind = RecordKind::Trade;
  return s;
}

// ---------------------------------------------------------------------------

TEST(ClickHouseL1Store, KindNamesAreTheIngestWindowsKinds) {
  EXPECT_EQ(l1KindName(RecordKind::Trade), "trades");
  EXPECT_EQ(l1KindName(RecordKind::BookEvent), "book_events");
  // No table (quotes), and never read for fill (snapshots, Q11).
  EXPECT_FALSE(l1KindName(RecordKind::Quote).has_value());
  EXPECT_FALSE(l1KindName(RecordKind::BookSnapshot).has_value());
}

TEST(ClickHouseL1Store, SelectSqlIsSelectionOnly) {
  auto schema = native::projectedSchema(RecordKind::Trade, {});
  ASSERT_TRUE(schema.ok());
  auto sql = native::selectSql("krn", nvdaTrades(), **schema, 65536);
  ASSERT_TRUE(sql.ok()) << sql.status().ToString();
  EXPECT_EQ(*sql,
            "SELECT ts_event, ts_recv, provider_seq, session_id, symbol, instrument_id, "
            "venue, price, size, aggressor, book_neutral, trade_id, flags "
            "FROM krn.trades WHERE symbol IN ('NVDA') "
            "AND ts_event >= fromUnixTimestamp64Nano(toInt64(1000), 'UTC') "
            "AND ts_event < fromUnixTimestamp64Nano(toInt64(2000), 'UTC') "
            "ORDER BY symbol, ts_event, provider_seq SETTINGS max_block_size = 65536");
}

TEST(ClickHouseL1Store, SelectSqlQuotesSymbolsAndProjects) {
  Selection s = nvdaTrades();
  s.symbols = {"x' OR 1=1 --", "MSFT"};
  s.kind = RecordKind::BookEvent;
  s.columns = {"price", "ts_event"};  // any order in; schema order out
  auto schema = native::projectedSchema(s.kind, s.columns);
  ASSERT_TRUE(schema.ok());
  auto sql = native::selectSql("krn", s, **schema, 10);
  ASSERT_TRUE(sql.ok());
  EXPECT_NE(sql->find("SELECT ts_event, price FROM krn.book_events"), std::string::npos) << *sql;
  EXPECT_NE(sql->find("symbol IN ('x\\' OR 1=1 --', 'MSFT')"), std::string::npos) << *sql;
}

TEST(ClickHouseL1Store, SelectSqlRefusesMalformedSelections) {
  auto schema = *native::projectedSchema(RecordKind::Trade, {});
  Selection s = nvdaTrades();
  s.symbols.clear();
  EXPECT_TRUE(native::selectSql("krn", s, *schema, 1).status().IsInvalid());
  s = nvdaTrades();
  s.range = {2000, 2000};
  EXPECT_TRUE(native::selectSql("krn", s, *schema, 1).status().IsInvalid());
  s.range = {2000, 1000};
  EXPECT_TRUE(native::selectSql("krn", s, *schema, 1).status().IsInvalid());
  s = nvdaTrades();
  s.kind = RecordKind::BookSnapshot;
  EXPECT_TRUE(native::selectSql("krn", s, *schema, 1).status().IsInvalid());
  s = nvdaTrades();
  s.symbols = {""};
  EXPECT_TRUE(native::selectSql("krn", s, *schema, 1).status().IsInvalid());
  EXPECT_TRUE(native::selectSql("krn; DROP TABLE x", nvdaTrades(), *schema, 1)
                  .status().IsInvalid());
  EXPECT_TRUE(native::selectSql("krn", nvdaTrades(), *schema, 0).status().IsInvalid());
}

TEST(ClickHouseL1Store, ProjectedSchema) {
  auto full = native::projectedSchema(RecordKind::Trade, {});
  ASSERT_TRUE(full.ok());
  EXPECT_TRUE((*full)->Equals(*tradesSchema(), /*check_metadata=*/true));
  auto p = native::projectedSchema(RecordKind::Trade, {"size", "ts_event"});
  ASSERT_TRUE(p.ok());
  ASSERT_EQ((*p)->num_fields(), 2);
  EXPECT_EQ((*p)->field(0)->name(), "ts_event");
  EXPECT_EQ((*p)->field(1)->name(), "size");
  EXPECT_EQ(schemaVersionOf(**p), kSchemaVersion);
  EXPECT_TRUE(native::projectedSchema(RecordKind::Trade, {"action"}).status().IsInvalid());
  EXPECT_TRUE(native::projectedSchema(RecordKind::Trade, {"size", "size"}).status().IsInvalid());
}

TEST(ClickHouseL1Store, TradesBlockBecomesACanonicalBatch) {
  auto batch = native::blockToBatch(tradesBlock(), tradesSchema());
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  EXPECT_TRUE((*batch)->schema()->Equals(*tradesSchema(), true));
  SymbolTable symbols, venues;
  std::vector<TickRecord> out;
  ASSERT_TRUE(decodeTicks(**batch, RecordKind::Trade, symbols, venues, out).ok());
  ASSERT_EQ(out.size(), 3u);
  EXPECT_EQ(out[0].header.tsEventNs, 100);
  EXPECT_EQ(out[2].header.tsRecvNs, 301);
  EXPECT_EQ(out[1].header.providerSeq, 8u);
  EXPECT_EQ(out[1].header.instrumentId, 12u);
  EXPECT_EQ(symbols.name(out[0].header.symbolId), "NVDA");
  EXPECT_EQ(symbols.name(out[1].header.symbolId), "MSFT");
  EXPECT_EQ(out[0].header.symbolId, out[2].header.symbolId);
  EXPECT_EQ(venues.name(out[2].header.venueId), "XNAS");
  EXPECT_EQ(out[0].price, -5);
  EXPECT_EQ(out[2].size, 18446744073709551615ULL);
  EXPECT_EQ(out[1].bookNeutral, true);
  EXPECT_EQ(out[0].bookNeutral, false);
  EXPECT_EQ(out[2].flags, 65535);
}

TEST(ClickHouseL1Store, BookBlockBecomesACanonicalBatch) {
  auto batch = native::blockToBatch(bookBlock(), bookEventsSchema());
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  SymbolTable symbols, venues;
  std::vector<BookRecord> out;
  ASSERT_TRUE(decodeBookEvents(**batch, symbols, venues, out).ok());
  ASSERT_EQ(out.size(), 2u);
  EXPECT_EQ(out[1].price, 600);
  EXPECT_EQ(out[1].orderId, 901u);
}

TEST(ClickHouseL1Store, BlockConversionRefusesWhatIsNotCanonical) {
  // book_neutral outside {0, 1}.
  EXPECT_TRUE(native::blockToBatch(tradesBlock(2), tradesSchema()).status().IsInvalid());
  // A trades block read as book events: column names differ.
  EXPECT_FALSE(native::blockToBatch(tradesBlock(), bookEventsSchema()).ok());
  // DateTime64 at millisecond precision is not ts_event.
  {
    auto b = tradesBlock();
    ch::Block m;
    for (std::size_t i = 0; i < b.GetColumnCount(); ++i) {
      m.AppendColumn(b.GetColumnName(i), i == 0 ? ts({100, 200, 300}, 3) : b[i]);
    }
    m.RefreshRowCount();
    EXPECT_TRUE(native::blockToBatch(m, tradesSchema()).status().IsInvalid());
  }
  // price as UInt64 instead of Int64.
  {
    auto b = tradesBlock();
    ch::Block m;
    for (std::size_t i = 0; i < b.GetColumnCount(); ++i) {
      m.AppendColumn(b.GetColumnName(i),
                     b.GetColumnName(i) == "price"
                         ? std::static_pointer_cast<ch::Column>(
                               num<ch::ColumnUInt64, std::uint64_t>({1, 2, 3}))
                         : b[i]);
    }
    m.RefreshRowCount();
    EXPECT_TRUE(native::blockToBatch(m, tradesSchema()).status().IsInvalid());
  }
  // An empty ticker.
  {
    auto b = tradesBlock();
    ch::Block m;
    for (std::size_t i = 0; i < b.GetColumnCount(); ++i) {
      m.AppendColumn(b.GetColumnName(i),
                     b.GetColumnName(i) == "symbol"
                         ? std::static_pointer_cast<ch::Column>(lc({"NVDA", "", "NVDA"}))
                         : b[i]);
    }
    m.RefreshRowCount();
    EXPECT_TRUE(native::blockToBatch(m, tradesSchema()).status().IsInvalid());
  }
  // A zero-row block is the stream's to skip, not a batch.
  EXPECT_TRUE(native::blockToBatch(ch::Block{}, tradesSchema()).status().IsInvalid());
}

TEST(ClickHouseL1Store, ProjectedBlockMatchesProjectedSchema) {
  auto schema = *native::projectedSchema(RecordKind::Trade, {"ts_event", "price"});
  ch::Block b;
  b.AppendColumn("ts_event", ts({5, 6}));
  b.AppendColumn("price", num<ch::ColumnInt64, std::int64_t>({7, 8}));
  b.RefreshRowCount();
  auto batch = native::blockToBatch(b, schema);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  EXPECT_EQ((*batch)->num_columns(), 2);
  EXPECT_EQ((*batch)->num_rows(), 2);
}

// ---------------------------------------------------------------------------
// isComplete(kind): the rows go to THE rule unchanged.

ch::Block windowsBlock(std::vector<std::int64_t> from, std::vector<std::int64_t> to,
                       std::vector<std::uint8_t> state, std::vector<std::int64_t> upd) {
  ch::Block b;
  b.AppendColumn("from_ts", ts(from));
  b.AppendColumn("to_ts", ts(to));
  b.AppendColumn("state", num<ch::ColumnUInt8, std::uint8_t>(state));
  b.AppendColumn("updated_at", ts(upd, 3));
  b.RefreshRowCount();
  return b;
}

TEST(ClickHouseL1Store, IngestWindowsSqlIsAKeyPrefixSelection) {
  EXPECT_EQ(native::ingestWindowsSql("krn", "NVDA", "trades"),
            "SELECT from_ts, to_ts, state, updated_at FROM krn.ingest_windows "
            "WHERE symbol = 'NVDA' AND kind = 'trades'");
  EXPECT_EQ(native::ingestWindowsSql("krn", "a'b", "book_events"),
            "SELECT from_ts, to_ts, state, updated_at FROM krn.ingest_windows "
            "WHERE symbol = 'a\\'b' AND kind = 'book_events'");
}

TEST(ClickHouseL1Store, IngestWindowRowsFeedTheReadRule) {
  std::vector<IngestWindowRow> rows;
  // [0,100) complete; [100,200) complete then re-opened (newest state=0).
  ASSERT_TRUE(native::appendIngestWindowRows(
                  windowsBlock({0, 100, 100}, {100, 200, 200}, {1, 1, 0}, {1, 2, 3}), rows)
                  .ok());
  ASSERT_EQ(rows.size(), 3u);
  EXPECT_EQ(rows[2].state, 0);
  EXPECT_EQ(rows[2].updatedAtMs, 3);

  auto inside = isComplete(rows, 10, 90);
  EXPECT_TRUE(inside.complete);
  auto across = isComplete(rows, 50, 150);
  EXPECT_FALSE(across.complete);
  ASSERT_TRUE(across.gap.has_value());
  EXPECT_EQ(across.gap->fromNs, 100);

  // Never ingested: no rows at all is incomplete, never vacuously complete.
  auto none = isComplete(std::vector<IngestWindowRow>{}, 0, 1);
  EXPECT_FALSE(none.complete);
  EXPECT_EQ(none.resolved, 0u);
}

TEST(ClickHouseL1Store, IngestWindowRowsCheckTheirTypes) {
  std::vector<IngestWindowRow> rows;
  // updated_at at nanosecond precision would be read as milliseconds.
  ch::Block wrong;
  wrong.AppendColumn("from_ts", ts({0}));
  wrong.AppendColumn("to_ts", ts({1}));
  wrong.AppendColumn("state", num<ch::ColumnUInt8, std::uint8_t>({1}));
  wrong.AppendColumn("updated_at", ts({1}, 9));
  wrong.RefreshRowCount();
  EXPECT_TRUE(native::appendIngestWindowRows(wrong, rows).IsInvalid());
  ch::Block renamed;
  renamed.AppendColumn("to_ts", ts({1}));
  renamed.AppendColumn("from_ts", ts({0}));
  renamed.AppendColumn("state", num<ch::ColumnUInt8, std::uint8_t>({1}));
  renamed.AppendColumn("updated_at", ts({1}, 3));
  renamed.RefreshRowCount();
  EXPECT_TRUE(native::appendIngestWindowRows(renamed, rows).IsInvalid());
}

TEST(ClickHouseL1Store, IncompleteVerdictsAreRefusedAsFindings) {
  // The verdicts select() turns into refusals, built through THE rule from
  // the rows the store would have selected.
  std::vector<IngestWindowRow> rows;
  ASSERT_TRUE(native::appendIngestWindowRows(
                  windowsBlock({0, 100}, {100, 200}, {1, 0}, {1, 2}), rows).ok());
  const TimeRange held{10, 90}, beyond{150, 300}, over{50, 150};
  EXPECT_TRUE(completenessRefusal("NVDA", RecordKind::Trade, held,
                                  isComplete(rows, held.fromNs, held.toNs)).ok());

  auto never = completenessRefusal("NVDA", RecordKind::Trade, held,
                                   isComplete(std::vector<IngestWindowRow>{}, 10, 90));
  ASSERT_FALSE(never.ok());
  EXPECT_TRUE(isFinding(never));
  EXPECT_EQ(exitCodeFor(never), 1);
  EXPECT_NE(never.message().find("never ingested"), std::string::npos) << never.message();

  auto notCovered = completenessRefusal("NVDA", RecordKind::BookEvent, beyond,
                                        isComplete(rows, beyond.fromNs, beyond.toNs));
  ASSERT_FALSE(notCovered.ok());
  EXPECT_TRUE(isFinding(notCovered));
  EXPECT_NE(notCovered.message().find("book_events"), std::string::npos);
  EXPECT_NE(notCovered.message().find("first uncovered [150, 300)"), std::string::npos)
      << notCovered.message();

  // Straddling the re-opened window: the gap starts where coverage stops.
  auto straddle = completenessRefusal("NVDA", RecordKind::Trade, over,
                                      isComplete(rows, over.fromNs, over.toNs));
  ASSERT_FALSE(straddle.ok());
  EXPECT_NE(straddle.message().find("first uncovered [100, 150)"), std::string::npos)
      << straddle.message();

  // Every recorded window re-opened: a re-ingest in flight.
  std::vector<IngestWindowRow> inflight;
  ASSERT_TRUE(native::appendIngestWindowRows(
                  windowsBlock({0, 0}, {100, 100}, {1, 0}, {1, 2}), inflight).ok());
  auto reopened = completenessRefusal("NVDA", RecordKind::Trade, held,
                                      isComplete(inflight, held.fromNs, held.toNs));
  ASSERT_FALSE(reopened.ok());
  EXPECT_NE(reopened.message().find("re-ingest in flight"), std::string::npos);
}

// ---------------------------------------------------------------------------
// Refusal order against a server that is not there (127.0.0.1:1 refuses).

ClickHouseL1Store::Config deadServer() {
  ClickHouseL1Store::Config c;
  c.host = "127.0.0.1";
  c.port = 1;
  return c;
}

TEST(ClickHouseL1Store, NoServerIsCouldNotRunNeverAVerdict) {
  const ClickHouseL1Store store(deadServer());
  EXPECT_EQ(store.name(), "clickhouse-l1");
  auto c = store.isComplete("NVDA", RecordKind::Trade, {0, 1});
  ASSERT_FALSE(c.ok());
  EXPECT_TRUE(c.status().IsIOError()) << c.status().ToString();
  EXPECT_EQ(exitCodeFor(c.status()), 2);
  auto s = store.select(nvdaTrades());
  ASSERT_FALSE(s.ok());
  EXPECT_EQ(exitCodeFor(s.status()), 2) << s.status().ToString();
}

TEST(ClickHouseL1Store, MalformedSelectionIsRefusedBeforeAnyConnection) {
  const ClickHouseL1Store store(deadServer());
  Selection s = nvdaTrades();
  s.range = {5, 5};
  auto r = store.select(s);
  ASSERT_FALSE(r.ok());
  EXPECT_TRUE(r.status().IsInvalid()) << r.status().ToString();
  EXPECT_FALSE(isFinding(r.status()));
  EXPECT_TRUE(store.isComplete("NVDA", RecordKind::Quote, {0, 1}).status().IsInvalid());
}

// ---------------------------------------------------------------------------

struct EnvGuard {
  explicit EnvGuard(std::vector<std::string> names) : names_(std::move(names)) {
    for (const auto& n : names_) {
      const char* v = std::getenv(n.c_str());
      saved_.emplace_back(v ? std::optional<std::string>(v) : std::nullopt);
      ::unsetenv(n.c_str());
    }
  }
  ~EnvGuard() {
    for (std::size_t i = 0; i < names_.size(); ++i) {
      if (saved_[i]) ::setenv(names_[i].c_str(), saved_[i]->c_str(), 1);
      else ::unsetenv(names_[i].c_str());
    }
  }
  std::vector<std::string> names_;
  std::vector<std::optional<std::string>> saved_;
};

TEST(ClickHouseL1Store, ResolveNativeConfigPrecedence) {
  EnvGuard g({"CH_NATIVE_PORT", "STACK_PORT_OFFSET"});
  auto d = resolveNativeConfig(std::nullopt);
  ASSERT_TRUE(d.ok());
  EXPECT_EQ(d->port, 9000);
  EXPECT_EQ(d->database, kL1Database);

  ::setenv("STACK_PORT_OFFSET", "80", 1);
  EXPECT_EQ(resolveNativeConfig(std::nullopt)->port, 9080);
  ::setenv("CH_NATIVE_PORT", "9123", 1);
  EXPECT_EQ(resolveNativeConfig(std::nullopt)->port, 9123);
  auto e = resolveNativeConfig(std::string("db.local:9555"));
  ASSERT_TRUE(e.ok());
  EXPECT_EQ(e->host, "db.local");
  EXPECT_EQ(e->port, 9555);

  // Malformed values refuse; they never fall back to the default port.
  EXPECT_FALSE(resolveNativeConfig(std::string("db.local")).ok());
  EXPECT_FALSE(resolveNativeConfig(std::string("db.local:0")).ok());
  ::setenv("CH_NATIVE_PORT", "90x", 1);
  EXPECT_FALSE(resolveNativeConfig(std::nullopt).ok());
  ::unsetenv("CH_NATIVE_PORT");
  ::setenv("STACK_PORT_OFFSET", "-1", 1);
  EXPECT_FALSE(resolveNativeConfig(std::nullopt).ok());
}

}  // namespace
