#pragma once
//
// The L1 SELECT renderer (ENC-1771, moved here by ENC-1772). IN THE BUILD.
//
// Design: IHistoryBackend.hpp (what a read may push into the store); chart-fill
// SPEC specs/2026-12-01-chart-fill/SPEC.md §2.2 I1; data-layer D1, D2.
//
// WHY ITS OWN HEADER. `ClickHouseL1Store` sends exactly this text, and the
// planner (L1Planner.hpp) and `krn_shim_sql_lint` (SqlLint.hpp) need the same
// text without clickhouse-cpp, whose headers only ClickHouseNative.hpp may
// name. One renderer, so the lint checks what the wire carries rather than a
// second copy of it.
//
// Every statement rendered here is a projection of bare column names, a WHERE
// on symbol and ts_event, an ORDER BY on the physical sort key and a
// max_block_size setting. Nothing else (SqlLint.hpp is the check).
//

#include <arrow/result.h>
#include <arrow/status.h>
#include <arrow/type.h>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "krn/data/IHistoryBackend.hpp"

namespace krn::data {

// `[A-Za-z_][A-Za-z0-9_]*` or Invalid. The database name is spliced into SQL
// as an identifier, and an identifier cannot be quoted the way a literal is.
arrow::Status checkIdentifier(std::string_view name);

// The event-time literal every L1 statement uses for a ts_event bound:
// `fromUnixTimestamp64Nano(toInt64(<ns>), 'UTC')`. The same shape
// `ingest::rowCount` uses, so a count and a select over one range ask the
// server the same question. It is a constant, not a computation over rows.
std::string tsLiteral(std::int64_t ns);

// The canonical schema of `kind` restricted to `columns`, in schema order,
// with the schema's metadata. Empty `columns` returns `schemaFor(kind)`
// itself. An unknown or repeated name is Invalid.
arrow::Result<std::shared_ptr<arrow::Schema>> projectedSchema(
    RecordKind kind, const std::vector<std::string>& columns);

// The SELECT for `sel` over `schema`'s columns (from projectedSchema).
// Invalid for an empty symbol list, an empty or inverted range, or a kind
// with no readable L1 table.
arrow::Result<std::string> selectSql(std::string_view database, const Selection& sel,
                                     const arrow::Schema& schema,
                                     std::uint64_t blockRows);

}  // namespace krn::data
