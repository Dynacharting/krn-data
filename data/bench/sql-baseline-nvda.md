# SQL baseline for B2: NVDA trades, 3 days × 2 graphs (ENC-1751)

Chart-fill SPEC §2 D-d. This file takes B2's two graphs (`krn_b2_bench`, the default
graph and the wide graph) and writes them as ClickHouse window-function SQL over the
same three NVDA days. It measures rows/s against krn's B2, and the value deviation
against krn's output, row by row.

> **BENCH ONLY. Data-layer D1 and D2 are untouched.** ClickHouse selects; krn computes.
> There is one implementation of every operator. The SQL here is a yardstick for what
> that rule costs in speed. It is never a code path and it never feeds a chart.
> `git grep -n -e default.sql -e wide.sql -e sql_baseline -- data/src data/include`
> prints nothing. The only reference outside `data/bench/` is the
> `KRN_DATA_BUILD_BENCHMARKS` block in `data/CMakeLists.txt`.

## Verdict

1. **Speed.** Core for core, the SQL runs **about 7× krn on the default graph**
   (574–619k rows/s against 82–84k) and **about 2.2× on the wide graph** (40k against
   18k). Both sides used about one core per run: the server's CPU time per query
   equals its wall time (§3).
   - The SQL's wide cost is almost all `median`. Without it, the wide query runs at
     253k rows/s, 14× krn's wide graph.
   - Day volume moves neither side.
2. **Values.** On all 3 days × 2 graphs, every column with no rounding is
   **bit-identical on N/N rows**. These are raw, volume, min, max, range, count and
   sum of sizes. median and mean of sizes are also bit-identical on every row. The
   rounding columns differ:
   - mean, sum, stddev and variance of size, and mean and sum of price, differ by at
     most 6e-14 relative. Both sides are within about 1e-14 of a correctly rounded
     reference.
   - **stddev and variance of price are where the SQL is wrong.** ClickHouse's
     `stddevPop` / `varPop` are off by up to 1.6e-4 relative against an exact
     reference. krn is within 3.5e-14.
   - On one 11-05 window where all 1000 prices are equal, krn returns 0 and the SQL
     returns 2.2e-6.
   - That deviation is the D1 argument in miniature. A second implementation of an
     operator is a second set of answers.

## 1. What runs

| | krn B2 | SQL baseline |
|---|---|---|
| input | the retained vendor DBN (`xnas-itch-<day>.trades.dbn`), decoded | L1 `krn.trades` on the shared capped ClickHouse (offset 50) |
| rows | 155,905 / 176,160 / 959,298 NVDA trades (10-27 / 10-29 / 11-05) | the same counts, checked against `count()` every cell. The raw gate below shows they are the same rows in the same order |
| graph | `defaultRequests()` / `wideRequests()` in `krn_b2_bench.cpp` | `data/bench/sql_baseline/{default,wide}.sql` |
| timed | step 3 (`inlineDagDrive`), per record, through `Dispatcher` into captured terminals | `Select` to the last row consumed by the client (native protocol, clickhouse-cpp 2.6.2), columns hashed as they arrive |
| output per trade | 8 deliveries (default) / 22 (wide) | 6 value columns (default) / 20 (wide), plus `ts_ns` |

**Semantics, read from krn at `da161fc`:**
- **The window.** Each builtin keeps a per-(symbol, field) history capped at
  `taHistoryMax = 1000` (`Dispatcher::ingest`). The SQL frame is
  `ROWS BETWEEN 999 PRECEDING AND CURRENT ROW`, ordered by
  `(ts_event, provider_seq)`, which is unique on all three days.
- **`volume` is a 1000-row rolling sum, not a running total.** `volume` is
  `Worker(sum)`, and `Worker` keeps the last `MAX_ACC = 1000` values. The ticket text
  said "running sum"; the SQL follows the engine. The bit-identical gate on `volume`
  is what confirms it.
- **Interleave.** A trade carries `price` and `size`, and the Dispatcher recomputes
  each builtin once per listened field (price first, `std::map` order) into one bare
  key. So `mean`, `stddev` and the wide graph's builtins deliver twice per trade:
  price, then size. `pull` is `Aggregate(mean, stddev)` of price and delivers its two
  elements in order. The comparator splits even and odd deliveries.
- **stddev and variance** are population statistics, 0 below 2 values, matching
  `stddevPop` / `varPop`.
- **median.** krn sorts and takes the middle value, or `(a+b)*0.5`. ClickHouse
  `median` is its reservoir `quantile`, which is exact below 8192 values and
  interpolates; at n ≤ 1000 it agrees on every row.
- **Price conversion.** Price is `double(int64) / 1e9` on both sides.

## 2. Setup and confound control (data-layer D13)

- **Machine.** AMD Ryzen 7 5800XT (16 threads), kernel 7.3.4-200.fc44, ClickHouse
  25.3.14.14 in `encultured-clickhouse-50`.
- **Memory caps, read back from the running server on every cell.**
  `max_server_memory_usage = 8589934592`, `max_memory_usage = 4294967296`. Both
  evasions were refused on every cell: a raise to 8 GiB, and `= 0`.
- **Cores.** Every server thread was pinned to CPUs 0-5,8-13; the client ran on CPU 7.
  The server's affinity was restored on exit, and no shared config changed.
- **Load gate.** Each cell ran under the shared `_bench.lock` with ENC-1641's gate:
  1-minute load < 2.5 and 5-minute load < 4. Each cell's load at start and end is in
  the table below.
- **Iterations.**
  - Cold: 5 timed runs. Before each one, the mark, uncompressed, query and mmap
    caches were dropped and the `krn.trades` files were evicted with
    `posix_fadvise`. A `mincore` read-back then had to show 0 resident pages.
  - Warm: 1 untimed run, then 7 timed runs.
  - Every timed run had to reproduce the reference column hashes, or the run is a
    finding (exit 1). All did.
- **The refusal (acceptance a).** It was shown on a throwaway uncapped container,
  `enc1751-uncapped-probe` (same image, port 19751; since removed). The shared
  server was not touched:
  ```
  caps (read back): max_server_memory_usage=60596943667 max_memory_usage=0
  krn_sql_baseline: FINDING: a ClickHouse memory cap is 0 (unlimited); SPEC D13 refuses the run. ...
  exit=1
  ```
  With a per-query default of 4 GiB but no `<constraints>`:
  ```
    max_memory_usage = 8589934592 (a raise above the cap): ACCEPTED
  krn_sql_baseline: FINDING: max_memory_usage is not binding: ... (SPEC D13)
  exit=1
  ```

## 3. Speed

krn's column is B2 step 3 at **1 pool thread**, from ENC-1641
(`b2-results-nvda.md`, engine pin `75a5616`, gated, 3–10 iterations). Step 5 is within
1.2% of step 3 on every row there.

The new-pin (`da161fc`) column comes from this ticket's dump runs. It is **one
iteration per step, run under the lock but not the load gate (1-min load 2.4–6.7), so
it is indicative only**. It shows the new pin did not move these cells. ENC-1750's gated
new-pin grid supersedes both krn columns once it lands.

| day | graph | SQL cold rows/s (p10–p90) | SQL warm rows/s (p10–p90) | krn step 3, old pin, gated | krn step 3, new pin, 1 iter | SQL warm ÷ krn old pin | load start → end (SQL cold, warm) |
|---|---|---:|---:|---:|---:|---:|---|
| 10-27 | default | 573,424 (567,893–587,213) | 587,464 (573,451–600,609) | 84,018 | 83,280 | 7.0× | 2.46 2.76 3.34 → 2.43 2.75 3.33 |
| 10-29 | default | 578,985 (568,831–580,213) | 586,485 (558,582–600,510) | 83,918 | 81,532 | 7.0× | 2.48 2.59 2.95 → 2.48 2.59 2.95 |
| 11-05 | default | 605,758 (592,225–609,701) | 618,646 (616,329–623,598) | 84,480 | 82,995 | 7.3× | 2.40 2.62 2.89 → 2.44 2.62 2.88 |
| 10-27 | wide | 40,283 (40,213–40,366) | 40,281 (39,469–40,433) | 17,964 | 17,977 | 2.2× | 2.35 2.46 2.68 → 2.21 2.40 2.64 |
| 10-29 | wide | 39,732 (39,694–39,784) | 39,739 (39,347–39,839) | 17,810 | 15,193 | 2.2× | 2.27 2.33 2.52 → 2.25 2.30 2.50 |
| 11-05 | wide | 39,888 (39,766–40,207) | 39,960 (39,597–40,296) | 17,931 | 17,830 | 2.2× | 2.17 2.42 2.52 → 2.34 2.43 2.48 |

**Reading the table:**
- **Noise.** No row needed a rerun. Every p10–p90 spread is within 5% of its
  median, and every cell started under the gate.
- **Cold ≈ warm** (within 2.5%). Reading the parts is negligible against the window
  computation.
- **Time to first block.** The first block arrives at 98–99.7% of the query time (for
  example 266.9 ms of 272 ms; `sql-grid.txt`). The window is computed before
  anything streams, so a chart would see nothing until the end.
- **The SQL used one core.** `system.query_log` on the shared server, all runs of
  this ticket:

  | query | rows | wall ms | CPU ms (user + system) |
  |---|---:|---:|---:|
  | default | 155,905 / 176,160 / 959,298 | 266 / 299 / 1,573 | 267 / 298 / 1,661 |
  | wide | 176,160 / 959,298 | 4,429 / 23,955 | 4,419 / 24,103 |

  10-27 wide is left out of that table because its query-log rows mix in the
  no-median diagnostic below.

  CPU time ≈ wall time, so ClickHouse's 12 pinned CPUs bought nothing: a window over
  one ordered frame runs on one thread. krn step 3 is also one thread. So the ratio
  above is core for core.
- **What the wide graph's cost is.** The diagnostic: `wide.sql` without the two
  `median` columns, 10-27, warm, 3 runs. It was not pinned and not part of the grid,
  at load 2.52 → 2.37.

  | query | rows/s | s/query |
  |---|---:|---:|
  | wide.sql | 40,074 | 3.890 |
  | wide.sql without median | 252,657 | 0.617 |

  So `median` is about 84% of the SQL wide time.
- **The work shape differs, and this is a yardstick rather than a like-for-like race.**
  - krn delivers every value to a terminal, as a callback, through the Dispatcher,
    and writes the store.
  - The SQL returns columns.
  - B2 also reads a decoded DBN where the SQL reads L1.

## 4. Values: row-aligned against krn's output bytes

**Method.**
- **krn side.** ENC-1750's `krn_b2_bench --dump-dir` (commit `d1dd3b5` on its
  branch), run at `--threads 1 --iterations 1` per (graph, day). It writes each
  terminal's deliveries as captured (`<terminal>.bin`: symbol, variant index, f64,
  bucket).
  - Binary snapshot sha256:
    `5f95f3d5ec71ef0974050aa606bc83d909870fa782ea3df5a88cbf8c4eb81ae3`.
  - Every dump run printed `IDENTICAL`.
- **SQL side.** `krn_sql_baseline --dump-dir` writes the reference run's columns.
- **The comparison.** `compare_sql_krn.py` compares the two row by row.

**The gate.** Columns that involve no rounding must be bit-identical on every row, or
the comparison exits 1. This is also what proves the two sides are row-aligned. Every
other column is reported, not gated.

The wide graph is a superset of the default graph, and every shared column gave
identical results in both graphs' comparisons. `pull[mean]` / `pull[stddev]` are
bit-identical to krn's own `mean[price]` / `stddev[price]` on every row, so their rows
equal those.

| column | gated | 10-27 bit-identical | 10-29 | 11-05 | max abs dev (10-27 / 10-29 / 11-05) | max rel dev | max ULPs |
|---|---|---:|---:|---:|---|---|---:|
| raw (price) | yes | 155,905/155,905 | 176,160/176,160 | 959,298/959,298 | 0 | 0 | 0 |
| volume (1000-row Σ size) | yes | N/N | N/N | N/N | 0 | 0 | 0 |
| sum[size] | yes | N/N | N/N | N/N | 0 | 0 | 0 |
| min, max [price], [size] | yes | N/N | N/N | N/N | 0 | 0 | 0 |
| range [price], [size] | yes | N/N | N/N | N/N | 0 | 0 | 0 |
| count [price], [size] | yes | N/N | N/N | N/N | 0 | 0 | 0 |
| median [price], [size] | no | N/N | N/N | N/N | 0 | 0 | 0 |
| mean[size] | no | N/N | N/N | N/N | 0 | 0 | 0 |
| mean[price] (= pull[mean]) | no | 3,794 | 4,677 | 48,727 | 2.47e-12 / 2.36e-12 / 3.15e-12 | 1.74e-14 | 1024 |
| sum[price] | no | 3,804 | 4,692 | 48,655 | 2.47e-09 / 2.36e-09 / 3.14e-09 | 1.73e-14 | 1024 |
| stddev[size] | no | 7,349 | 8,359 | 47,946 | 7.97e-09 / 3.96e-09 / 2.28e-08 | 3.07e-14 | 1024 |
| variance[size] | no | 4,291 | 4,766 | 27,141 | 7.26e-03 / 2.78e-03 / 4.52e-02 | 6.13e-14 | 1024 |
| **stddev[price]** (= pull[stddev]) | no | **2** | **2** | **24,677** | 2.88e-08 / 4.10e-08 / 2.20e-06 | 1.23e-06 / 3.64e-06 / **1** | up to 4.5e18 |
| **variance[price]** | no | **2** | **2** | **24,677** | 1.35e-09 / 1.41e-09 / 1.25e-09 | 2.47e-06 / 7.29e-06 / **1** | up to 4.4e18 |

**Which side is right where they differ.** A reference was computed with `math.fsum`
(correctly rounded) over each row's 1000-row window, on random rows per day (seeded).
For stddev it was two-pass.

| column | rows checked per day | krn max rel err | SQL max rel err | rows equal to the reference, krn / SQL |
|---|---:|---:|---:|---|
| stddev[price] | 2,000 | 1.72e-14 / 1.77e-14 / 3.48e-14 | 1.15e-06 / 2.62e-06 / 3.47e-05 | n/a |
| mean[price] | 3,000 | 1.06e-14 / 1.08e-14 / 1.69e-14 | 3.17e-15 / 6.65e-15 / 1.42e-15 | 67 / 765, 91 / 762, 157 / 898 |
| sum[price] | 3,000 | 1.07e-14 / 1.08e-14 / 1.68e-14 | 3.25e-15 / 6.69e-15 / 1.55e-15 | 67 / 777, 91 / 751, 157 / 887 |

**Findings from the reference check:**
- **stddev / variance of price.**
  - The worst non-flat window is 11-05 row 67,780 (range 0.005): krn
    0.00015803480629264735, which equals the reference exactly, against the SQL's
    0.00015800916296307549, 1.6e-4 relative off.
  - The relative deviation of 1 is one row on 11-05 whose 1000-row window has a
    single price (range 0). krn gives 0 and the SQL gives 2.2e-6.
  - 11-05 has 24,678 flat windows. The SQL is exact on 24,677 of them; this is the
    one it is not.
  - The pattern fits a one-pass sum-of-squares formula: about 1e-6 relative error
    on prices of 179–219 whose 1000-row spread is cents. That cause is inferred from
    the error pattern; the ClickHouse source was not read for it.
- **mean / sum of price.** The SQL is closer to the correctly rounded value,
  1.6–12× tighter on its worst row. Both are within 2e-14.
  - krn sums the 1000-value history sequentially, from the oldest value.
  - The two first differ at row 1000, when the window first slides.

**First differing rows, 10-27 (row, ts_ns, krn, SQL, |diff|).** All six cells' first
five rows per column are in `compare-<graph>-<day>.txt`.

```
stddev[price]  2  1793088008546603960  0.047140452079100489  0.047140452032456266  4.66e-11
variance[price] 2 1793088008546603960  0.0022222222222219694 0.0022222222178243101 4.4e-12
mean[price] 1000  1793093729685227062  215.54058999999987    215.54058999999998    1.14e-13
sum[price]  1000  1793093729685227062  215540.58999999988    215540.58999999997    8.73e-11
stddev[size]   4  1793088015481705311  66.808981432139788    66.808981432139802    1.42e-14
variance[size] 4  1793088015481705311  4463.4399999999996    4463.4400000000005    9.09e-13
```

Row 2's price window is the day's first three trades: 214.95, 214.95 and 214.85.
Their population variance, computed in exact rational arithmetic over those doubles
and rounded once, is 0.0022222222222219694. That is krn's value bit for bit. The SQL
is 4.4e-12 off on the third trade of the day.

### Falsifications (must exit 1): 24/24 red

Each mutation is applied in memory to the krn side, and must turn the verdict red:

| mutation | default 10-27 | 10-29 | 11-05 | wide 10-27 | 10-29 | 11-05 |
|---|---|---|---|---|---|---|
| `ulp`: one raw price, one ULP up | red | red | red | red | red | red |
| `drop`: one raw delivery removed | red | red | red | red | red | red |
| `swap`: two adjacent distinct raw prices | red | red | red | red | red | red |
| `gate`: one volume value, one ULP up | red | red | red | red | red | red |

The run cannot pass vacuously: every timed SQL run is checked against the reference
column hashes, and the binary counts the reference rows against `count()`.

## 5. Reproduce

Configure a Release tree with benchmarks:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON
cmake --build build -j"$(nproc)" --target krn_sql_baseline
```

This ticket used `-DKRN_DATA_KRN_COMMIT=da161fc711206e61848ad8963306556c7e6bfd31`.
The SQL does not depend on the engine.

The SQL grid. Day and graph are both defaults:

```
STACK_PORT_OFFSET=50 KRN_SQL_DUMP_DIR=<dir>/sqldump KRN_SQL_CSV=<dir>/sql-runs.csv \
  KRN_SQL_LOCK=<_bench.lock> KRN_SQL_MAX_LOAD=2.5 KRN_SQL_MAX_LOAD5=4 \
  data/bench/run_sql_baseline.sh build
```

The krn reference bytes, using ENC-1750's bench:

```
krn_b2_bench --dbn xnas-itch-<YYYYMMDD>.trades.dbn --graph=<g> --threads 1 \
  --iterations 1 --warmup 0 --dump-dir <dir>/krndump/<g>-<day>
```

The comparison, plus each falsification:

```
python3 -I data/bench/compare_sql_krn.py --graph <g> --krn <dir>/krndump/<g>-<day> \
  --sql <dir>/sqldump/<g>-<day> [--falsify ulp|drop|swap|gate]
```

**Inputs.** The DBNs are `zstd -dc` of the vendor job `XNAS-20261117-R7EH4L6T8P`,
the same files as ENC-1641; their sizes match its §1. The evidence (logs, dumps, the
compare and falsify outputs, and the per-run CSV) is kept outside the repo, in the
ticket's evidence directory `trees/chart-fill-history-regions-computed-by-k/_ENC-1751/`.
