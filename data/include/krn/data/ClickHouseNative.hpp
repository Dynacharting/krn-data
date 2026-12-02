#pragma once
//
// The pieces of ClickHouseL1Store that touch clickhouse-cpp types, exposed so
// krn_data_tests can drive them with in-memory blocks and no server (ENC-1771).
//
// THE ONE HEADER IN include/krn/data/ THAT NAMES clickhouse-cpp. Include it
// from ClickHouseL1Store.cpp and from tests, never from a header a consumer of
// IHistoryBackend.hpp would reach: clickhouse-cpp is linked PRIVATE into
// krn_data, so its include path is not on a consumer's.
//
// Every SQL string built here is a projection of bare column names, a WHERE on
// symbol / ts_event (or, for ingest_windows, its key prefix), and an ORDER BY
// on the physical sort key. Nothing else: data-layer D2, IHistoryBackend.hpp.
//

#include <clickhouse/block.h>

#include <arrow/record_batch.h>
#include <arrow/result.h>
#include <arrow/type.h>

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/IngestWindows.hpp"
#include "krn/data/L1Select.hpp"

namespace krn::data::native {

// The SELECT renderer and its helpers live in L1Select.hpp, which names no
// clickhouse-cpp type, so the planner and `krn_shim_sql_lint` render the same
// text the store sends (ENC-1772). Re-exported here under their ENC-1771 names.
using ::krn::data::checkIdentifier;
using ::krn::data::projectedSchema;
using ::krn::data::selectSql;

// The rows `krn::data::isComplete` needs for one (symbol, kind): projection
// plus WHERE on the key prefix, nothing else — the version resolution and the
// coverage test are the caller's (the DDL's own instruction).
std::string ingestWindowsSql(std::string_view database, std::string_view symbol,
                             std::string_view kind);

// Appends one block of `ingestWindowsSql`'s result to `out`. Checks every
// column's name, type and DateTime64 precision rather than trusting position.
arrow::Status appendIngestWindowRows(const clickhouse::Block& block,
                                     std::vector<IngestWindowRow>& out);

// One native block -> one canonical Arrow batch of `schema`. The block's
// columns must be exactly `schema`'s, by name and in order, each of the
// native type its DDL column has (ClickHouse DateTime64(9) -> timestamp(ns,
// UTC); LowCardinality(String) -> the schema's dictionary type; UInt8 ->
// boolean for `book_neutral`, which must be 0 or 1). The batch is Validate()d
// before it is returned. A block of zero rows is Invalid: the stream skips
// those before calling this.
arrow::Result<std::shared_ptr<arrow::RecordBatch>> blockToBatch(
    const clickhouse::Block& block, const std::shared_ptr<arrow::Schema>& schema);

}  // namespace krn::data::native
