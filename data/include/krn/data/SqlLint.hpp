#pragma once
//
// SqlLint — `krn_shim_sql_lint`'s check (ENC-1772). IN THE BUILD.
//
// Design: chart-fill SPEC specs/2026-12-01-chart-fill/SPEC.md §2.2 I1 and D-d;
// data-layer D1, D2; docs/data-layer.md §5.4, §14.1.
//
// ClickHouse selects and krn computes. The only thing an L1 read may push into
// the store is LOSSLESS SELECTION: a WHERE on `symbol`, `ts_event` and
// `provider_seq`, a projection of bare column names, and an ORDER BY on the
// physical sort key. This checks a generated statement against that, and
// rejects anything else.
//
// AN ALLOWLIST, NOT A DENYLIST. A statement passes only if it parses as
// exactly this shape (keywords case-insensitive, identifiers exact):
//
//   SELECT col [, col]...                -- bare columns of the table
//   FROM <db>.<table>                    -- <db> is the pinned database;
//                                        -- trades | book_events | ingest_windows
//   WHERE pred [AND pred]...
//   [ORDER BY symbol, ts_event, provider_seq]          -- event tables only
//   [SETTINGS max_block_size = <unsigned integer>]
//
//   pred, event tables : symbol IN ('s' [, 's']...) | symbol = 's'
//                      | ts_event   <op> fromUnixTimestamp64Nano(toInt64(<int>), 'UTC')
//                      | provider_seq <op> <unsigned integer>
//   pred, ingest_windows: symbol = 's' | kind = 's'
//   <op>               : >= | > | < | <= | =
//
// `ingest_windows` is the completeness read's own statement
// (ClickHouseNative.hpp `ingestWindowsSql`), on its key prefix only.
//
// The forbidden constructs are ALSO named, so a violation says what it found
// rather than only "does not parse": an aggregate function (the server-derived
// vocabulary in data/schema/clickhouse_aggregates.txt, with ClickHouse's
// combinator suffixes), a window function (`OVER`, or a window-only function),
// GROUP BY / HAVING, time bucketing (toStartOf*, intDiv, date_trunc, …),
// an expression or function in the projection list, a computed column (`AS`),
// LIMIT, and the shapes that could carry any of these past a simple scan
// (a subquery, JOIN, UNION, WITH, ARRAY JOIN, a comment, a second statement, a
// quoted identifier). Any statement that does not parse is rejected even when
// none of those names matched.
//

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "krn/data/Schema.hpp"   // kL1Database

namespace krn::data {

struct LintViolation {
  std::string statement;
  std::string construct;   // e.g. "aggregate function 'avg'"
  std::string where;       // e.g. "projection list"
};

class SqlLint {
public:
  // Empty result == clean. Never throws. `database` pins the one database a
  // statement may name (the store's configured one; L1's is kL1Database), so
  // a `trades` in another database (`system.trades`, a view) is rejected.
  static std::vector<LintViolation> check(std::string_view sql,
                                          std::string_view database = kL1Database);

  // One line per violation: `<construct> in <where>: <statement>`.
  static std::string describe(const std::vector<LintViolation>& v);
};

}  // namespace krn::data
