// The L1 SELECT renderer (ENC-1771, moved out of ClickHouseL1Store.cpp by
// ENC-1772 so the planner and the lint render without clickhouse-cpp).
// Design: L1Select.hpp.

#include "krn/data/L1Select.hpp"

#include "krn/data/ClickHouseHttp.hpp"  // ch::sqlQuote — one escaper, not two
#include "krn/data/Schema.hpp"

#include <sstream>
#include <unordered_set>

namespace krn::data {

std::optional<std::string_view> l1KindName(RecordKind kind) noexcept {
  switch (kind) {
    case RecordKind::Trade:     return std::string_view{"trades"};
    case RecordKind::BookEvent: return std::string_view{"book_events"};
    case RecordKind::Quote:         // no table: commented out of the DDL
    case RecordKind::BookSnapshot:  // never read for fill (Q11, ENC-1757)
      return std::nullopt;
  }
  return std::nullopt;
}

std::string tsLiteral(std::int64_t ns) {
  return "fromUnixTimestamp64Nano(toInt64(" + std::to_string(ns) + "), 'UTC')";
}

arrow::Status checkIdentifier(std::string_view name) {
  auto alpha = [](char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
  };
  auto digit = [](char c) { return c >= '0' && c <= '9'; };
  if (name.empty() || !alpha(name.front())) {
    return arrow::Status::Invalid("'", std::string(name), "' is not a SQL identifier");
  }
  for (char c : name) {
    if (!alpha(c) && !digit(c)) {
      return arrow::Status::Invalid("'", std::string(name), "' is not a SQL identifier");
    }
  }
  return arrow::Status::OK();
}

arrow::Result<std::shared_ptr<arrow::Schema>> projectedSchema(
    RecordKind kind, const std::vector<std::string>& columns) {
  auto full = schemaFor(kind);
  if (!full) return arrow::Status::Invalid("no canonical schema for this record kind");
  if (columns.empty()) return full;
  std::unordered_set<std::string> want;
  for (const auto& c : columns) {
    if (full->GetFieldIndex(c) < 0) {
      return arrow::Status::Invalid("column '", c, "' is not in the ", full->ToString(false),
                                    " schema");
    }
    if (!want.insert(c).second) {
      return arrow::Status::Invalid("column '", c, "' is named twice");
    }
  }
  arrow::FieldVector fields;
  for (const auto& f : full->fields()) {
    if (want.count(f->name()) != 0) fields.push_back(f);
  }
  return arrow::schema(std::move(fields), full->metadata());
}

arrow::Result<std::string> selectSql(std::string_view database, const Selection& sel,
                                     const arrow::Schema& schema,
                                     std::uint64_t blockRows) {
  ARROW_RETURN_NOT_OK(checkIdentifier(database));
  const auto table = l1KindName(sel.kind);
  if (!table) {
    return arrow::Status::Invalid("record kind ", static_cast<int>(sel.kind),
                                  " has no L1 table a read may select");
  }
  if (sel.symbols.empty()) return arrow::Status::Invalid("a selection names no symbol");
  if (sel.range.toNs <= sel.range.fromNs) {
    return arrow::Status::Invalid("an empty or inverted range [", sel.range.fromNs, ", ",
                                  sel.range.toNs, ")");
  }
  if (schema.num_fields() == 0) return arrow::Status::Invalid("a projection of no columns");
  if (blockRows == 0) return arrow::Status::Invalid("max_block_size of 0");
  std::ostringstream q;
  q << "SELECT ";
  for (int i = 0; i < schema.num_fields(); ++i) {
    ARROW_RETURN_NOT_OK(checkIdentifier(schema.field(i)->name()));
    q << (i ? ", " : "") << schema.field(i)->name();
  }
  q << " FROM " << database << "." << *table << " WHERE symbol IN (";
  for (std::size_t i = 0; i < sel.symbols.size(); ++i) {
    if (sel.symbols[i].empty()) return arrow::Status::Invalid("an empty symbol");
    q << (i ? ", " : "") << ch::sqlQuote(sel.symbols[i]);
  }
  q << ") AND ts_event >= " << tsLiteral(sel.range.fromNs)
    << " AND ts_event < " << tsLiteral(sel.range.toNs)
    << " ORDER BY symbol, ts_event, provider_seq"
    << " SETTINGS max_block_size = " << blockRows;
  return q.str();
}

}  // namespace krn::data
