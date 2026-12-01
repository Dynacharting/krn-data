// ClickHouseL1Store — the L1 read path over ClickHouse's native protocol
// (ENC-1771). Design: IHistoryBackend.hpp; chart-fill SPEC §2.2 I1, I3, D-l.

#include "krn/data/ClickHouseNative.hpp"
#include "krn/data/IHistoryBackend.hpp"

#include "krn/data/ClickHouseHttp.hpp"  // ch::sqlQuote — one escaper, not two
#include "krn/data/Schema.hpp"
#include "krn/data/Verdict.hpp"

#include <clickhouse/client.h>
#include <clickhouse/columns/date.h>
#include <clickhouse/columns/lowcardinality.h>
#include <clickhouse/columns/numeric.h>
#include <clickhouse/columns/string.h>

#include <arrow/array.h>
#include <arrow/builder.h>

#include <charconv>
#include <cstdlib>
#include <exception>
#include <functional>
#include <limits>
#include <sstream>
#include <unordered_map>
#include <unordered_set>
#include <utility>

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

namespace native {
namespace {

std::string tsLiteral(std::int64_t ns) {
  // The same literal shape `ingest::rowCount` uses, so a count and a select
  // over one range ask the server the same question.
  return "fromUnixTimestamp64Nano(toInt64(" + std::to_string(ns) + "), 'UTC')";
}

arrow::Status colError(std::string_view col, std::string_view what) {
  return arrow::Status::Invalid("ClickHouse block column '", std::string(col), "': ",
                                std::string(what));
}

// Native column -> Arrow array, one function per Arrow type the canonical
// schemas use. Each checks the native column's type before reading it.

template <typename CHCol, typename Builder>
arrow::Result<std::shared_ptr<arrow::Array>> copyNumeric(
    const clickhouse::ColumnRef& col, std::string_view name,
    const std::shared_ptr<arrow::DataType>& type) {
  auto typed = col->As<CHCol>();
  if (!typed) return colError(name, "native type " + col->Type()->GetName() +
                                        " does not match the canonical " +
                                        type->ToString());
  Builder b(type, arrow::default_memory_pool());
  const auto& v = typed->GetWritableData();
  ARROW_RETURN_NOT_OK(b.AppendValues(v.data(), static_cast<std::int64_t>(v.size())));
  std::shared_ptr<arrow::Array> out;
  ARROW_RETURN_NOT_OK(b.Finish(&out));
  return out;
}

arrow::Result<std::shared_ptr<arrow::Array>> copyTimestamp(
    const clickhouse::ColumnRef& col, std::string_view name,
    const std::shared_ptr<arrow::DataType>& type) {
  auto typed = col->As<clickhouse::ColumnDateTime64>();
  if (!typed) return colError(name, "native type " + col->Type()->GetName() +
                                        " is not DateTime64");
  if (typed->GetPrecision() != 9) {
    return colError(name, "DateTime64 precision " +
                              std::to_string(typed->GetPrecision()) +
                              ", the canonical schema is nanoseconds (9)");
  }
  arrow::TimestampBuilder b(type, arrow::default_memory_pool());
  const auto n = typed->Size();
  ARROW_RETURN_NOT_OK(b.Reserve(static_cast<std::int64_t>(n)));
  for (std::size_t i = 0; i < n; ++i) b.UnsafeAppend(typed->At(i));
  std::shared_ptr<arrow::Array> out;
  ARROW_RETURN_NOT_OK(b.Finish(&out));
  return out;
}

arrow::Result<std::shared_ptr<arrow::Array>> copyBool(const clickhouse::ColumnRef& col,
                                                      std::string_view name) {
  auto typed = col->As<clickhouse::ColumnUInt8>();
  if (!typed) return colError(name, "native type " + col->Type()->GetName() +
                                        " is not UInt8 (the DDL's boolean)");
  arrow::BooleanBuilder b(arrow::default_memory_pool());
  const auto n = typed->Size();
  ARROW_RETURN_NOT_OK(b.Reserve(static_cast<std::int64_t>(n)));
  for (std::size_t i = 0; i < n; ++i) {
    const auto v = typed->At(i);
    if (v > 1) return colError(name, "value " + std::to_string(v) + " is not 0 or 1");
    b.UnsafeAppend(v == 1);
  }
  std::shared_ptr<arrow::Array> out;
  ARROW_RETURN_NOT_OK(b.Finish(&out));
  return out;
}

// LowCardinality(String) -> dictionary<IndexType, utf8>. The dictionary is
// built per block from the distinct values the block holds. A LowCardinality
// item's bytes live in the column's own dictionary, so equal items share one
// address: the per-row work is a pointer lookup, and the string comparison
// happens once per distinct value.
template <typename IndexBuilder>
arrow::Result<std::shared_ptr<arrow::Array>> copyDictionary(
    const clickhouse::ColumnRef& col, std::string_view name,
    const std::shared_ptr<arrow::DataType>& type) {
  const auto chType = col->Type()->GetName();
  if (chType != "LowCardinality(String)" && chType != "String") {
    return colError(name, "native type " + chType + " is not LowCardinality(String)");
  }
  using Index = typename IndexBuilder::value_type;
  const auto n = col->Size();
  // byAddress is keyed by (address, length) so a value that is a prefix of
  // another at the same address cannot alias it.
  struct AddrKey {
    const char* p;
    std::size_t n;
    bool operator==(const AddrKey&) const = default;
  };
  struct AddrHash {
    std::size_t operator()(const AddrKey& k) const noexcept {
      return std::hash<const char*>{}(k.p) ^ (k.n * 0x9e3779b97f4a7c15ULL);
    }
  };
  std::unordered_map<AddrKey, Index, AddrHash> byAddress;
  std::unordered_map<std::string, Index> byValue;
  arrow::StringBuilder dict(arrow::default_memory_pool());
  IndexBuilder idx(arrow::default_memory_pool());
  ARROW_RETURN_NOT_OK(idx.Reserve(static_cast<std::int64_t>(n)));
  for (std::size_t i = 0; i < n; ++i) {
    const auto item = col->GetItem(i);
    if (item.type == clickhouse::Type::Void) {
      return colError(name, "row " + std::to_string(i) + " is NULL");
    }
    const std::string_view s = item.AsBinaryData();
    if (s.empty()) {
      // Every column is non-nullable and an empty ticker in L1 is
      // indistinguishable from a provider gap (Schema.hpp): refuse it.
      return colError(name, "row " + std::to_string(i) + " is an empty string");
    }
    const AddrKey ak{s.data(), s.size()};
    Index k;
    if (auto a = byAddress.find(ak); a != byAddress.end()) {
      k = a->second;
    } else {
      std::string owned(s);
      if (auto v = byValue.find(owned); v != byValue.end()) {
        k = v->second;
      } else {
        if (byValue.size() >= static_cast<std::size_t>(std::numeric_limits<Index>::max())) {
          return colError(name, "more distinct values than the index type holds");
        }
        k = static_cast<Index>(byValue.size());
        ARROW_RETURN_NOT_OK(dict.Append(s.data(), static_cast<std::int32_t>(s.size())));
        byValue.emplace(std::move(owned), k);
      }
      byAddress.emplace(ak, k);
    }
    idx.UnsafeAppend(k);
  }
  std::shared_ptr<arrow::Array> indices;
  std::shared_ptr<arrow::Array> dictionary;
  ARROW_RETURN_NOT_OK(idx.Finish(&indices));
  ARROW_RETURN_NOT_OK(dict.Finish(&dictionary));
  return arrow::DictionaryArray::FromArrays(type, indices, dictionary);
}

arrow::Result<std::shared_ptr<arrow::Array>> copyColumn(
    const clickhouse::ColumnRef& col, const arrow::Field& field) {
  const auto& type = field.type();
  const std::string_view name = field.name();
  switch (type->id()) {
    case arrow::Type::TIMESTAMP:
      return copyTimestamp(col, name, type);
    case arrow::Type::BOOL:
      return copyBool(col, name);
    case arrow::Type::UINT8:
      return copyNumeric<clickhouse::ColumnUInt8, arrow::UInt8Builder>(col, name, type);
    case arrow::Type::UINT16:
      return copyNumeric<clickhouse::ColumnUInt16, arrow::UInt16Builder>(col, name, type);
    case arrow::Type::UINT32:
      return copyNumeric<clickhouse::ColumnUInt32, arrow::UInt32Builder>(col, name, type);
    case arrow::Type::UINT64:
      return copyNumeric<clickhouse::ColumnUInt64, arrow::UInt64Builder>(col, name, type);
    case arrow::Type::INT64:
      return copyNumeric<clickhouse::ColumnInt64, arrow::Int64Builder>(col, name, type);
    case arrow::Type::DICTIONARY: {
      const auto& dt = static_cast<const arrow::DictionaryType&>(*type);
      if (dt.value_type()->id() != arrow::Type::STRING) break;
      if (dt.index_type()->id() == arrow::Type::INT32) {
        return copyDictionary<arrow::Int32Builder>(col, name, type);
      }
      if (dt.index_type()->id() == arrow::Type::INT16) {
        return copyDictionary<arrow::Int16Builder>(col, name, type);
      }
      break;
    }
    default:
      break;
  }
  return arrow::Status::NotImplemented("canonical column '", field.name(), "' of type ",
                                       type->ToString(), " has no native conversion");
}

}  // namespace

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

std::string ingestWindowsSql(std::string_view database, std::string_view symbol,
                             std::string_view kind) {
  std::ostringstream q;
  q << "SELECT from_ts, to_ts, state, updated_at FROM " << database
    << ".ingest_windows WHERE symbol = " << ch::sqlQuote(symbol)
    << " AND kind = " << ch::sqlQuote(kind);
  return q.str();
}

arrow::Status appendIngestWindowRows(const clickhouse::Block& block,
                                     std::vector<IngestWindowRow>& out) {
  const char* names[] = {"from_ts", "to_ts", "state", "updated_at"};
  if (block.GetColumnCount() != 4) {
    return arrow::Status::Invalid("ingest_windows block has ", block.GetColumnCount(),
                                  " column(s), expected 4");
  }
  for (std::size_t i = 0; i < 4; ++i) {
    if (block.GetColumnName(i) != names[i]) {
      return arrow::Status::Invalid("ingest_windows block column ", i, " is '",
                                    block.GetColumnName(i), "', expected '", names[i], "'");
    }
  }
  auto from = block[0]->As<clickhouse::ColumnDateTime64>();
  auto to = block[1]->As<clickhouse::ColumnDateTime64>();
  auto state = block[2]->As<clickhouse::ColumnUInt8>();
  auto upd = block[3]->As<clickhouse::ColumnDateTime64>();
  if (!from || !to || !state || !upd) {
    return arrow::Status::Invalid(
        "ingest_windows block types are not DateTime64, DateTime64, UInt8, DateTime64");
  }
  if (from->GetPrecision() != 9 || to->GetPrecision() != 9 || upd->GetPrecision() != 3) {
    return arrow::Status::Invalid(
        "ingest_windows DateTime64 precisions are not (9, 9, 3) as the DDL declares");
  }
  const auto n = block.GetRowCount();
  out.reserve(out.size() + n);
  for (std::size_t r = 0; r < n; ++r) {
    IngestWindowRow w;
    w.fromTsNs = from->At(r);
    w.toTsNs = to->At(r);
    w.state = state->At(r);
    w.updatedAtMs = upd->At(r);
    out.push_back(w);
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

arrow::Result<std::shared_ptr<arrow::RecordBatch>> blockToBatch(
    const clickhouse::Block& block, const std::shared_ptr<arrow::Schema>& schema) {
  const auto rows = block.GetRowCount();
  if (rows == 0) return arrow::Status::Invalid("a block of zero rows");
  if (block.GetColumnCount() != static_cast<std::size_t>(schema->num_fields())) {
    return arrow::Status::Invalid("block has ", block.GetColumnCount(),
                                  " column(s), the projection has ", schema->num_fields());
  }
  arrow::ArrayVector arrays;
  arrays.reserve(static_cast<std::size_t>(schema->num_fields()));
  for (int i = 0; i < schema->num_fields(); ++i) {
    const auto& field = *schema->field(i);
    const auto ci = static_cast<std::size_t>(i);
    if (block.GetColumnName(ci) != field.name()) {
      return arrow::Status::Invalid("block column ", i, " is '", block.GetColumnName(ci),
                                    "', the projection's is '", field.name(), "'");
    }
    if (block[ci]->Size() != rows) {
      return colError(field.name(), "length differs from the block's row count");
    }
    ARROW_ASSIGN_OR_RAISE(auto arr, copyColumn(block[ci], field));
    arrays.push_back(std::move(arr));
  }
  auto batch = arrow::RecordBatch::Make(schema, static_cast<std::int64_t>(rows),
                                        std::move(arrays));
  ARROW_RETURN_NOT_OK(batch->ValidateFull());
  return batch;
}

}  // namespace native

// ===========================================================================
// The store
// ===========================================================================

namespace {

std::unique_ptr<clickhouse::Client> connect(const ClickHouseL1Store::Config& cfg) {
  clickhouse::ClientOptions o;
  o.SetHost(cfg.host)
      .SetPort(cfg.port)
      .SetUser(cfg.user)
      .SetPassword(cfg.password)
      .SetDefaultDatabase(cfg.database)
      // B1 measured the transport uncompressed on loopback (ENC-1485).
      .SetCompressionMethod(clickhouse::CompressionMethod::None)
      .SetPingBeforeQuery(false);
  return std::make_unique<clickhouse::Client>(o);
}

arrow::Status couldNotRun(const ClickHouseL1Store::Config& cfg, const std::exception& e) {
  return arrow::Status::IOError("ClickHouse native ", cfg.host, ":", cfg.port, ": ",
                                e.what());
}

class NativeBlockStream final : public IBlockStream {
 public:
  NativeBlockStream(std::unique_ptr<clickhouse::Client> client,
                    std::shared_ptr<arrow::Schema> schema, const ClickHouseL1Store& store,
                    Selection sel)
      : client_(std::move(client)), schema_(std::move(schema)), store_(store),
        sel_(std::move(sel)), cfg_(store.config()) {}

  ~NativeBlockStream() override { cancel(); }

  arrow::Result<std::optional<CanonicalBatch>> next() override {
    if (!err_.ok()) return err_;
    while (client_) {
      std::optional<clickhouse::Block> block;
      try {
        block = client_->NextBlock();
      } catch (const std::exception& e) {
        return fail(couldNotRun(cfg_, e));
      }
      if (!block) {
        client_.reset();  // exhausted: the connection is done with
        // RE-ASK THE RULE AT THE END (review finding 1). The check in
        // select() ran on other connections before this query began; a
        // re-ingest that wrote state=0 and dropped the partition in between
        // would have handed this stream a short day; its state=0 row is still
        // the newest one now, so the stream fails instead of ending short.
        // RESIDUAL: a re-ingest that both starts AND finishes (state=0, drop,
        // reload, state=1) inside one read is not seen; MergeTree reads the
        // parts it pinned at query start. Closing that needs a version the
        // read can pin, which krn.ingest_windows does not record.
        for (const auto& symbol : sel_.symbols) {
          auto c = store_.isComplete(symbol, sel_.kind, sel_.range);
          if (!c.ok()) return fail(c.status());
          if (auto refused = completenessRefusal(symbol, sel_.kind, sel_.range, *c);
              !refused.ok()) {
            return fail(asFinding(arrow::Status::Invalid(
                "L1 changed while it was being read: ", refused.message())));
          }
        }
        break;
      }
      // Header, progress and totals packets arrive as zero-row blocks.
      if (block->GetRowCount() == 0) continue;
      arrow::Result<std::shared_ptr<arrow::RecordBatch>> batch;
      try {
        batch = native::blockToBatch(*block, schema_);
      } catch (const std::exception& e) {
        return fail(arrow::Status::IOError("converting a native block: ", e.what()));
      }
      // Rows L1 holds that are not canonical are a finding about L1, the
      // same verdict the canonical decoder gives them (review finding 3).
      if (!batch.ok()) return fail(asFinding(batch.status()));
      return std::optional<CanonicalBatch>{CanonicalBatch{sel_.kind, *std::move(batch)}};
    }
    return std::optional<CanonicalBatch>{};
  }

  // Closing the socket ends the query server-side; clickhouse-cpp's Cancel()
  // would instead drain every in-flight block first.
  void cancel() noexcept override { client_.reset(); }

 private:
  arrow::Status fail(arrow::Status s) {
    err_ = std::move(s);
    client_.reset();
    return err_;
  }

  std::unique_ptr<clickhouse::Client> client_;
  std::shared_ptr<arrow::Schema> schema_;
  const ClickHouseL1Store& store_;  // the stream must not outlive its store
  Selection sel_;
  ClickHouseL1Store::Config cfg_;
  arrow::Status err_;
};

std::string formatRange(std::int64_t from, std::int64_t to) {
  return "[" + std::to_string(from) + ", " + std::to_string(to) + ") ns";
}

}  // namespace

arrow::Status completenessRefusal(std::string_view symbol, RecordKind kind,
                                  TimeRange range, const Completeness& c) {
  if (c.complete) return arrow::Status::OK();
  const auto k = l1KindName(kind);
  const std::string why =
      c.resolved == 0 ? "nothing is recorded for it (never ingested)"
      : c.survived == 0
          ? "no recorded window is complete (a re-ingest in flight, or failed)"
          : "the complete windows recorded for it do not cover the range";
  return asFinding(arrow::Status::Invalid(
      "L1 is not complete for ", std::string(symbol), " / ",
      k ? std::string(*k) : std::string("?"), " over ",
      formatRange(range.fromNs, range.toNs), ": ", why,
      c.gap ? "; first uncovered " + formatRange(c.gap->fromNs, c.gap->toNs)
            : std::string{},
      " (data-layer D11: an incomplete window fails, never a short answer)"));
}

ClickHouseL1Store::ClickHouseL1Store(Config cfg) : cfg_(std::move(cfg)) {}
ClickHouseL1Store::~ClickHouseL1Store() = default;

std::string_view ClickHouseL1Store::name() const noexcept { return "clickhouse-l1"; }

const ClickHouseL1Store::Config& ClickHouseL1Store::config() const noexcept {
  return cfg_;
}

arrow::Result<Completeness> ClickHouseL1Store::isComplete(std::string_view symbol,
                                                          RecordKind kind,
                                                          TimeRange range) const {
  ARROW_RETURN_NOT_OK(native::checkIdentifier(cfg_.database));
  const auto k = l1KindName(kind);
  if (!k) {
    return arrow::Status::Invalid("record kind ", static_cast<int>(kind),
                                  " has no L1 table a read may select");
  }
  std::vector<IngestWindowRow> rows;
  arrow::Status st;
  try {
    auto client = connect(cfg_);
    client->Select(native::ingestWindowsSql(cfg_.database, symbol, *k),
                   [&](const clickhouse::Block& b) {
                     if (st.ok() && b.GetRowCount() != 0) {
                       st = native::appendIngestWindowRows(b, rows);
                     }
                   });
  } catch (const std::exception& e) {
    return couldNotRun(cfg_, e);
  }
  ARROW_RETURN_NOT_OK(st);
  // THE rule, the one implementation (IngestWindows.cpp). Nothing here
  // resolves, merges or counts.
  return krn::data::isComplete(rows, range.fromNs, range.toNs);
}

arrow::Result<std::unique_ptr<IBlockStream>> ClickHouseL1Store::select(
    const Selection& sel) const {
  ARROW_ASSIGN_OR_RAISE(auto schema, native::projectedSchema(sel.kind, sel.columns));
  ARROW_ASSIGN_OR_RAISE(auto sql,
                        native::selectSql(cfg_.database, sel, *schema, cfg_.selectBlockRows));

  // I3: every (symbol, kind) of the selection must be recorded complete over
  // the whole range before a row is read.
  for (const auto& symbol : sel.symbols) {
    ARROW_ASSIGN_OR_RAISE(auto c, isComplete(symbol, sel.kind, sel.range));
    ARROW_RETURN_NOT_OK(completenessRefusal(symbol, sel.kind, sel.range, c));
  }

  std::unique_ptr<clickhouse::Client> client;
  try {
    client = connect(cfg_);
    client->BeginSelect(sql);
  } catch (const std::exception& e) {
    return couldNotRun(cfg_, e);
  }
  return std::unique_ptr<IBlockStream>(
      new NativeBlockStream(std::move(client), std::move(schema), *this, sel));
}

// ===========================================================================
// Which server
// ===========================================================================

namespace {

bool parsePort(std::string_view s, std::uint16_t& out) {
  unsigned v = 0;
  const auto* end = s.data() + s.size();
  auto [p, ec] = std::from_chars(s.data(), end, v);
  if (ec != std::errc{} || p != end || v == 0 || v > 65535) return false;
  out = static_cast<std::uint16_t>(v);
  return true;
}

bool parseOffset(std::string_view s, std::int64_t& out) {
  const auto* end = s.data() + s.size();
  auto [p, ec] = std::from_chars(s.data(), end, out);
  return ec == std::errc{} && p == end && !s.empty();
}

}  // namespace

arrow::Result<ClickHouseL1Store::Config> resolveNativeConfig(
    const std::optional<std::string>& explicitHostPort) {
  ClickHouseL1Store::Config cfg;
  if (const char* pw = std::getenv("CH_PASSWORD")) cfg.password = pw;
  if (explicitHostPort) {
    const auto& s = *explicitHostPort;
    const auto colon = s.rfind(':');
    if (colon == std::string::npos || colon == 0 ||
        !parsePort(std::string_view(s).substr(colon + 1), cfg.port)) {
      return arrow::Status::Invalid("'", s, "' is not host:port");
    }
    cfg.host = s.substr(0, colon);
    cfg.how = "explicit " + s;
    return cfg;
  }
  if (const char* p = std::getenv("CH_NATIVE_PORT"); p != nullptr && *p != '\0') {
    if (!parsePort(p, cfg.port)) {
      return arrow::Status::Invalid("CH_NATIVE_PORT='", p, "' is not a port");
    }
    cfg.how = std::string("CH_NATIVE_PORT=") + p;
    return cfg;
  }
  std::int64_t offset = 0;
  if (const char* o = std::getenv("STACK_PORT_OFFSET"); o != nullptr && *o != '\0') {
    if (!parseOffset(o, offset) || offset < 0 || 9000 + offset > 65535) {
      return arrow::Status::Invalid("STACK_PORT_OFFSET='", o, "' is not a usable offset");
    }
    cfg.how = std::string("9000 + STACK_PORT_OFFSET=") + o;
  } else {
    cfg.how = "9000 (no CH_NATIVE_PORT, no STACK_PORT_OFFSET)";
  }
  cfg.port = static_cast<std::uint16_t>(9000 + offset);
  return cfg;
}

}  // namespace krn::data
