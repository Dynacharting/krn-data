-- ENC-1751: the SQL baseline for B2's WIDE graph, SAME-ALGORITHM variant: wide.sql with
-- stddevPopStable/varPopStable for stddevPop/varPop. krn's stddev/variance are two-pass
-- (BuiltinFunctions.cpp); the plain forms are one-pass sum-of-squares. Both are measured.
-- default.sql plus seven more builtins, each for both listened fields.
--
-- BENCH ONLY. This is a yardstick for what the D1 rule (ClickHouse selects, krn
-- computes) costs in speed. It is never a code path, nothing outside data/bench/
-- may read it, and it never feeds a chart. A deviation from krn is evidence for D1,
-- not a defect to reconcile. Chart-fill SPEC §2 D-d; data-layer D1, D2.
--
-- Column mapping: see default.sql. The seven added builtins, per krn
-- BuiltinFunctions.cpp at da161fc, over the same 1000-row history frame:
--   sum       sequential double sum                    -> sum
--   min, max                                           -> min, max
--   median    sort; odd n the middle value, even n (a+b)*0.5
--                                                      -> median (ClickHouse's
--             reservoir `quantile`, exact below 8192 values, interpolated)
--   variance  population, 0 below 2 values             -> varPop
--   range     max - min, 0 below 2 values              -> max - min
--   count     the frame length                         -> count()
SELECT
    ts_ns,
    p                          AS raw,
    avg(p)       OVER w        AS mean_price,
    stddevPopStable(p) OVER w        AS stddev_price,
    avg(s)       OVER w        AS mean_size,
    stddevPopStable(s) OVER w        AS stddev_size,
    sum(s)       OVER w        AS volume,
    sum(p)       OVER w        AS sum_price,
    sum(s)       OVER w        AS sum_size,
    min(p)       OVER w        AS min_price,
    min(s)       OVER w        AS min_size,
    max(p)       OVER w        AS max_price,
    max(s)       OVER w        AS max_size,
    median(p)    OVER w        AS median_price,
    median(s)    OVER w        AS median_size,
    varPopStable(p)    OVER w        AS variance_price,
    varPopStable(s)    OVER w        AS variance_size,
    max(p) OVER w - min(p) OVER w AS range_price,
    max(s) OVER w - min(s) OVER w AS range_size,
    toFloat64(count() OVER w)  AS count_price,
    toFloat64(count() OVER w)  AS count_size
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
