# MBO-derived trades vs the `trades` table, NVDA (ENC-1777)

The light check of chart fill D-i (`specs/2026-12-01-chart-fill/SPEC.md` §D-i, §2.5). A tree
that needs the book reads `book_events` only and takes its trades from the MBO executions. A
trades-only tree reads `trades`. This report says how far apart those two sets of trades are.
It is a report, not a gate (Nick: "this is just experimental").

## Verdict

**After ENC-2022 (krn-common `0e8db10`, pinned by ENC-2027): identical on all three days.**
Every trade matches exactly on event time, price, size and aggressor, with 0 only-MBO and 0
only-trades, and every one-minute bar is identical. See "After the fix" below.

Before that fix (krn-common `0973da2`, ENC-1777):

- **2026-10-29: identical.** All 176,160 trades match exactly on event time, price, size and
  aggressor, and all 955 one-minute bars are identical.
- **2026-10-27 and 2026-11-05: every trades-table row matches exactly.** But the MBO side has
  8 and 11 extra trades. All of them carry the exact event time of an opening or closing
  cross.
  - Extra volume is 5,101 shares on 10-27 and 1,234 shares on 11-05.
  - One minute bar differs on 10-27 and two on 11-05: the bars of those cross minutes.
- **Cause: the adapter derives a cross fill as an extra trade.** At a cross, each displayed
  order filled in the cross arrives as its own venue message: an MBO fill (`F`) plus a
  `Delete`, with **no `T`**. krn-common's `RecordAdapter` turns each such F-only message
  into a trade. Those shares are already inside the cross print, the one `T` row (its own
  message) that the trades table also has. So a book-reading tree double-counts the
  displayed shares filled in a cross. This is a krn-common finding; nothing in krn-data is
  wrong. Fixed in krn-common by ENC-2022.

## Method

Run with `krn_mbo_trades_check` (`data/tools/krn_mbo_trades_check_main.cpp`; the matching
is in `MboTradesCheck.hpp`).

1. **Read both tables out of L1.** One UTC day of each is read through `ClickHouseL1Store`,
   the read path `krn_fill` uses. Both tables must read complete for the day.
2. **Turn both into the trades the engine sees.** Both sides go through krn-common's own
   `RecordAdapter`, at the pinned krn-common (engine `074b0e5`): `0973da2` for the
   "before" numbers, `0e8db10` for "after the fix":
   - `book_events`: grouped into venue messages by `(ts_event, provider_seq)`, then
     `translateMessage`, which pairs each F with a T at the same price and size.
   - `trades`: `translateTrade`, one row at a time.

   Only the resulting `ObTradeEvent`s are compared.
3. **Match in three passes.** Each pass works on what the previous pass left:
   1. exact on `(ts_event, price, size, aggressor)`;
   2. the same, but the aggressor may differ;
   3. same price and size, with event times within 1 ms.
4. **Compare one-minute OHLCV bars,** with trade count, bar for bar.

Data: Databento XNAS.ITCH NVDA, vendor jobs `XNAS-20261117-4NJAJ5R9RQ` (mbo) and
`XNAS-20261117-R7EH4L6T8P` (trades), ingested with `krn_ingest ingest --dbn-job`.

## Results

Before the fix (krn-common `0973da2`):

| day (UTC) | book_events rows | messages | MBO-derived trades | trades rows | exact | aggressor differs | near (≤1 ms) | only MBO | only trades | volume, MBO / trades | bars equal / both |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|---|
| 2026-10-27 | 7,010,872 | 5,496,065 | 155,913 | 155,905 | 155,905 | 0 | 0 | **8** | 0 | 26,143,506 / 26,138,405 | 897 / 898 |
| **2026-10-29** | 9,375,081 | 7,109,392 | 176,160 | 176,160 | **176,160** | 0 | 0 | 0 | 0 | 23,372,360 / 23,372,360 | **955 / 955** |
| 2026-11-05 | 30,176,956 | 23,164,245 | 959,309 | 959,298 | 959,298 | 0 | 0 | **11** | 0 | 90,743,902 / 90,742,668 | 956 / 958 |

Of the MBO-derived trades on 10-29, 133,150 came from a T paired with an F (a displayed
order filled). The other 43,010 were a T with no F: hidden executions, which have no
resting order in the book.

No trade ever needed pass 2 or pass 3. When the two sides agree, they agree exactly,
down to the nanosecond event time and the aggressor.

## After the fix (ENC-2027)

krn-common `0e8db10` (#44, ENC-2022) treats an F whose venue message has no T as a book-only
fill: it updates the book and is not a print. krn-data pins it in ENC-2027 (the engine stays
`074b0e5`). Same L1, same tool, same three days:

| day (UTC) | MBO-derived trades | trades rows | exact | aggressor differs | near (≤1 ms) | only MBO | only trades | volume, MBO / trades | bars equal / both |
|---|---:|---:|---:|---:|---:|---:|---:|---|---|
| 2026-10-27 | 155,905 | 155,905 | **155,905** | 0 | 0 | **0** (was 8) | 0 | 26,138,405 / 26,138,405 | **898 / 898** (was 897 / 898) |
| 2026-10-29 | 176,160 | 176,160 | **176,160** | 0 | 0 | 0 | 0 | 23,372,360 / 23,372,360 | **955 / 955** |
| 2026-11-05 | 959,298 | 959,298 | **959,298** | 0 | 0 | **0** (was 11) | 0 | 90,742,668 / 90,742,668 | **958 / 958** (was 956 / 958) |

The 19 removed trades are exactly the 19 F-only cross fills listed below, and the volume
removed is exactly their 5,101 and 1,234 shares. Nothing else moved: 10-29 is unchanged, and
the trades-table side is unchanged on every day.

Control: the same L1 read by the same tool built at the old pin (`0973da2`, a separate build
tree with `-DKRN_DATA_KRN_COMMON_COMMIT`) in the same session still prints 8 and 11 only-MBO
trades, so the change is the pin and not the data or the server.

## The differences (before the fix)

All 19 extra trades carry the event time of one of three crosses:

| day | cross | ts_event | cross print (T, in both tables) | extra F-only messages (MBO only), sizes | extra shares |
|---|---|---|---|---|---:|
| 2026-10-27 | close, 16:00 ET | `…1200520645910` | 14,321,612 @ 217.94 | 8: 40, 721, 100, 40, 1500, 1100, 1500, 100 | 5,101 |
| 2026-11-05 | open, 09:30 ET | `…9001193997687` | 1,882,053 @ 196.00 | 4: 100, 42, 83, 2 | 227 |
| 2026-11-05 | close, 16:00 ET | `…2400515941602` | 31,393,051 @ 181.60 | 7: 133, 242, 238, 95, 100, 99, 100 | 1,007 |

Here is what L1 holds at one of these event times, using the 10-27 close as the example. A
venue message is the rows sharing `(ts_event, provider_seq)`, and this one event time holds 9
of them:

- `provider_seq` 835113937 to 835113944: one message per displayed order filled in the
  cross. Each holds an `F` row at the cross price (217.94), with that order's id and filled
  size, and a `Delete` at the order's own resting price (217.91 to 217.93). **None of them
  holds a `T`.**
- `provider_seq` 835113945: the cross print alone. It is one `T` row with order id 0 and no
  side, 14,321,612 shares, flag `F_LAST`.

The 11-05 open and close have the same shape: one F+Delete message per filled order, then
the cross print in its own message. (The 11-05 open's event time also holds two ordinary
T+F executions, which pair and match.)

The trades table has the cross print only. That is right if the cross volume already
includes the displayed shares, which is the ITCH convention: the fills are non-printable
executions, and the cross message carries the volume. The data fits it, but this check
cannot prove it from L1 alone. A message with an F and no T leaves `translateMessage`
nothing to pair the F with, so the F becomes its own execution, and the derived trades
count those shares twice.

Across all three days, the only F rows without a T in their message are exactly these 19
(8, 0 and 11).

Not every cross has these fills. The 10-29 close cross is a single `T` row with no `F`
rows anywhere at its event time, which is why that day is identical. The opening crosses
on 10-27 and 10-29 have no F either: their event time holds the T plus re-added orders.

**What a fix would look like (for krn-common, not done here).** Treat an F whose message has
no T as a book-only fill: it updates the book but is not a print. On these three days
nothing else would change. Every MBO-derived trade outside these 19 is either a T+F
pair or a T on its own, and all of them match the table exactly. Filed as ENC-2022, and
that prediction held: see "After the fix".

## The check can fail (falsified)

- **Matching, in unit tests.** Two mutations were applied: drop pass 2, and stop updating a
  bar's close. Both turn `MboTradesCheck.ThreePassesAndTheResidue` and
  `MboTradesCheck.MinuteBars` red.
- **Message grouping, live, on 10-29.** The tool was mutated to hand each MBO row to
  `translateMessage` on its own, so no T can meet its F. That turns the 10-29 result from
  identical into 309,310 derived trades against 176,160, with 133,150 MBO-only trades
  (exactly the paired executions, now counted twice) and only 24 of 955 bars equal.
- **Repeatable.** Two runs on the same day print byte-identical reports.

## Reproduce

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$(nproc)"
STACK_PORT_OFFSET=<n> tools/stack.sh up clickhouse          # from the workspace root
STACK_PORT_OFFSET=<n> build/data/krn_ingest ingest --dbn-job <mbo job>    --scratch <dir> --day 20261029
STACK_PORT_OFFSET=<n> build/data/krn_ingest ingest --dbn-job <trades job> --scratch <dir> --day 20261029
STACK_PORT_OFFSET=<n> build/data/krn_mbo_trades_check --symbol NVDA --day 20261029 [--show 20]
```

Exit codes: 0 means it ran and printed the report, even when trades differ (no gate). 2
means it could not run: no server, bad arguments, or a table not complete for the day.
