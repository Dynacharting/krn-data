SELECT avg(price) FROM krn.trades WHERE symbol IN ('NVDA') AND ts_event >= fromUnixTimestamp64Nano(toInt64(1000), 'UTC') AND ts_event < fromUnixTimestamp64Nano(toInt64(2000), 'UTC')
SELECT sumIf(size, aggressor = 'B') FROM krn.trades WHERE symbol IN ('NVDA')
SELECT ts_event, price, avg(price) OVER (ORDER BY ts_event ROWS 19 PRECEDING) FROM krn.trades WHERE symbol IN ('NVDA')
SELECT ts_event, lagInFrame(price) FROM krn.trades WHERE symbol IN ('NVDA')
SELECT symbol FROM krn.trades WHERE symbol IN ('NVDA') GROUP BY symbol
SELECT toStartOfMinute(ts_event) FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') AND intDiv(provider_seq, 60) = 3
SELECT price * size FROM krn.trades WHERE symbol IN ('NVDA')
SELECT abs(price) FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price AS px FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') ORDER BY symbol, ts_event, provider_seq LIMIT 1000
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') AND price > 100
SELECT * FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price FROM (SELECT price FROM krn.trades) WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') -- comment hiding nothing
SELECT price FROM krn.trades WHERE symbol IN ('NVDA'); SELECT 1
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') SETTINGS max_memory_usage = 0
SELECT price FROM krn.bars WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') ORDER BY price
SELECT DISTINCT price FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades FINAL WHERE symbol IN ('NVDA')
SELECT price, 1 FROM krn.trades WHERE symbol IN ('NVDA')
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') OR symbol = 'MSFT'
SELECT price FROM krn.trades WHERE symbol IN ('NVDA') AND ts_event >= now()
SELECT price FROM system.trades WHERE provider_seq < 10
