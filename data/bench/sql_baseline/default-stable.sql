-- ENC-1751: the SQL baseline for B2's DEFAULT graph, SAME-ALGORITHM variant: default.sql with
-- stddevPopStable for stddevPop. krn's stddev/variance are two-pass (BuiltinFunctions.cpp);
-- stddevPop/varPop are one-pass sum-of-squares, the Stable forms are not. Both are measured.
--
-- BENCH ONLY. This is a yardstick for what the D1 rule (ClickHouse selects, krn
-- computes) costs in speed. It is never a code path, nothing outside data/bench/
-- may read it, and it never feeds a chart. A deviation from krn is evidence for D1,
-- not a defect to reconcile. Chart-fill SPEC §2 D-d; data-layer D1, D2.
--
-- One output row per input trade, in (ts_event, provider_seq) order. {day:Date} is a
-- ClickHouse query parameter; run_sql_baseline.sh / krn_sql_baseline substitute it.
--
-- How each column maps to krn at da161fc:
--   raw            Listener on `price`. RecordFieldSource serves
--                  double(int64 price) / double(1e9); toFloat64(price) / 1e9 is the
--                  same single IEEE division.
--   *_price/*_size the Dispatcher builtins over the per-(symbol, field) history
--                  deque, capped at taHistoryMax = 1000 (Dispatcher.cpp ingest,
--                  hist.pop_front past _maxHistory): a 1000-row frame ending at the
--                  current row. With atomicKeyNamespaceByField=false krn computes
--                  each builtin for BOTH listened fields into one bare key, so its
--                  `mean` terminal receives mean(price), mean(size), mean(price), …
--                  per trade. Here the two fields are separate columns: a semantic
--                  difference in presentation, not in value.
--                  stddev is POPULATION stddev in krn (BuiltinFunctions.cpp), and 0
--                  for fewer than 2 values, as stddevPop is.
--   pull           krn's Aggregate(mean, stddev) clocked by price is the price pair
--                  sampled at each price; it is compared against mean_price and
--                  stddev_price, so it needs no column of its own.
--   volume         Worker(sum) over `size`. Worker keeps the last MAX_ACC = 1000
--                  values (Worker.hpp), so this is a 1000-row ROLLING sum, not a
--                  running total.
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
