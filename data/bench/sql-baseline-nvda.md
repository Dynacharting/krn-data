# SQL baseline for B2: NVDA trades, 3 days × 2 graphs (ENC-1751)

This file is chart-fill SPEC §2 D-d. It writes B2's two graphs from `krn_b2_bench`,
the default graph and the wide graph, as ClickHouse window-function SQL over the same
three NVDA days. It then measures two things against krn's B2:
- rows/s;
- the value deviation, row by row, against krn's output.

> **BENCH ONLY. Data-layer D1 and D2 are untouched.** ClickHouse selects; krn computes.
> There is one implementation of every operator. The SQL here is a yardstick for what
> that rule costs in speed. It is never a code path and it never feeds a chart.
> `git grep -n -e default.sql -e wide.sql -e -stable.sql -e sql_baseline -- data/src data/include`
> prints nothing. Outside `data/bench/`, only two places mention it:
> - the `KRN_DATA_BUILD_BENCHMARKS` block in `data/CMakeLists.txt`;
> - the B2/B1 notes in `CLAUDE.md`.

## Verdict

1. **Speed, same algorithm.** krn's stddev and variance are two-pass. The SQL that
   computes the same thing (`*-stable.sql`, using `stddevPopStable` / `varPopStable`)
   runs at:
   - **default graph: parity with krn**, 0.98–1.02× (82–86k rows/s against krn's
     84k);
   - **wide graph: 1.26× krn** (22.6k against 18k).

   ClickHouse uses one core per query: server CPU time equals wall time. krn step 3
   drives the graph on a single ingress thread. Its whole process, which includes
   the decode and steps 1, 2 and 5, uses 1.2–1.4 cores; step 3's own CPU time was
   not measured separately (§3).
2. **Speed, cheap algorithm.** ClickHouse's one-pass `stddevPop` / `varPop`
   (`default.sql`, `wide.sql`) is **7× krn on the default graph and 2.2× on the wide
   graph**. It buys that speed with accuracy:
   - it is up to 1.6e-4 relative off the exact value;
   - it returns 2.2e-6 for a window whose prices are all equal.

   The first version of this file quoted 7× as the verdict. The refuter pass caught
   that this was not a like-for-like comparison, so the result is now two separate
   numbers.
3. **Values.** In both SQL variants, on all 3 days × 2 graphs, every deterministic
   column is **bit-identical on N/N rows**. Those columns are raw, volume, min, max,
   range, count, and sum and mean of sizes. median is also bit-identical on every
   row. The order-dependent columns differ:
   - **Same-algorithm SQL.** stddev and variance of price agree with krn to 4e-11 and
     8e-11 relative. Against an exact reference, krn is within 3.5e-14. The SQL is
     4.2e-11 off at worst, on the rows where it differs most from krn.
   - **One-pass SQL.** stddev and variance of price agree with krn only to about 1e-6
     relative. One row is off by 100%: its 3-trade window is a single price, and the
     SQL returns 2.2e-6.
   - **All variants.** mean and sum of price, and stddev and variance of size, agree
     to 6e-14. On mean and sum of price, the SQL is the closer of the two to the
     correctly rounded value.

**What this means for D1.** On equal algorithms, SQL is no faster than krn on the
default graph and 1.26× on the wide graph, so no big speed gap argues against D1.
SQL is 7× faster only with an operator whose answers differ from krn's at 1e-6. That
is the D1 point: a second implementation of an operator is a second set of answers.

## 1. What runs

| | krn B2 | SQL baseline |
|---|---|---|
| input | the retained vendor DBN (`xnas-itch-<day>.trades.dbn`), decoded | L1 `krn.trades` on the shared capped ClickHouse (offset 50) |
| rows | 155,905 / 176,160 / 959,298 NVDA trades (10-27 / 10-29 / 11-05) | the same counts, checked against `count()` on every cell; the raw gate shows they are the same rows in the same order |
| graph | `defaultRequests()` / `wideRequests()` in `krn_b2_bench.cpp` | `data/bench/sql_baseline/{default,wide}{,-stable}.sql` |
| timed | step 3 (`inlineDagDrive`), per record, through `Dispatcher` into captured terminals | from `Select` to the last row consumed by the client, over the native protocol (clickhouse-cpp 2.6.2), with columns hashed as they arrive |
| output per trade | 8 deliveries (default) / 22 (wide) | 6 value columns (default) / 20 (wide), plus `ts_ns` |

**Semantics, read from krn at `da161fc`:**
- **The window.** Each builtin keeps a per-(symbol, field) history capped at
  `taHistoryMax = 1000` (`Config.hpp`, `Dispatcher::ingest`). The SQL frame is
  `ROWS BETWEEN 999 PRECEDING AND CURRENT ROW`, ordered by `(ts_event, provider_seq)`.
  That key is unique on all three days, and 11-05 has 456,703 duplicate `ts_ns`, so
  `provider_seq` matters.
- **`volume` is a 1000-row rolling sum, not a running total.** It is `Worker(sum)`,
  and `Worker` keeps the last `MAX_ACC = 1000` values (`Worker.hpp:52`). The ticket
  text said "running sum"; the SQL follows the engine. The bit-identical gate on
  volume confirms it.
- **The interleave.** A trade carries `price` and `size`. The Dispatcher recomputes
  each builtin once per listened field, price first (`std::map` order), into one bare
  key. So `mean`, `stddev` and the wide graph's builtins deliver twice per trade:
  price, then size. `pull` is `Aggregate(mean, stddev)` of price. The comparator
  splits even deliveries from odd ones. The gate on mean of sizes proves the split,
  and the `slot` falsification shows that a swap is caught.
- **stddev and variance** are population, two-pass (mean first, then squared
  deviations), and 0 below 2 values (`BuiltinFunctions.cpp:106-128`).
  - `stddevPopStable` / `varPopStable` compute the same quantity, numerically stably.
  - `stddevPop` / `varPop` are ClickHouse's one-pass forms.
- **median.** krn sorts, then takes the middle value or `(a+b)*0.5`. ClickHouse's
  `median` agrees on every row at n ≤ 1000.
- **Price scaling.** Price is `double(int64) / 1e9` on both sides.

## 2. Setup and confound control (data-layer D13)

- **Machine.** AMD Ryzen 7 5800XT (16 threads), kernel 7.3.4-200.fc44, ClickHouse
  25.3.14.14 in `encultured-clickhouse-50`.
- **Memory caps.** They are read back from the running server on every cell:
  `max_server_memory_usage = 8589934592` (against the 60.6 GB the 0.9 × RAM default
  would give) and `max_memory_usage = 4294967296`. Both evasions, a raise to 8 GiB
  and `= 0`, were refused with SETTING_CONSTRAINT_VIOLATION (452) on every cell.
- **Cores.** Every server thread was pinned to CPUs 0-5,8-13, and the client ran on
  CPU 7. Each server process's original affinity was restored afterwards. No shared
  config changed.
- **Load gate.** Every (graph, day) ran under the shared `_bench.lock` with ENC-1641's
  gate: 1-minute load < 2.5 and 5-minute load < 4. The gate is checked at the start
  of each (graph, day), not before every run inside it. Inside cells the 1-minute
  load peaked at 2.92 in the one-pass grid (`sql-runs.csv`) and at 2.45 in the
  same-algorithm grid (`sql-runs-stable.csv`). Start and end loads are in the tables below.
- **Iterations.**
  - Cold: 5 timed runs. Before each, the mark, uncompressed, query and mmap caches
    are dropped and the `krn.trades` files are evicted with `posix_fadvise`. A
    `mincore` read-back must then show 0 resident pages.
  - Warm: 1 untimed run, then 7 timed runs.
  - Every timed run must reproduce the reference column hashes, or the run is a
    finding (exit 1). All of them did.
- **The refusal (acceptance a).** `krn_sql_baseline` exits 1 before running anything
  unless the caps are in force. This was shown on throwaway containers
  (`enc1751-uncapped-probe`, same image, port 19751, since removed), never on the
  shared server:

  | probe server | runner's output | exit |
  |---|---|---|
  | no caps at all | `a ClickHouse memory cap is 0 (unlimited)` | 1 |
  | per-query cap and constraints, no server cap | `max_server_memory_usage is the ratio-derived default (60596943667 ~ 0.900000 x RAM), i.e. no server cap is configured` | 1 |
  | server cap, per-query default without `<constraints>` | `max_memory_usage = 8589934592 (a raise above the cap): ACCEPTED` → `max_memory_usage is not binding` | 1 |

  The second row is new since the refuter pass. `system.server_settings` reports the
  *effective* server cap, which on an unconfigured server is 0.9 × RAM and never 0.
  So the original "server cap is 0" check could not fire on a server with no cap.

## 3. Speed

**krn columns:**
- "old pin" is B2 step 3 at 1 pool thread from ENC-1641 (`b2-results-nvda.md`, engine
  `75a5616`, gated, 3–10 iterations).
- "new pin" is engine `da161fc`, ENC-1750's binary at 1 pool thread, 3 iterations
  after 1 warm-up, CPUs 2,3, under the lock. The load gate was checked before taking
  the lock. It was measured here for
  10-27 only: 83,668 rows/s (default) and 18,150 (wide), within 0.4% / 1.0% of the
  old pin.

ENC-1750's gated new-pin grid supersedes the krn column once it lands.

**Caveat on step 3.** `b2-results-nvda.md` §7 warns that at one thread, step 3's cost
may partly be the harness's capture sink. Step 2 at one thread is 94.6–96.2k on the
default graph and 17.0–17.2k on the wide graph. Against step 2, the same-algorithm
default ratio would be about 0.85–0.90×.

### Same algorithm (`default-stable.sql`, `wide-stable.sql`)

| day | graph | SQL cold rows/s (p10–p90) | SQL warm rows/s (p10–p90) | krn step 3, old pin | SQL warm ÷ krn | load start → end |
|---|---|---:|---:|---:|---:|---|
| 10-27 | default | 81,549 (81,430–81,617) | 81,988 (81,885–82,169) | 84,018 | 0.98× | 2.45 2.62 2.63 → 2.37 2.59 2.62 |
| 10-29 | default | 84,840 (84,598–84,925) | 85,394 (85,289–85,448) | 83,918 | 1.02× | 1.42 2.38 2.66 → 1.31 2.26 2.61 |
| 11-05 | default | 85,399 (85,274–85,561) | 85,583 (85,530–85,723) | 84,480 | 1.01× | 1.20 1.31 1.80 → 1.16 1.23 1.70 |
| 10-27 | wide | 22,621 (22,537–22,698) | 22,783 (22,674–22,804) | 17,964 | 1.27× | 1.87 1.97 1.90 → 1.21 1.73 1.82 |
| 10-29 | wide | 22,526 (22,418–22,548) | 22,590 (22,466–22,617) | 17,810 | 1.27× | 1.16 1.41 1.65 → 1.60 1.46 1.64 |
| 11-05 | wide | 22,608 (22,564–22,632) | 22,614 (22,563–22,677) | 17,931 | 1.26× | 1.28 1.65 1.84 → 1.12 1.16 1.49 |

### One-pass (`default.sql`, `wide.sql`)

| day | graph | SQL cold rows/s (p10–p90) | SQL warm rows/s (p10–p90) | krn step 3, old pin | SQL warm ÷ krn | load start → end |
|---|---|---:|---:|---:|---:|---|
| 10-27 | default | 573,424 (567,893–587,213) | 587,464 (573,451–600,609) | 84,018 | 7.0× | 2.46 2.76 3.34 → 2.43 2.75 3.33 |
| 10-29 | default | 578,985 (568,831–580,213) | 586,485 (558,582–600,510) | 83,918 | 7.0× | 2.48 2.59 2.95 → 2.48 2.59 2.95 |
| 11-05 | default | 605,758 (592,225–609,701) | 618,646 (616,329–623,598) | 84,480 | 7.3× | 2.40 2.62 2.89 → 2.44 2.62 2.88 |
| 10-27 | wide | 40,283 (40,213–40,366) | 40,281 (39,469–40,433) | 17,964 | 2.2× | 2.35 2.46 2.68 → 2.21 2.40 2.64 |
| 10-29 | wide | 39,732 (39,694–39,784) | 39,739 (39,347–39,839) | 17,810 | 2.2× | 2.27 2.33 2.52 → 2.25 2.30 2.50 |
| 11-05 | wide | 39,888 (39,766–40,207) | 39,960 (39,597–40,296) | 17,931 | 2.2× | 2.17 2.42 2.52 → 2.34 2.43 2.48 |

**Reading the tables:**
- **No noisy rows.** Every p10–p90 spread is within 5% of its median, and in the
  same-algorithm grid within 0.6%. Every cell started under the gate, so none needed
  a rerun.
- **Cold ≈ warm**, within 2.5%. Reading the parts is negligible next to the window
  computation.
- **Nothing streams early.** The first block arrives at 98–99.7% of the query time
  (`sql-grid*.txt`): the window is computed before anything streams.
- **Where the time goes.** Moving to the two-pass stable form costs 7× on the default
  graph, and accounts for most of the time there.
  - In the one-pass wide query, `median` takes about 84% of the time. A diagnostic
    without the two `median` columns ran at 253k rows/s against 40k with them.
  - That diagnostic was 10-27 warm, 3 runs, unpinned, outside the gate, at load
    2.5. Treat it as an attribution only, not a speed figure.
- **One core each.** The ClickHouse side is from `system.query_log`: medians over the
  14 queries of each grid cell (reference, 5 cold, 1 warm-up, 7 warm).

  | query | 10-27 wall / CPU ms | 10-29 | 11-05 |
  |---|---|---|---|
  | default | 262 / 262 | 298 / 296 | 1,564 / 1,653 |
  | wide | 3,864 / 3,852 | 4,422 / 4,413 | 23,972 / 24,104 |
  | default-stable | 1,900 / 1,897 | 2,061 / 2,056 | 11,209 / 11,284 |
  | wide-stable | 6,858 / 6,841 | 7,804 / 7,782 | 42,380 / 42,468 |

  On the krn side, `/usr/bin/time` over the whole 10-27 process covers all four
  steps, the warm-up and the reference:
  - default graph: 27.4 s wall, 33.9 s user + 3.7 s sys;
  - wide graph: 139.4 s wall, 151.8 s user + 13.4 s sys.

  That gives 1.37 and 1.18 cores for the whole process, against ≤ 1.06 for the SQL.
  The process figure includes the decode and steps 1, 2 and 5, and steps 1 and 2
  use the pool thread beside ingress. So it does not give step 3's own core count,
  which was not measured. Step 3 runs the graph on the ingress thread alone.
  - The default krn CPU run started at 1-minute load 2.53, just over the gate: the
    gate passed at 2.42, and the load rose while waiting on the lock.
  - For 10-27 one-pass, `query_log` also holds earlier development runs. Medians
    over every 10-27 query are 266 / 264 ms rather than 262 / 262. Every other cell
    holds exactly its 14 grid queries.
- **Different work shapes.** This is a yardstick, not a like-for-like race:
  - krn delivers every value to a terminal through the Dispatcher, as a callback, and
    writes the store;
  - the SQL returns columns;
  - B2 reads a decoded DBN where the SQL reads L1.

## 4. Values: row-aligned against krn's output bytes

**Method:**
- **krn side.** ENC-1750's `krn_b2_bench --dump-dir` (commit `d1dd3b5` on its
  branch), run with `--threads 1 --iterations 1` for each (graph, day). It writes
  each terminal's deliveries as captured: `<terminal>.bin` holds the symbol, the
  variant index, the f64 value and the bucket.
  - Binary snapshot sha256:
    `5f95f3d5ec71ef0974050aa606bc83d909870fa782ea3df5a88cbf8c4eb81ae3`.
  - Every dump run printed `IDENTICAL`.
- **SQL side.** `krn_sql_baseline --dump-dir` writes the reference run's columns.
- **Comparison.** `compare_sql_krn.py` compares the two dumps row by row.

**The gate.** Deterministic columns must be bit-identical on every row, or the
comparison exits 1. The other columns are reported, not gated. The ULP column is the
exact integer distance between the doubles.

The wide graph is a superset of the default graph. Every column the two share gave
identical results in both graphs' comparisons. `pull[mean]` and `pull[stddev]` are
bit-identical to krn's own `mean[price]` and `stddev[price]` on every row.

**All four SQL variants, every day — the gated columns and the exact ones:**

| column | gated | 10-27 | 10-29 | 11-05 |
|---|---|---:|---:|---:|
| raw (price) | yes | 155,905/155,905 | 176,160/176,160 | 959,298/959,298 |
| volume (1000-row Σ size) | yes | N/N | N/N | N/N |
| sum[size], mean[size] | yes | N/N | N/N | N/N |
| min, max, range, count — [price] and [size] | yes | N/N | N/N | N/N |
| median [price], [size] | no | N/N | N/N | N/N |

**Order-dependent columns: rows bit-identical to krn, and the maximum deviation over
the three days (10-27 / 10-29 / 11-05).**

| column | SQL variant | bit-identical rows | max abs dev | max rel dev | max ULPs |
|---|---|---|---|---|---:|
| mean[price] (= pull[mean]) | both | 3,794 / 4,677 / 48,727 | 3.15e-12 | 1.74e-14 | 111 |
| sum[price] | both | 3,804 / 4,692 / 48,655 | 3.14e-09 | 1.73e-14 | 108 |
| **stddev[price]** (= pull[stddev]) | **stable** | 22 / 17 / 24,783 | 3.63e-13 | **4.16e-11** | 371,660 |
| **variance[price]** | **stable** | 12 / 13 / 24,724 | 3.40e-13 | **8.33e-11** | 736,783 |
| stddev[price] | one-pass | 2 / 2 / 24,677 | 2.20e-06 | 1.23e-06 / 3.64e-06 / **1** | 4.5e18 |
| variance[price] | one-pass | 2 / 2 / 24,677 | 1.41e-09 | 2.47e-06 / 7.29e-06 / **1** | 4.4e18 |
| stddev[size] | stable | 6,197 / 6,991 / 40,149 | 2.24e-08 | 3.10e-14 | 231 |
| stddev[size] | one-pass | 7,349 / 8,359 / 47,946 | 2.28e-08 | 3.07e-14 | 226 |
| variance[size] | stable | 3,090 / 3,352 / 19,236 | 4.42e-02 | 6.19e-14 | 421 |
| variance[size] | one-pass | 4,291 / 4,766 / 27,141 | 4.52e-02 | 6.13e-14 | 412 |

The absolute deviations on variance[size] look large only because the size variance
itself is in the thousands. Relative to the values, they are 6e-14.

**Which side is right where they differ.** For each row checked, a reference was
computed with `math.fsum` (correctly rounded) over the row's 1000-row window. The rows
are a random **sample**, seeded with 1751, so the maxima below are sample maxima, not
worst cases. For stddev the reference is two-pass.

| column | rows per day | krn max rel err | SQL stable max rel err | SQL one-pass max rel err |
|---|---:|---|---|---|
| stddev[price] | 2,000 | 1.72e-14 / 1.77e-14 / 3.48e-14 | 6.56e-12 / 6.15e-12 / 1.12e-11 | 1.15e-06 / 2.62e-06 / 3.47e-05 |
| mean[price] | 3,000 | 1.06e-14 / 1.08e-14 / 1.69e-14 | 3.17e-15 / 6.65e-15 / 1.42e-15 | (same columns) |
| sum[price] | 3,000 | 1.07e-14 / 1.08e-14 / 1.68e-14 | 3.25e-15 / 6.69e-15 / 1.55e-15 | (same columns) |

**What the reference check shows:**
- **stddev and variance of price.** krn is the accurate side, to within 3.5e-14.
  - Stable SQL is within 1.1e-11 on the random sample in the table above. It was also
    checked on the rows where it differs most from krn, again in exact rational
    arithmetic: 4.16e-11 on 11-05 rows 271,608 and 136,861, and 1.32e-11 on 10-29
    row 155,482. krn is within 2.3e-14 on each of those rows. Stable SQL is exact (0)
    on all 24,678 windows of 11-05 whose prices are all equal.
  - One-pass SQL's worst non-flat row is 11-05 row 67,780, where the window's range
    is 0.005. krn gives 0.00015803480629264735, the exact value. One-pass SQL gives
    0.00015800916296307549, 1.6e-4 relative off.
  - One-pass SQL's relative deviation of 1 is 11-05 **row 2**. That window holds the
    day's first three trades, all at one price. krn gives 0; one-pass SQL gives
    2.2e-6. The other 24,677 flat windows of 11-05 are exact 0 in both SQL variants.
  - The one-pass error pattern fits a sum-of-squares formula: about 1e-6 relative on
    prices of 179–219 whose 1000-row spread is in cents. That cause is inferred from
    the pattern; the ClickHouse source was not read.
- **mean and sum of price.** The SQL is closer to the correctly rounded value, by 1.6
  to 12× on the worst row. Both sides are within 2e-14. krn sums its 1000-value
  history sequentially from the oldest value. The two first differ at row 1000, when
  the window first slides.

**First differing rows, 10-27, one-pass SQL (row, ts_ns, krn, SQL, |diff|).** All
twelve comparisons' first five rows per column are in `compare-<variant>-<day>.txt`.

```
stddev[price]  2  1793088008546603960  0.047140452079100489  0.047140452032456266  4.66e-11
variance[price] 2 1793088008546603960  0.0022222222222219694 0.0022222222178243101 4.4e-12
mean[price] 1000  1793093729685227062  215.54058999999987    215.54058999999998    1.14e-13
stddev[size]   4  1793088015481705311  66.808981432139788    66.808981432139802    1.42e-14
```

Row 2's price window holds the day's first three trades: 214.95, 214.95 and 214.85.
Their population variance, computed in exact rational arithmetic over those doubles
and rounded once, is 0.0022222222222219694. That is krn's value bit for bit. One-pass
SQL is 4.4e-12 off on the third trade of the day.

### Falsifications (must be red): 60/60

Each mutation is applied in memory to the krn side. "Red" means exit 1 **and** a
`MISMATCH (gate)` line; since the refuter pass, a crash exits 2 and cannot pass for
red.

| mutation | default | wide | default-stable | wide-stable |
|---|---|---|---|---|
| `ulp`: one raw price, one ULP up | 3/3 red | 3/3 | 3/3 | 3/3 |
| `drop`: one raw delivery removed | 3/3 | 3/3 | 3/3 | 3/3 |
| `swap`: two adjacent distinct raw prices | 3/3 | 3/3 | 3/3 | 3/3 |
| `gate`: one volume value, one ULP up | 3/3 | 3/3 | 3/3 | 3/3 |
| `slot`: one mean price/size pair swapped (a wrong interleave) | 3/3 | 3/3 | 3/3 | 3/3 |

The run cannot pass vacuously:
- every timed SQL run is checked against the reference column hashes;
- the binary checks the reference row count against `count()`.

## 5. Reproduce

Configure:

```
cmake -B build -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON
cmake --build build -j"$(nproc)" --target krn_sql_baseline
```

This ticket used `-DKRN_DATA_KRN_COMMIT=da161fc711206e61848ad8963306556c7e6bfd31`.
The SQL does not depend on the engine.

SQL grid:

```
STACK_PORT_OFFSET=50 KRN_SQL_GRAPHS="default wide default-stable wide-stable" \
  KRN_SQL_DUMP_DIR=<dir>/sqldump KRN_SQL_CSV=<dir>/sql-runs.csv \
  KRN_SQL_LOCK=<_bench.lock> KRN_SQL_MAX_LOAD=2.5 KRN_SQL_MAX_LOAD5=4 \
  data/bench/run_sql_baseline.sh build
```

krn reference bytes (ENC-1750's bench):

```
krn_b2_bench --dbn xnas-itch-<YYYYMMDD>.trades.dbn --graph=<g> --threads 1 \
  --iterations 1 --warmup 0 --dump-dir <dir>/krndump/<g>-<day>
```

Comparison (`<g>` is default or wide, for the -stable variants too):

```
python3 -I data/bench/compare_sql_krn.py --graph <g> --krn <dir>/krndump/<g>-<day> \
  --sql <dir>/sqldump/<variant>-<day> [--falsify ulp|drop|swap|gate|slot]
```

**Inputs.** The DBNs are `zstd -dc` of vendor job `XNAS-20261117-R7EH4L6T8P`, the same
files as ENC-1641.

**Evidence.** Logs, dumps, the compare and falsify outputs, the per-run CSVs, the krn
CPU runs and the three cap probes are kept outside the repo, in the ticket's evidence
directory `trees/chart-fill-history-regions-computed-by-k/_ENC-1751/`. The
`full_run.sh` and `full_run2.sh` there are the exact sequences that ran.
