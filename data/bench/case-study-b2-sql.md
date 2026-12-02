# Case study: one chart graph, as a krn request and as SQL (ENC-1849)

> **BENCH ONLY.** The SQL below is a yardstick, never a code path: ClickHouse selects,
> krn computes, one implementation of every operator (data-layer D1/D2).

## What was compared

One chart graph over a rolling 1000-trade window (price; mean and stddev of price and of
size; volume) was computed two ways over the same 155,905 / 176,160 / 959,298 NVDA trades
(2026-10-27 / 10-29 / 11-05): by krn (engine `da161fc`, B2 step 3, one pool thread,
reading the decoded vendor DBN), and by ClickHouse window-function SQL over the L1 table
`krn.trades` (ClickHouse 25.3.14.14, memory caps 8 GiB server / 4 GiB per query in force).
B1 is the transport ceiling: rows arriving in krn's process from L1, no compute (its own
run, on another capped ClickHouse instance). The machine is an AMD Ryzen 7 5800XT
(8 cores / 16 threads, 62 GB), shared with other sessions; every grid row or cell started
under the shared bench lock and a load gate. A "wide" graph adds seven more builtins
(sum, min, max, median, variance, range, count).

## Side by side: the default graph

**krn: what a client sends** — five requests, verbatim from `defaultRequests()` in
[`krn_b2_bench.cpp`](krn_b2_bench.cpp) (`%S` is the ticker, here `NVDA`):

```json
{"key":1,"streamKey":"%S","field":"price"}
{"key":2,"streamKey":"%S","field":"mean"}
{"key":3,"streamKey":"%S","field":"stddev"}
{"key":4,"streamKey":"%S","field":"price",
                     "node":{"type":"Aggregate","arity":2,"inputs":[
                       {"type":"AtomicAccessor","streamKey":"%S","field":"mean"},
                       {"type":"AtomicAccessor","streamKey":"%S","field":"stddev"}]}}
{"key":5,"streamKey":"%S","field":"size",
                     "pipeline":[{"type":"Worker","fn":"sum"}]}
```

**ClickHouse SQL: the same computation** — [`sql_baseline/default-stable.sql`](sql_baseline/default-stable.sql),
verbatim with its 32-line header comment trimmed:

```sql
-- [trimmed: header comment, lines 1-32 of default-stable.sql]
SELECT
    ts_ns,
    p                     AS raw,
    avg(p)       OVER w   AS mean_price,
    stddevPopStable(p) OVER w   AS stddev_price,
    avg(s)       OVER w   AS mean_size,
    stddevPopStable(s) OVER w   AS stddev_size,
    sum(s)       OVER w   AS volume
FROM
(
    SELECT
        toUnixTimestamp64Nano(ts_event) AS ts_ns,
        provider_seq,
        toFloat64(price) / 1e9          AS p,
        toFloat64(size)                 AS s
    FROM krn.trades
    WHERE symbol = 'NVDA'
      AND ts_event >= toDateTime64({day:Date}, 9, 'UTC')
      AND ts_event <  toDateTime64({day:Date} + 1, 9, 'UTC')
)
WINDOW w AS (ORDER BY ts_ns, provider_seq ROWS BETWEEN 999 PRECEDING AND CURRENT ROW)
ORDER BY ts_ns, provider_seq
```

The 1000-row frame is krn's `taHistoryMax = 1000` field history; `volume` is krn's
`Worker(sum)`, which also keeps the last 1000 values. "Same-algorithm" SQL uses the
two-pass `stddevPopStable`, as krn does; "one-pass" SQL (`default.sql`) uses
ClickHouse's faster `stddevPop`.

## The numbers

Rows/s, NVDA trades. B1 is native protocol, warm. krn is step 3 at one pool thread
(10-27 default is the rerun of a noisy row, §3.1). SQL is warm. All from §4 of the B2 results file.

| day | graph | B1 (transport only) | krn step 3 | SQL same-algorithm | SQL one-pass |
|---|---|---:|---:|---:|---:|
| 10-27 | default | 13.26M | 86,743 | 81,988 | 587,464 |
| 10-29 | default | 13.75M | 83,644 | 85,394 | 586,485 |
| 11-05 | default | 17.25M | 84,421 | 85,583 | 618,646 |
| 10-27 | wide | 13.26M | 17,932 | 22,783 | 40,281 |
| 10-29 | wide | 13.75M | 18,083 | 22,590 | 39,739 |
| 11-05 | wide | 17.25M | 18,696 | 22,614 | 39,960 |

**Do the answers agree?** On every day and both graphs, in both SQL variants, raw,
volume, min, max, range, count, sum and mean of size, and median are **bit-identical to
krn on every row**. The order-dependent columns differ in the last bits: mean and sum of
price, and stddev and variance of size, by at most 6.2e-14 relative in either variant.
stddev and variance of price differ more:

| SQL variant | stddev[price] max rel. deviation from krn | variance[price] |
|---|---:|---:|
| same-algorithm | 4.16e-11 | 8.33e-11 |
| one-pass | 1.23e-6 / 3.64e-6 / **1** | 2.47e-6 / 7.29e-6 / **1** |

(One-pass by day, 10-27 / 10-29 / 11-05. The 1, i.e. 100%, is 11-05 row 2: a window of
three trades at one price, where krn's stddev is 0 and the one-pass SQL's is 2.2e-6.)

Checked against an exact reference, krn is within 3.5e-14 on stddev of price; one-pass
SQL is up to 1.6e-4 off on a non-flat window.

## What it means

1. **The B2 vs B1 gap is the windowed recompute, not the transport.** B1 is 153–204×
   faster than krn's step 3 on the default graph and 739–923× on the wide graph; the
   time goes into recomputing statistics over 1000-value windows on every record.
2. **SQL is no faster at equal algorithm, on the default graph.** Same-algorithm SQL runs
   at 0.95–1.02× krn's step 3 there, and 1.21–1.27× on the wide graph.
3. **One-pass SQL buys speed with error.** It is about 7× krn on the default graph and
   2.2× on the wide graph, but its stddev and variance of price agree with krn only to
   about 1e-6 (up to 7.3e-6, and 100% on one flat window).
4. **So the D1 rule costs little speed.** A second implementation of an operator is a
   second set of answers; the only big SQL speed-up comes from exactly that.

## Full results

- [`b2-results-nvda-da161fc.md`](b2-results-nvda-da161fc.md): B2 at krn `da161fc`, B2 vs
  B1, where the time goes (ENC-1750).
- [`sql-baseline-nvda.md`](sql-baseline-nvda.md): the SQL baseline, cold and warm, and the
  row-by-row value comparison (ENC-1751).
- [`b1_nvda_results.md`](b1_nvda_results.md): B1, the transport-only figures (ENC-1662).
