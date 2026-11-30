//
// NVDA 2026-10-27's vendor start-of-day snapshot through Arrow (ENC-1666).
//
// The real F_SNAPSHOT block of the delivered mbo job at
// `KRN_DATA_NVDA_MBO_JOB` (data/CMakeLists.txt): 4116 records, one Clear and
// 4115 Adds, the rows ENC-1663 writes to krn.book_snapshots. Each is turned
// into a `book_snapshots` row by `snapshotRowOf` (the mapping the ingest
// insert uses), encoded with `encodeBookSnapshots`, sent through an lz4_frame
// Arrow IPC stream (ClickHouse's ArrowStream default), decoded into fresh
// symbol tables, and compared field by field. A missing job FAILS, never
// skips (a skip reads like a pass, ENC-1095).
//
// Only the head of the day file is decompressed: the snapshot is the file's
// opening block, so the first few MiB hold all of it plus enough of the day's
// events for `splitSnapshot` to see where it ends. Decoding the whole 7 M
// record day would cost ~700 MB of BookRecords to read 4116 of them.
//

#include "krn/data/BookRecord.hpp"
#include "krn/data/DatabentoAdapter.hpp"
#include "krn/data/IngestJob.hpp"
#include "krn/data/Schema.hpp"
#include "krn/engine/SymbolTable.hpp"

#include <arrow/io/memory.h>
#include <arrow/ipc/options.h>
#include <arrow/ipc/reader.h>
#include <arrow/ipc/writer.h>
#include <arrow/util/compression.h>
#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <vector>

namespace {

using namespace krn::data;

constexpr std::int64_t k1027 = 1793059200000000000LL;  // 2026-10-27T00:00Z
constexpr std::size_t kCompressedHead = 4u << 20;      // read this much .zst
constexpr std::size_t kDecodedHead = 16u << 20;        // decode at most this

// The first `kDecodedHead` bytes of the decompressed day file, from its first
// `kCompressedHead` compressed bytes.
std::vector<std::byte> decompressHead(const std::string& path) {
  std::ifstream f(path, std::ios::binary);
  EXPECT_TRUE(f) << "cannot read " << path;
  std::vector<std::uint8_t> in(kCompressedHead);
  f.read(reinterpret_cast<char*>(in.data()), static_cast<std::streamsize>(in.size()));
  in.resize(static_cast<std::size_t>(f.gcount()));

  auto codec = arrow::util::Codec::Create(arrow::Compression::ZSTD);
  EXPECT_TRUE(codec.ok()) << codec.status().ToString();
  if (!codec.ok()) return {};
  auto dec = (*codec)->MakeDecompressor();
  EXPECT_TRUE(dec.ok()) << dec.status().ToString();
  if (!dec.ok()) return {};

  std::vector<std::byte> out(kDecodedHead);
  std::size_t inPos = 0, outPos = 0;
  while (inPos < in.size() && outPos < out.size()) {
    auto r = (*dec)->Decompress(
        static_cast<std::int64_t>(in.size() - inPos), in.data() + inPos,
        static_cast<std::int64_t>(out.size() - outPos),
        reinterpret_cast<std::uint8_t*>(out.data() + outPos));
    EXPECT_TRUE(r.ok()) << r.status().ToString();
    if (!r.ok()) return {};
    inPos += static_cast<std::size_t>(r->bytes_read);
    outPos += static_cast<std::size_t>(r->bytes_written);
    if (r->bytes_read == 0 && r->bytes_written == 0) break;
  }
  out.resize(outPos);
  return out;
}

arrow::Result<std::shared_ptr<arrow::RecordBatch>> throughLz4Stream(
    const arrow::RecordBatch& batch) {
  auto options = arrow::ipc::IpcWriteOptions::Defaults();
  ARROW_ASSIGN_OR_RAISE(auto codec, arrow::util::Codec::Create(arrow::Compression::LZ4_FRAME));
  options.codec = std::shared_ptr<arrow::util::Codec>(std::move(codec));
  ARROW_ASSIGN_OR_RAISE(auto sink, arrow::io::BufferOutputStream::Create());
  ARROW_ASSIGN_OR_RAISE(auto writer,
                        arrow::ipc::MakeStreamWriter(sink, batch.schema(), options));
  ARROW_RETURN_NOT_OK(writer->WriteRecordBatch(batch));
  ARROW_RETURN_NOT_OK(writer->Close());
  ARROW_ASSIGN_OR_RAISE(auto buffer, sink->Finish());
  auto source = std::make_shared<arrow::io::BufferReader>(buffer);
  ARROW_ASSIGN_OR_RAISE(auto reader, arrow::ipc::RecordBatchStreamReader::Open(source));
  std::shared_ptr<arrow::RecordBatch> got;
  ARROW_RETURN_NOT_OK(reader->ReadNext(&got));
  if (got == nullptr) return arrow::Status::Invalid("the stream held no batch");
  return got;
}

TEST(SnapshotArrowNvda, The20261027SnapshotRoundTripsThroughArrow) {
  const std::string file =
      std::string(KRN_DATA_NVDA_MBO_JOB) + "/xnas-itch-20261027.mbo.dbn.zst";
  ASSERT_TRUE(std::filesystem::exists(file))
      << file << " is missing. Point -DKRN_DATA_NVDA_MBO_JOB=<dir> at the "
                 "delivered NVDA mbo job (ENC-1663); this case fails rather "
                 "than skips.";

  const auto bytes = decompressHead(file);
  ASSERT_FALSE(bytes.empty());

  SymbolTable symbols, venues;
  DatabentoAdapter::Config cfg;
  cfg.sessionId = 1;
  DatabentoAdapter adapter(cfg, symbols, venues);
  // No finish(): the head ends mid-record by construction, and finish() is
  // the call that refuses a partial trailing record.
  ASSERT_TRUE(adapter.feed(std::span<const std::byte>(bytes.data(), bytes.size())).ok());
  auto book = adapter.takeBookEvents();

  std::vector<BookRecord> block;
  std::int64_t asOfNs = 0;
  const auto split = ingest::splitSnapshot(book, block, asOfNs, file);
  ASSERT_TRUE(split.ok()) << split.ToString();
  ASSERT_FALSE(book.empty())
      << "the decoded head holds no event after the snapshot block, so it is "
         "not proven to hold all of the block; raise kCompressedHead";

  // The ENC-1663 counts (docs/data-layer.md §8.5).
  ASSERT_EQ(block.size(), 4116u);
  EXPECT_EQ(asOfNs, k1027) << "as of the day's midnight, the window start";

  std::vector<SnapshotRecord> in;
  in.reserve(block.size());
  for (const auto& b : block) in.push_back(snapshotRowOf(b, asOfNs));

  EXPECT_EQ(in.front().action, BookAction::Clear);
  std::size_t adds = 0, bids = 0, asks = 0, earlierOrders = 0;
  for (std::size_t i = 1; i < in.size(); ++i) {
    adds += in[i].action == BookAction::Add;
    bids += in[i].side == Side::Bid;
    asks += in[i].side == Side::Ask;
    earlierOrders += in[i].orderTsNs < asOfNs;
  }
  EXPECT_EQ(adds, 4115u);
  EXPECT_EQ(bids + asks, 4115u);
  EXPECT_GT(bids, 0u);
  EXPECT_GT(asks, 0u);
  EXPECT_GT(earlierOrders, 0u)
      << "no order predates the as-of instant, so order_ts and ts_event were "
         "not told apart by this data";

  auto batch = encodeBookSnapshots(in, symbols, venues);
  ASSERT_TRUE(batch.ok()) << batch.status().ToString();
  ASSERT_EQ((*batch)->num_rows(), 4116);
  EXPECT_TRUE((*batch)->schema()->Equals(*bookSnapshotsSchema(), false));
  auto streamed = throughLz4Stream(**batch);
  ASSERT_TRUE(streamed.ok()) << streamed.status().ToString();
  EXPECT_EQ(schemaVersionOf(*(*streamed)->schema()), kSchemaVersion);

  SymbolTable outSymbols, outVenues;
  std::vector<SnapshotRecord> out;
  const auto st = decodeBookSnapshots(**streamed, outSymbols, outVenues, out);
  ASSERT_TRUE(st.ok()) << st.ToString();
  ASSERT_EQ(out.size(), in.size());

  std::size_t mismatched = 0;
  for (std::size_t i = 0; i < in.size(); ++i) {
    const auto& g = out[i];
    const auto& w = in[i];
    const bool same =
        g.header.tsEventNs == w.header.tsEventNs &&
        g.header.tsRecvNs == w.header.tsRecvNs &&
        g.header.providerSeq == w.header.providerSeq &&
        g.header.sessionId == w.header.sessionId &&
        g.header.instrumentId == w.header.instrumentId &&
        outSymbols.name(g.header.symbolId) == symbols.name(w.header.symbolId) &&
        outVenues.name(g.header.venueId) == venues.name(w.header.venueId) &&
        g.orderTsNs == w.orderTsNs && g.action == w.action && g.side == w.side &&
        g.price == w.price && g.size == w.size && g.orderId == w.orderId &&
        g.priority == w.priority && g.epoch == w.epoch && g.flags == w.flags;
    if (!same && ++mismatched <= 5) ADD_FAILURE() << "row " << i << " differs";
  }
  EXPECT_EQ(mismatched, 0u);
  EXPECT_EQ(outSymbols.name(out.front().header.symbolId), "NVDA");
  EXPECT_EQ(outSymbols.size(), 1u);
}

}  // namespace
