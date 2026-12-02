# B3: fill latency through krn_fill, NVDA (ENC-1778)

This is chart-fill SPEC (rev 3.2) B3. It measures how long a chart's history region
takes to fill, end to end through `krn_fill`'s wire, from the request leaving the
client to the last `region-end`. It reports p50 and p99, cold and warm. The gate is
D-y: a large region fills in **seconds, not minutes**. The bench treats a p99 of 60 s
or more as minutes.

## Update, ENC-1897: one replay per view

`krn_fill` now evaluates a view's trees in one replay (see `FillServer.hpp`, ONE
REPLAY PER VIEW). The ohlc-1m and line-1m cells were re-run on 2026-12-02 through
`run_b3.sh`, holding the shared bench lock, with the load gate checked at each cell's
start and the D13 caps read back. The new build was krn-data `a800cea`, and the
"before" build was the same tree with the six evaluator, server and replay sources
taken from `origin/main` (`6e2ba62`). The engine pins are unchanged.

| cell | build | warm runs | warm p50 | warm p99 | frames | bytes | frame hash |
|---|---|---|---|---|---|---|---|
| ohlc-1m (4 trees) | ENC-1897 | 5 | **22.9 s** | 31.1 s † | 12 | 523099 | `b041bb2b2a2a40fa` |
| line-1m (1 tree) | ENC-1897 | 5 | 26.0 s † | 30.5 s † | 3 | 130790 | `b9114c2b5de29fe5` |
| ohlc-1m (4 trees) | before | 1 | 115.8 s † | — | 12 | 523099 | `b041bb2b2a2a40fa` |

- **A four-tree view now takes the time of one tree.** ohlc-1m's p50 (22.9 s) is at or
  below line-1m's (26.0 s). The table above measured 87.5 s for it, which is four
  replays in turn.
- **The replies are byte-identical** to the per-tree path. The FNV-1a hash over every
  frame of the four replies, in order, is the same for the new and the before builds,
  and the same on every run.
- **Cold runs were not timed.** The bench's cold check refused every cell, because
  74 404 of 1 395 829 pages were still resident after eviction; the tables have grown
  ~60× since the table above was measured. The table above found cold equal to warm
  within noise, so only warm runs are reported here.
- † **Contamination.** The 1-minute load was under 2.5 when each cell started and then
  rose during the runs: it read 4.14 after ohlc-1m, 8.92 after line-1m and 14.02
  after the before run. Clean runs are about 22.5 s for both cells. The before run's
  first records arrived at 21.8 s, one tree, as expected.

What is left of the gap is the per-trade TA recompute (ENC-1896) and the 1-hour period
cap (ENC-1898).

## Verdict: FAIL

**D-y fails for every cell that runs.** The smallest view tested, a 1m OHLC over one
busy day, takes **~88 s**. A 1h OHLC over the month takes **~9 minutes**. The 1d OHLC
cannot be requested at this engine pin. The heat map (H) waits on ENC-1757 and is not
measured, so the verdict covers the other cells only.

The cost is **not** storage, the planner, the evaluator or the wire:

- cold equals warm to within noise;
- the profile below puts 88% of the time in krn-common's market plugin;
- that plugin recomputes the whole TA suite on every trade, whatever the tree reads.

Latency is therefore about **rows ÷ 75.5 k/s per tree**, and a view's trees run one
after another. Per the brief, nothing is optimised in this ticket; the gap and the
profile are reported for follow-up.

## Results

p50 and p99 are nearest-rank. "First records" is the time to the first
`region-records` frame, which for OHLC is the first of the four trees. Every run's
reply was lossless (records received = `RegionEnd.count`), in reqId order, and
byte-identical across runs (FNV over every frame). The raw runs are in
`b3-nvda.csv`.

| cell | trees | region | rows replayed | records | notIngested | cold p50 | cold p99 | warm p50 | warm p99 | first records p50 (warm) | D-y |
|---|---|---|---|---|---|---|---|---|---|---|---|
| line-1m | 1 | 1000 min ending 2026-11-13 00:00Z | 1.65 M | 900 | 0 | 21.9 s | 22.0 s | 22.5 s | 27.2 s † | 22.5 s | pass (but see below) |
| ohlc-1m | 4 | same | 4 × 1.65 M | 3600 | 0 | 89.6 s | 94.5 s | 87.5 s | 87.6 s | 21.9 s | **FAIL** |
| line-1h | 1 | 1000 h ending 2026-11-17 00:00Z | ~9.9 M | 333 | 2 | 133.0 s | 133.0 s | 130.8 s | 132.6 s | 130.8 s | **FAIL** |
| ohlc-1h | 4 | same | 4 × ~9.9 M | 1332 | 8 | 525.8 s | 525.8 s | 527.3 s | 613.5 s † | 131.1 s | **FAIL** |
| ohlc-1d | 4 | 1000 d ending 2026-11-17 00:00Z | — | — | — | refused | | | | | **FAIL** (cannot be built) |
| heat map (H) | — | — | — | — | — | not run | | | | | pending ENC-1757 |

Iterations: the day cells ran 3 cold, 5 warm and 1 discarded warm-up. The month cells
ran 1 cold and 2 warm with no warm-up, because one ohlc-1h run takes ~9 minutes.

† **Contamination.** The load gate (1-minute < 2.5, 5-minute < 4) held when each cell
started, but other work on the machine raised the load during the runs. The 1-minute
load read 5.71 after line-1m and 4.59 after ohlc-1h. The slow runs are:

- line-1m warm 3 and 5: 24.0 s and 27.2 s, against 21.8–22.5 s. This lifts its warm
  p50 to 22.5 s; the median of the clean runs is 22.0 s.
- ohlc-1m cold 2 and 3: 89.6 s and 94.5 s, against 87.4–87.7 s. Cold 3's first
  records arrived at 25.1 s, against ~21.9 s. These two set the cell's cold p50 and p99.
- ohlc-1h warm 2: 613 s, against 526–527 s.

Every failing cell fails by at least 1.45× the gate on its cleanest run, so the
verdict does not depend on any of these.

**line-1m passes only on its own.** A chart shows a candle, not a close line. A
single tree over 1.65 M rows is 22 s, which is seconds, but under a minute only by a
factor of about three. Any month-scale single tree is over two minutes.

### What the cells are

- **OHLC** is four trees on one connection:
  `{"field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":P},{"type":"VectorReducer","fn":"first|max|min|last"}]}`.
  The view is complete at the fourth `region-end`. A **line** is the `last` tree
  alone.
- **1m** covers 1000 minutes ending at 2026-11-13 00:00Z, on 2026-11-12, the busiest
  ingested day (1,649,055 trades). Only 900 minutes hold trades, so 900 buckets
  return.
- **1h** covers 1000 hours ending at 2026-11-17 00:00Z, starting at 2026-10-06 08:00Z.
  That reaches eleven days past the first ingest window (2026-10-17), so all ~9.9 M
  NVDA trades are replayed. 333 of the hours hold trades. Each tree reports two
  never-ingested sub-ranges as `notIngested` (D-p), never as an error. One of them is
  the span before 2026-10-17; this write-up did not identify the other.
- **1d** would cover 1000 days. At the pin, `TumblingWindow`, `BucketTime` and
  `Interval` all cap `periodMs` at 3 600 000 (krn `TreeBuilder.cpp:2346`). A daily
  window does not build, and `krn_fill` answers `REGION_ERROR_CODE_UNFILLABLE`:
  "output: it declares no event-time key, so it cannot be selected from L1". The cause
  is the period cap; the message names a consequence of it, not the cap itself.
- **Heat map (H)** needs `ob.*` trees, which are unfillable until ENC-1757 (SPEC §5
  R3-Q1 (a)).

## Profile: where the time goes

The method was a gdb stack sampler, taking 40 samples of `krn_region` while it
evaluated the line-1m region. That is the same evaluator `krn_fill` runs, with the
same 1.65 M rows and ~21 s.

| frame (inclusive unless noted) | samples | share |
|---|---|---|
| `ReplaySource::replay` → `RecordAdapter::onTrade` → `IngressApplier::apply` → `Dispatcher::ingest` | 40/40 | 100% |
| krn-common `MarketTickComputer::compute` | 35/40 | 88% |
| `computeAllAtomicValues` (leaf) | 27–29/40 | ~72% |
| `std::vector<TickEntry>::assign` from the tick deque | 5/40 | 12% |
| evaluator, ClickHouse read, decode, wire | — | noise |

On **every trade**, krn-common's market plugin does two things
(`connectors/market/src/MarketTA.cpp:391-413`):

1. It copies the last `taHistoryMax` ticks out of a deque into a vector. The default
   is 1000, set in krn `Config.hpp:61`.
2. It recomputes the whole atomic TA suite over them: EMAs over the full history,
   medians, and the rest.

This happens whatever fields the tree reads; `MarketFieldMap.taEnabled` defaults to
true. An OHLC tree reads only `lastPrice`, so nearly all of this work is thrown away.
The cost is ~13 µs per row, flat (1.65 M rows in 21.9 s, and 9.9 M in 131 s, are both
~75.5 k rows/s).

Two smaller multipliers sit on top:

- **A view is N evaluations.** OHLC sends four trees, and `krn_fill` runs one
  evaluation at a time (FIFO, by design). Each tree replays the same rows from
  scratch, so a view costs 4×. D-q gives `krn_fill` no cache, so the shared rows are
  read and replayed four times.
- **Cold and warm are the same.** ClickHouse's share is below the noise: page-cache
  residency read back 0/23 467 pages before every cold run, and cold p50 is within
  3.1% of warm p50 in every cell.

### The gap

To pass D-y, a month 1h OHLC (~526 s) must come in under 60 s, which is **≥ 8.8×**
faster (526 s ÷ 60 s = 8.8×). The profile points at where that could come from. These are not done here,
and each would be its own ticket:

- skip or narrow the per-trade TA recompute when the tree reads no TA field (the
  ~88%);
- evaluate a view's trees in one replay instead of one replay each (the 4×);
- separately, lift or route around the 3 600 000 ms period cap, so a 1d OHLC can be
  requested at all.

## Apparatus

- **`krn_b3_bench`** (`data/bench/krn_b3_bench.cpp`, `KRN_DATA_BUILD_BENCHMARKS=ON`)
  is a client of `krn_fill`'s wire only. It works as follows:
  - Before timing anything, it reads the D13 caps back out of the server:
    `max_server_memory_usage` = 8 589 934 592 and `max_memory_usage` = 4 294 967 296.
    It then proves them binding by having both a raise and `=0` refused.
  - Before every cold run, it issues `SYSTEM DROP MARK/UNCOMPRESSED/QUERY/MMAP CACHE`
    and `posix_fadvise(DONTNEED)` on the `trades`, `book_events` and `ingest_windows`
    parts. It then reads residency back with `mincore`; any resident page is a
    finding.
  - It treats a p99 of 60 s or more as a D-y finding.
- **`run_b3.sh`** controls the machine and the run:
  - It starts its own `krn_fill`, pinned to CPU 6, against the bench's ClickHouse.
  - It pins ClickHouse to CPUs 0-5 and 8-13, and the client to CPU 7.
  - Each cell holds the shared bench lock and checks the load gate before it starts.
- **Environment:**
  - Hardware: AMD Ryzen 7 5800XT (16 threads), Linux 7.3.4-200.fc44.
  - ClickHouse: `encultured-clickhouse-50`, `STACK_PORT_OFFSET=50`, database `krn`.
  - Release build.
- **Pins:**
  - krn-data `95e1c84`. The day cells' log records `e56ff29` plus uncommitted changes,
    because they started before that working tree was committed as `95e1c84`. The
    month cells ran at `95e1c84` itself.
  - krn-common `7febb538936de420846f7e074c2d2a0de63e1517`;
  - krn `70efc8a0b4db243ed04b1558aa46351c293dfdf7`.

Reproduce, with a ClickHouse holding the ingested NVDA days:

```
STACK_PORT_OFFSET=<n> KRN_B3_LOCK=<lock> data/bench/run_b3.sh build
```

Set `KRN_B3_CELLS` to choose cells, `KRN_B3_{COLD,WARM,WARMUP}_ITERS` for the
iteration counts, and `KRN_B3_CSV` for the raw rows. The exit code is 0 when every
cell passes, 1 on a finding, and 2 when the bench could not run.
