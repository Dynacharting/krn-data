#pragma once
//
// Test support for ReplaySource (ENC-1773): an in-memory IL1Store holding
// canonical records exactly as L1 orders them, and a DBN loader for the
// delivered NVDA job and the MSFT sample. No market data is synthesized for
// the gate cases; the small synthetic records are for the refusal and order
// cases only.
//

#include <arrow/result.h>
#include <arrow/status.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <span>
#include <string>
#include <vector>

#include "krn/data/BookRecord.hpp"
#include "krn/data/DatabentoAdapter.hpp"
#include "krn/data/IHistoryBackend.hpp"
#include "krn/data/IngestJob.hpp"
#include "krn/data/Schema.hpp"
#include "krn/data/TickRecord.hpp"
#include "krn/engine/SymbolTable.hpp"

namespace krn::data::replaytest {

// A pre-built list of batches, handed out one per next().
class VecStream final : public IBlockStream {
public:
  explicit VecStream(std::vector<CanonicalBatch> b) : b_(std::move(b)) {}
  arrow::Result<std::optional<CanonicalBatch>> next() override {
    if (cancelled_ || at_ >= b_.size()) return std::optional<CanonicalBatch>{};
    return std::optional<CanonicalBatch>{b_[at_++]};
  }
  void cancel() noexcept override { cancelled_ = true; }

private:
  std::vector<CanonicalBatch> b_;
  std::size_t at_ = 0;
  bool cancelled_ = false;
};

// L1 in memory. Rows are kept per symbol in (ts_event, provider_seq) order,
// stable within one key (the store does not order a message's rows), and a
// select encodes them through Schema.hpp's codec into `batchRows`-row batches
// — so ReplaySource reads canonical Arrow exactly as it would off ClickHouse.
class MemL1Store final : public IL1Store {
public:
  MemL1Store(SymbolTable& symbols, SymbolTable& venues) : symbols_(symbols), venues_(venues) {}

  std::size_t batchRows = 4096;
  std::set<std::string> incomplete;   // symbols whose isComplete says no
  bool keepOrder = false;             // true: do NOT sort (the out-of-order case)
  // Non-zero: each select returns the rows of one (ts_event, provider_seq) in
  // a permuted order, as ClickHouse may (sort-key ties are unordered). Seeded,
  // so a test chooses the permutation; no clock.
  std::uint32_t shuffleTiesSeed = 0;

  void addTrades(std::vector<TickRecord> rows) {
    for (auto& r : rows) trades_[symbols_.name(r.header.symbolId)].push_back(r);
    if (!keepOrder) for (auto& [s, v] : trades_) sortRows(v);
  }
  void addBook(std::vector<BookRecord> rows) {
    for (auto& r : rows) book_[symbols_.name(r.header.symbolId)].push_back(r);
    if (!keepOrder) for (auto& [s, v] : book_) sortRows(v);
  }

  std::string_view name() const noexcept override { return "mem-l1"; }

  arrow::Result<Completeness> isComplete(std::string_view symbol, RecordKind,
                                         TimeRange range) const override {
    Completeness c;
    c.complete = incomplete.count(std::string(symbol)) == 0;
    if (!c.complete) c.gap = Interval{range.fromNs, range.toNs};
    return c;
  }

  arrow::Result<std::unique_ptr<IBlockStream>> select(const Selection& sel) const override {
    ++selects;
    for (const auto& s : sel.symbols) {
      ARROW_ASSIGN_OR_RAISE(auto c, isComplete(s, sel.kind, sel.range));
      ARROW_RETURN_NOT_OK(completenessRefusal(s, sel.kind, sel.range, c));
    }
    std::vector<CanonicalBatch> out;
    for (const auto& s : sel.symbols) {
      if (sel.kind == RecordKind::Trade) {
        auto it = trades_.find(s);
        if (it != trades_.end()) ARROW_RETURN_NOT_OK(chunk(it->second, sel, out));
      } else if (sel.kind == RecordKind::BookEvent) {
        auto it = book_.find(s);
        if (it != book_.end()) ARROW_RETURN_NOT_OK(chunk(it->second, sel, out));
      } else {
        return arrow::Status::Invalid("mem-l1: no such table");
      }
    }
    return std::make_unique<VecStream>(std::move(out));
  }

  mutable std::size_t selects = 0;

private:
  template <typename Rec>
  static void sortRows(std::vector<Rec>& v) {
    std::stable_sort(v.begin(), v.end(), [](const Rec& a, const Rec& b) {
      if (a.header.tsEventNs != b.header.tsEventNs) return a.header.tsEventNs < b.header.tsEventNs;
      return a.header.providerSeq < b.header.providerSeq;
    });
  }

  arrow::Status encodeInto(const std::vector<TickRecord>& v, RecordKind kind,
                           std::vector<CanonicalBatch>& out) const {
    ARROW_ASSIGN_OR_RAISE(auto b, encodeTrades(v, symbols_, venues_));
    out.push_back(CanonicalBatch{kind, b});
    return arrow::Status::OK();
  }
  arrow::Status encodeInto(const std::vector<BookRecord>& v, RecordKind kind,
                           std::vector<CanonicalBatch>& out) const {
    ARROW_ASSIGN_OR_RAISE(auto b, encodeBookEvents(v, symbols_, venues_));
    out.push_back(CanonicalBatch{kind, b});
    return arrow::Status::OK();
  }

  template <typename Rec>
  std::vector<Rec> tiesShuffled(std::vector<Rec> rows) const {
    if (shuffleTiesSeed == 0) return rows;
    std::mt19937 rng(shuffleTiesSeed);
    std::size_t i = 0;
    while (i < rows.size()) {
      std::size_t j = i + 1;
      while (j < rows.size() && rows[j].header.tsEventNs == rows[i].header.tsEventNs &&
             rows[j].header.providerSeq == rows[i].header.providerSeq) {
        ++j;
      }
      std::shuffle(rows.begin() + static_cast<std::ptrdiff_t>(i),
                   rows.begin() + static_cast<std::ptrdiff_t>(j), rng);
      i = j;
    }
    return rows;
  }

  template <typename Rec>
  arrow::Status chunk(const std::vector<Rec>& stored, const Selection& sel,
                      std::vector<CanonicalBatch>& out) const {
    const std::vector<Rec> rows = tiesShuffled(stored);
    std::vector<Rec> part;
    for (const auto& r : rows) {
      if (r.header.tsEventNs < sel.range.fromNs || r.header.tsEventNs >= sel.range.toNs) continue;
      part.push_back(r);
      if (part.size() == batchRows) {
        ARROW_RETURN_NOT_OK(encodeInto(part, sel.kind, out));
        part.clear();
      }
    }
    if (!part.empty()) ARROW_RETURN_NOT_OK(encodeInto(part, sel.kind, out));
    return arrow::Status::OK();
  }

  SymbolTable& symbols_;
  SymbolTable& venues_;
  std::map<std::string, std::vector<TickRecord>> trades_;
  std::map<std::string, std::vector<BookRecord>> book_;
};

struct Decoded {
  std::vector<TickRecord> trades;
  std::vector<BookRecord> book;
};

// Decodes one uncompressed DBN file with the repo's own adapter.
inline arrow::Result<Decoded> decodeDbnFile(const std::string& path, SymbolTable& symbols,
                                            SymbolTable& venues) {
  std::ifstream f(path, std::ios::binary);
  if (!f) return arrow::Status::IOError("cannot open ", path);
  std::vector<char> raw((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  DatabentoAdapter::Config cfg;
  DatabentoAdapter ad(cfg, symbols, venues);
  ARROW_RETURN_NOT_OK(
      ad.feed(std::span<const std::byte>(reinterpret_cast<const std::byte*>(raw.data()), raw.size())));
  ARROW_RETURN_NOT_OK(ad.finish());
  Decoded d;
  d.trades = ad.takeTrades();
  d.book   = ad.takeBookEvents();
  return d;
}

// Decompresses a delivered .dbn.zst into `scratchDir`, decodes it, deletes the copy.
inline arrow::Result<Decoded> decodeDbnZst(const std::string& zst, const std::string& scratchDir,
                                           SymbolTable& symbols, SymbolTable& venues) {
  const std::string out =
      (std::filesystem::path(scratchDir) / std::filesystem::path(zst).stem()).string();
  ARROW_RETURN_NOT_OK(ingest::decompressZstdFile(zst, out).status());
  auto d = decodeDbnFile(out, symbols, venues);
  std::error_code ec;
  std::filesystem::remove(out, ec);
  return d;
}

}  // namespace krn::data::replaytest
