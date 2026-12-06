# krn-data

The L1 data layer, Arrow and the historical provider adapters, built against the
engine (`Dynacharting/krn`) at the commit `Dynacharting/krn-common`'s pin names. Design:
`encultured-workspace/specs/2026-10-15-gma-engine-purity/SPEC.md` (D2, D5, D9, D17),
and krn's `specs/2026-10-14-krn-data-layer/SPEC.md` (D1: ClickHouse selects, the
engine computes, one implementation of every operator; D14: two deployment profiles).

`data/` and `docs/data-layer.md` are a verbatim import from krn `ca544ec` (§6 row 24,
ENC-1572). `data/CMakeLists.txt` differs from krn's in two glue lines: the test gate reads
`KRN_DATA_BUILD_TESTS`, and `KRN_TEST_SOURCE_DIR` is a build-tree overlay of this repo's
`data/` and the engine's `include/`.

## Build and test

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j"$(nproc)"
ctest --test-dir build --output-on-failure
```

An empty `CMAKE_BUILD_TYPE` defaults to `Release` (single-config generators only).
The fetched engine needs RapidJSON and Boost; with no system package, pass
`-DTHIRD_PARTY_ROOT=<dir holding rapidjson/>`.

| option | default | effect |
|---|---|---|
| `KRN_DATA_BUILD_TESTS` | `ON` | fetch googletest; register `krn_data_tests`, `krn_schema_no_compute` and its selftest with ctest |
| `KRN_DATA_SAMPLE_DIR` | `~/market-data/databento/XNAS.ITCH/MSFT/20220610` | the retained T5 sample DBN files `GapsRealSample` reads (ENC-1506); a missing file fails that case, never skips it |
| `KRN_DATA_NVDA_TRADES_JOB` | `~/market-data/databento/XNAS.ITCH/NVDA/trades-dbn-XNAS-20261117-R7EH4L6T8P` | the delivered vendor DBN trades job `IngestDbnJobTest` decodes one day of (ENC-1640); a missing job fails that case, never skips it |
| `KRN_DATA_NVDA_MBO_JOB` | `~/market-data/databento/XNAS.ITCH/NVDA/mbo-dbn-XNAS-20261117-4NJAJ5R9RQ` | the delivered vendor DBN mbo job `IngestDbnJobTest` decodes one day of, to check its start-of-day snapshot (ENC-1663); a missing job fails that case, never skips |
| `KRN_DATA_BUILD_BENCHMARKS` | `OFF` | build `krn_b2_bench` (ENC-1487, B2 rows/sec per step) and `krn_b1_transport` (ENC-1485, B1; fetches clickhouse-cpp v2.6.2, which uses Arrow's lz4); never ctest cases |

B2: configure `-DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON`, then
`data/bench/run_b2.sh build` prints the step table (steps 1-3 and 5, step 4 not built, ENC-1626; step 3 is the engine's `inlineDagDrive`, ENC-1625) over the retained trades DBN
(`KRN_B2_TRADES_DBN`) and, as a separate data point, the mbo DBN (`KRN_B2_MBO_DBN`;
BookRecords through `BookRecordFieldSource`, ENC-1628), and asserts that each
`--falsify` mutation turns the bit-identical check red on each. Exit 0 identical, 1 a
mismatch, 2 could not run.

B1: the same configure, a ClickHouse from `STACK_PORT_OFFSET=<n> tools/stack.sh up
clickhouse` with `krn` ingested (`krn_ingest ingest`), then `STACK_PORT_OFFSET=<n>
data/bench/run_b1.sh build` pins cores, reads the D13 caps back and prints rows/sec by
table × cache (cold/warm) × block size × transport (native/HTTP ArrowStream). The L1
database name is `krn::data::kL1Database` (`Schema.hpp`), pinned to `clickhouse.sql` by a
test. Exit 0 ran, 1 a finding, 2 could not run.

SQL baseline for B2 (ENC-1751, bench only, never a code path: data-layer D1): the same
configure and ClickHouse as B1, then `STACK_PORT_OFFSET=<n> data/bench/run_sql_baseline.sh
build` times B2's two graphs as window-function SQL (`data/bench/sql_baseline/*.sql`)
with B1's pinning and cap checks, and `--dump-dir` output feeds `compare_sql_krn.py`
against `krn_b2_bench --dump-dir` (ENC-1750). Results: `data/bench/sql-baseline-nvda.md`. Nothing
under `data/src` or `data/include` may name these files.

L1 read path (ENC-1771): `ClickHouseL1Store` (`IHistoryBackend.hpp`) reads over the native
protocol with clickhouse-cpp, which is now fetched in every configure and linked PRIVATE into
`krn_data`; only `ClickHouseNative.hpp` names its headers. Live check, against a server with
an ingested day: `STACK_PORT_OFFSET=<n> build/data/krn_l1_read --symbol NVDA --kind trades
--day YYYYMMDD --expect-rows <the count krn_ingest verify prints>`. Exit 0 read, 1 a finding
(not complete, count mismatch), 2 could not run.

Replay (ENC-1773): `ReplaySource` (`ReplaySource.hpp`) is in its own library,
`krn_data_replay`, because it links krn-common's `krn_connector_market`; `krn_data` and
`krn_data_tests` never link the plugin, so its tests are the separate `krn_data_replay_tests`.
Market rows reach the engine **only** through krn-common's `RecordAdapter` →
`IngressApplier` (never `Dispatcher::onRecord` as well: that would ingest each trade twice).
Plugins are `registerWith`'d and never started. One engine per process at a time: it resets
the plugin-written registries on construction. Live check: `STACK_PORT_OFFSET=<n>
build/data/krn_replay --symbol NVDA --kind trades --day YYYYMMDD` replays twice and compares
the captured bytes. Exit 0 identical with no timer armed, 1 a finding, 2 could not run.

Planner and lint (ENC-1772): `L1Planner.hpp` maps a region's event_time range plus the
tree's summed warm-up span to selections over ONE table (`trades`, or `book_events` when any
declared source is MBO: D-i), and answers never-ingested warm-up as `notIngested` sub-ranges,
never an error (D-p, Nick 18:59Z). Its inputs are plain values; wiring krn's `analyzeFill`
and the components' declared L1 sources into it is ENC-1774's. `SqlLint.hpp` is an allowlist
(projection of bare columns, WHERE on symbol / ts_event / provider_seq, the sort-key ORDER BY,
`max_block_size`); `ClickHouseL1Store` lints every statement before sending it, and ctest runs
`krn_shim_sql_lint` over the planner's generated statements and the fixtures in
`data/tests/fixtures/sql_lint/` (one `WILL_FAIL`). Its aggregate names are generated from
`data/schema/clickhouse_aggregates.txt` at configure time.

Region evaluator (ENC-1774): `evaluateRegion` (`RegionEvaluator.hpp`, in `krn_data_replay`)
runs krn's `analyzeFill` (refusals → `unfillable`), plans with `planFromCoverage`, replays each
segment into a fresh engine with a `WarmupLedger`, widens backward by whole surviving ingest
windows until warm (count and ledger), answers per bucket when the run's start is reached, and
captures at the Responder. Past the region it reads on until every tree's output has emitted a key
at or after the region's last bucket end (live's hand-on, ENC-1906: Friday's last bar closes on
Monday's first trade), in one read to the run's end that `ReplaySource::setStop` ends there; a
bucket after the last emission of a run is not ingested. After the last record the ledger is read
again (ENC-1914, krn ENC-1902 option A): `pending` widens like a cold bucket. Between the two
reads the ledger is also read before every venue message (ENC-1933, `ReplaySource::setBeforeMessage`,
no extra L1 read), so at the run's start a pending verdict is pinned to its bucket: earlier
buckets keep their answers, the buckets it can concern are not ingested, and the rest is
evaluated again as its own region. No data then does not depend on the request's width
(`RegionEvaluator.hpp` 5c). Filter: a bucket is returned when its SPAN overlaps the requested
`[lo, hi]` (so one record may be keyed just below `lo`; treaty wording is ENC-1877). Every
declared key's value is read by name from krn's ENC-1834 carrier `StreamValue::keys`
(`readOutputKey`, the one place); a declared key with no valid value is a finding. Ranges on
other ordered keys (an (H) `price`) filter the outputs only, by the same span rule for a gridded
key (`regionKeepsKey`); only the event-time range reaches L1 (ENC-1876).
It runs only after `enterFillProcess()` (`FillProcess.hpp`), which a process where a plugin
already registered (a live host) cannot do. Its tests are the separate `krn_fill_tests`. Live
check, against a server with ingested days: `build/data/krn_region --symbol NVDA --day YYYYMMDD
--native 127.0.0.1:<port> [--lo NS --hi NS] [--tree JSON]` evaluates twice and compares. Exit 0
identical, 1 a finding (differs, unfillable, nothing returned), 2 could not run.

Engine replay parity (ENC-1776, chart fill §2.5, D-o): `krn_replay_parity` (engine only, never
the market plugin: D-e) runs six engine-builtin trees per symbol (raw, two tumbling windows,
`BucketTime` over a pull read, event-time `Interval`, a two-input `Aggregate`) over the committed feed-simulator recording
`data/tests/fixtures/feedsim/nexo-valt-60s.jsonl` twice, live (a pooled Dispatcher, a strand per
request, JSON ticks through `onTick`) and replay (no pool, `TickRecord`s through `onRecord`), and
compares each request's Responder capture byte for byte, watermarks included. It decodes the
recording itself (priced messages → `price`/`size` ticks, event time = the feed's session date +
`timestamp`), because `ReplaySource` feeds market rows only through the plugin (M13). ctest
`krn_replay_parity` (exit 0 identical, 1 a finding, 2 could not run) and the WILL_FAIL
`krn_replay_parity_wallclock`, which stamps live ticks with the wall clock and exits 1 only when
that mutation applied to every tick and the outputs differ (0, i.e. red, otherwise). No server.

krn_fill (ENC-1775): `build/data/krn_fill` is the region server, its own process (D-e). It
calls `enterFillProcess()` first, then serves `FillServer` (`FillServer.hpp`, which states the
wire): `region-request {reqId, symbol, tree, ranges}` in, then `region` (keys), `region-records`
chunks, and `region-end` (treaty `RegionEnd`: count, notIngested). The other answer is
`region-error` (treaty `RegionError`: UNFILLABLE, REJECTED, FAILED). DATA_GAP is never sent.
It runs one evaluation at a time on one worker, and the rest wait in a FIFO.
A view's trees share one replay (ENC-1897): compatible requests (same symbol and ranges)
queued together are one `evaluateRegions` call, and one that arrives mid-evaluation with
nothing queued joins it (the replay is cancelled at the next venue message and restarts,
at most `maxRestarts` = 4 times). Each reply is byte-identical to the request evaluated alone. Port: `--port`,
else `KRN_FILL_PORT`, else `4001 + STACK_PORT_OFFSET`, on `--bind` (default 127.0.0.1);
ClickHouse as `resolveNativeConfig`. It prints `krn_fill: listening on <addr>:<port>` when
ready, and exits 0 on SIGINT/SIGTERM or 2 if it could not run. Tests are in `krn_fill_tests`
(`FillServerTest.cpp`, over a real socket).

MBO-derived trades check (ENC-1777, chart fill D-i, light: a report, never a gate):
`STACK_PORT_OFFSET=<n> build/data/krn_mbo_trades_check --symbol NVDA --day YYYYMMDD` reads
both `book_events` and `trades` for the day, turns each into ObTradeEvents through krn-common's
`RecordAdapter` (`MboTradesCheck.hpp`, in `krn_data_replay`), and matches them exactly, then
with the aggressor differing, then within a time tolerance, and compares minute bars. Results:
`data/bench/mbo-trades-check-nvda.md`. Exit 0 ran, 2 could not run.

B3 (ENC-1778, chart fill D-y): the benchmark configure plus a ClickHouse with ingested days, then
`STACK_PORT_OFFSET=<n> KRN_B3_LOCK=<lock> data/bench/run_b3.sh build`. It starts its own pinned
`krn_fill`, and `krn_b3_bench` times each cell over the wire, cold and warm, to its last
`region-end`. The cells are OHLC at 1m, 1h and 1d, and a line at 1m and 1h. It reads the D13 caps
back, and any p99 of 60 s or more is a D-y finding. Results and profile:
`data/bench/b3-results-nvda.md`. Exit 0 every cell passed, 1 a finding, 2 could not run.

This repo's names are `KRN_DATA_BUILD_*` (options) and `KRN_DATA_KRN_*` (the pin). Never
add a `KRN_BUILD_*` option here, and never reuse the engine data layer's
`KRN_DATA_ARROW_*`, `KRN_DATA_DBN_*` or `KRN_DATA_TEST_*` names for anything else.

## The engine pin

krn-data takes krn **only through krn-common's pin** (chart fill SPEC
`specs/2026-12-01-chart-fill/SPEC.md` D-w, ENC-1770). The edge is krn-data → krn-common →
krn, never the reverse; krn-data needs krn-common's market plugin (`krn_connector_market`,
D-e) and fetches nothing from krn itself.

`CMakeLists.txt` sets `KRN_DATA_KRN_COMMON_COMMIT` (a full 40-character SHA of krn-common
`main`, the one thing fetched), `KRN_DATA_KRN_COMMIT` (the krn SHA this repo is written
against — asserted, never fetched) and `KRN_DATA_KRN_TARGETS`, the targets the engine
defines in consumed mode at that commit. `cmake/KrnEngine.cmake` fetches krn-common (tests
and benchmarks off; `krn_server` and `krn_connector_market` excluded from `all`, so the
plugin is built only by what links it), which fetches krn at its own
`KRN_COMMON_KRN_COMMIT`, and fails the configure unless:

- the fetched krn-common's `HEAD` equals `KRN_DATA_KRN_COMMON_COMMIT`;
- **one engine SHA:** `KRN_DATA_KRN_COMMIT` equals krn-common's `KRN_COMMON_KRN_COMMIT`
  (a mismatch names both SHAs) and the fetched engine's `HEAD` (printed as
  `krn-data: engine pinned at <sha> (through krn-common <sha>; …)`);
- krn-common defines `krn_connector_market`;
- the engine's directories define exactly `KRN_DATA_KRN_TARGETS`, and in particular no
  `krn_data`, `krn_data_tests`, `krn_tests`, `krn_server` or `krn_connector_market`;
- every engine library `SOURCE` sits under the fetched tree (the capture check).

Engine upgrades go to krn-common first. The krn-data bump is then one diff: the new
`KRN_DATA_KRN_COMMON_COMMIT` and the `KRN_DATA_KRN_COMMIT` it pins, plus
`KRN_DATA_KRN_TARGETS` if the engine's consumed-mode targets changed.

`-DKRN_DATA_KRN_COMMON_COMMIT=<sha>`, `-DKRN_DATA_KRN_COMMON_REPOSITORY=<url>` and
`-DKRN_DATA_KRN_COMMIT=<sha>` override the pins for one build tree (ENC-1633), and every
check above still applies — so measuring another engine commit means a krn-common commit
that pins it (with the matching `KRN_DATA_KRN_COMMIT`), or the source-dir override below.
The value is cached in that tree, so it sticks until `-U <name>`; every configure prints a
warning naming the override and the repository's pin. `KRN_DATA_KRN_REPOSITORY` no longer
exists, and a build tree that still carries it fails the configure.

## Override: unmerged engine or krn-common work

`-DFETCHCONTENT_SOURCE_DIR_KRN=<krn checkout>` and
`-DFETCHCONTENT_SOURCE_DIR_KRN_COMMON=<krn-common checkout>` build against those trees;
nothing is written into them. The configure prints a warning naming each one's `HEAD` and
whether it is clean or has uncommitted changes, because the pin is then not what is
compiled. The SHA agreement between `KRN_DATA_KRN_COMMIT` and krn-common's pin still holds.

## FETCHCONTENT_BASE_DIR

Never share it across build trees or worktrees: a shared one is a green build against
another ticket's engine (SPEC D5). The configure refuses one outside the build dir.

## D17: importing from the engine repo

Code from krn comes in verbatim from a named krn commit, recorded in the commit message
and as the pin. The only edits allowed in an import are build glue (this repo's CMake, the
`FetchContent` block, include roots), listed in the ticket. No history graft
(`git subtree`, `filter-repo`, merges of krn history). From the import until krn deletes its
copy, krn's copy is frozen, and the deletion's acceptance is an empty `diff -r`.

## Rules

- `LICENSE` is the root commit, unchanged. Add no other licence file or SPDX header.
- Default branch `main`. One Linear `ENC` ticket per branch.
