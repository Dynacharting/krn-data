// krn_shim_sql_lint's check (ENC-1772). Chart-fill SPEC §2.2 I1, D-d;
// data-layer D2. Every D2 forbidden construct is rejected and NAMED; the
// statements the store and the planner actually send pass.

#include "krn/data/ClickHouseNative.hpp"
#include "krn/data/L1Select.hpp"
#include "krn/data/SqlLint.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <string>
#include <vector>

using namespace krn::data;

namespace {

const std::string kWhere =
    " FROM krn.trades WHERE symbol IN ('NVDA')"
    " AND ts_event >= fromUnixTimestamp64Nano(toInt64(1000), 'UTC')"
    " AND ts_event < fromUnixTimestamp64Nano(toInt64(2000), 'UTC')";

// Rejected, and some violation names `construct` (case-sensitive substring).
::testing::AssertionResult rejectsAs(const std::string& sql, const std::string& construct) {
  const auto v = SqlLint::check(sql);
  if (v.empty()) return ::testing::AssertionFailure() << "PASSED the lint: " << sql;
  for (const auto& x : v) {
    if (x.construct.find(construct) != std::string::npos) {
      return ::testing::AssertionSuccess();
    }
  }
  return ::testing::AssertionFailure() << "rejected, but not as '" << construct
                                       << "': " << SqlLint::describe(v);
}

std::vector<std::string> lines(const std::string& path) {
  std::ifstream in(path);
  EXPECT_TRUE(in.good()) << "cannot read " << path;
  std::vector<std::string> out;
  std::string l;
  while (std::getline(in, l)) {
    if (l.find_first_not_of(" \t\r") != std::string::npos) out.push_back(l);
  }
  return out;
}

}  // namespace

// ---- the acceptance: each D2 forbidden construct is rejected ---------------

TEST(SqlLint, RejectsAnAggregateFunction) {
  EXPECT_TRUE(rejectsAs("SELECT avg(price)" + kWhere, "aggregate function 'avg'"));
  EXPECT_TRUE(rejectsAs("SELECT count()" + kWhere, "aggregate function 'count'"));
  // ClickHouse combinators over a listed base are aggregates too.
  EXPECT_TRUE(rejectsAs("SELECT sumIf(size, size > 1)" + kWhere, "aggregate function 'sumIf'"));
  EXPECT_TRUE(rejectsAs("SELECT argMinState(price, ts_event)" + kWhere,
                        "aggregate function 'argMinState'"));
}

TEST(SqlLint, RejectsAWindowFunction) {
  EXPECT_TRUE(rejectsAs("SELECT price, avg(price) OVER (ORDER BY ts_event)" + kWhere,
                        "window function (OVER)"));
  EXPECT_TRUE(rejectsAs("SELECT lagInFrame(price)" + kWhere, "window function 'lagInFrame'"));
  EXPECT_TRUE(rejectsAs("SELECT exponentialTimeDecayedAvg(10)(price, ts_event)" + kWhere,
                        "window function"));
}

TEST(SqlLint, RejectsGroupBy) {
  EXPECT_TRUE(rejectsAs("SELECT symbol" + kWhere + " GROUP BY symbol", "GROUP BY"));
  EXPECT_TRUE(rejectsAs("SELECT symbol" + kWhere + " HAVING symbol = 'NVDA'", "HAVING"));
}

TEST(SqlLint, RejectsTimeBucketing) {
  EXPECT_TRUE(rejectsAs("SELECT toStartOfMinute(ts_event)" + kWhere,
                        "time bucketing 'toStartOfMinute'"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " AND intDiv(provider_seq, 60) = 3",
                        "time bucketing 'intDiv'"));
  EXPECT_TRUE(rejectsAs("SELECT toStartOfInterval(ts_event, INTERVAL 5 MINUTE)" + kWhere,
                        "time bucketing"));
  EXPECT_TRUE(rejectsAs("SELECT date_trunc('minute', ts_event)" + kWhere, "time bucketing"));
}

TEST(SqlLint, RejectsAProjectionExpression) {
  EXPECT_TRUE(rejectsAs("SELECT price * size" + kWhere, "expression operator '*'"));
  EXPECT_TRUE(rejectsAs("SELECT price + 0" + kWhere, "expression operator '+'"));
  EXPECT_TRUE(rejectsAs("SELECT abs(price)" + kWhere, "function 'abs' (an expression)"));
  EXPECT_TRUE(rejectsAs("SELECT *" + kWhere, "* (not a bare column list)"));
}

TEST(SqlLint, RejectsAComputedColumn) {
  EXPECT_TRUE(rejectsAs("SELECT price AS px" + kWhere, "computed column (AS)"));
  EXPECT_TRUE(rejectsAs("SELECT price, 1" + kWhere, "constant in the projection"));
  // A column the canonical schema does not have (an ALIAS / MATERIALIZED
  // column would be one) is not a bare L1 column.
  EXPECT_TRUE(rejectsAs("SELECT notional" + kWhere, "column 'notional'"));
}

TEST(SqlLint, RejectsLimit) {
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " LIMIT 1000", "LIMIT"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " LIMIT 10 OFFSET 5", "LIMIT"));
}

// ---- and what could carry one past a scan ----------------------------------

TEST(SqlLint, RejectsShapesThatCouldHideComputation) {
  EXPECT_TRUE(rejectsAs("SELECT price FROM (SELECT price FROM krn.trades) WHERE symbol = 'a'",
                        "subquery"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " -- x", "comment"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " /* avg */", "comment"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + "; SELECT 1", "statement separator"));
  EXPECT_TRUE(rejectsAs("SELECT `price`" + kWhere, "quoted identifier"));
  EXPECT_TRUE(rejectsAs("WITH 1 AS x SELECT price" + kWhere, "WITH clause"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.trades JOIN krn.book_events USING (symbol)",
                        "JOIN"));
  EXPECT_TRUE(rejectsAs("SELECT DISTINCT price" + kWhere, "DISTINCT"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.trades FINAL WHERE symbol = 'a'", "FINAL"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " UNION ALL SELECT price" + kWhere,
                        "set operation"));
}

TEST(SqlLint, RejectsSelectionOnAnythingButTheKey) {
  // Lossless or not, only symbol / ts_event / provider_seq reach L1 (I1).
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " AND price > 100", "predicate on 'price'"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " OR symbol = 'MSFT'",
                        "not a permitted selection"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.trades WHERE symbol IN ('NVDA') "
                        "AND ts_event >= now()",
                        "function 'now'"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.trades WHERE symbol IN ('NVDA') "
                        "AND ts_event >= 5",
                        "not a permitted selection"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " ORDER BY price", "physical sort key"));
  EXPECT_TRUE(rejectsAs("SELECT price" + kWhere + " SETTINGS max_memory_usage = 0",
                        "max_block_size"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.bars WHERE symbol = 'a'", "table 'bars'"));
  // Only the pinned database: a `trades` elsewhere may be a view (review finding).
  EXPECT_TRUE(rejectsAs("SELECT price FROM system.trades WHERE provider_seq < 10",
                        "database 'system'"));
  EXPECT_TRUE(SqlLint::check("SELECT price FROM other.trades WHERE symbol = 'a'", "other").empty());
  EXPECT_FALSE(SqlLint::check("SELECT price FROM krn.trades WHERE symbol = 'a'", "other").empty());
  EXPECT_TRUE(rejectsAs("", "empty statement"));
  EXPECT_TRUE(rejectsAs("SELECT price FROM krn.trades WHERE symbol = 'unterminated",
                        "unterminated string"));
}

// The vocabulary is the server-derived list, not a recollection: every name in
// data/schema/clickhouse_aggregates.txt, called, is rejected and named as an
// aggregate, or as a window function for the window-only names the server also
// lists (dense_rank, first_value, exponentialTimeDecayed*).
TEST(SqlLint, EveryAggregateInTheServerVocabularyIsNamed) {
  std::ifstream in(std::string(KRN_DATA_SCHEMA_DIR) + "/clickhouse_aggregates.txt");
  ASSERT_TRUE(in.good());
  std::string name;
  std::size_t n = 0;
  while (std::getline(in, name)) {
    if (name.empty() || name[0] == '#') continue;
    ++n;
    const std::string sql = "SELECT " + name + "(price)" + kWhere;
    EXPECT_TRUE(rejectsAs(sql, "aggregate function '" + name + "'") ||
                rejectsAs(sql, "window function '" + name + "'"))
        << name << ": " << SqlLint::describe(SqlLint::check(sql));
  }
  EXPECT_GT(n, 100u) << "the aggregate vocabulary read back nearly empty";
}

// ---- what is sent passes ----------------------------------------------------

TEST(SqlLint, TheStoresOwnStatementsPass) {
  Selection s;
  s.symbols = {"NVDA", "x' OR 1=1 --", "a\\b"};
  s.range = {-5, 2000};
  for (RecordKind k : {RecordKind::Trade, RecordKind::BookEvent}) {
    s.kind = k;
    for (std::vector<std::string> cols :
         {std::vector<std::string>{}, std::vector<std::string>{"price", "ts_event"}}) {
      s.columns = cols;
      auto schema = projectedSchema(k, cols);
      ASSERT_TRUE(schema.ok());
      auto sql = selectSql("krn", s, **schema, 65536);
      ASSERT_TRUE(sql.ok());
      EXPECT_TRUE(SqlLint::check(*sql).empty()) << SqlLint::describe(SqlLint::check(*sql));
    }
  }
  for (const char* kind : {"trades", "book_events"}) {
    const auto sql = native::ingestWindowsSql("krn", "a'b", kind);
    EXPECT_TRUE(SqlLint::check(sql).empty()) << SqlLint::describe(SqlLint::check(sql));
  }
}

TEST(SqlLint, CleanFixturePassesAndForbiddenFixtureIsRejectedLineByLine) {
  const auto clean = lines(std::string(KRN_DATA_SQL_LINT_FIXTURE_DIR) + "/clean.sql");
  ASSERT_FALSE(clean.empty());
  for (const auto& l : clean) {
    EXPECT_TRUE(SqlLint::check(l).empty()) << SqlLint::describe(SqlLint::check(l));
  }
  const auto bad = lines(std::string(KRN_DATA_SQL_LINT_FIXTURE_DIR) + "/forbidden.sql");
  ASSERT_GE(bad.size(), 20u);
  for (const auto& l : bad) EXPECT_FALSE(SqlLint::check(l).empty()) << l;
}
