# B2 on the current engine (krn `da161fc`) and the B2 vs B1 verdict (ENC-1750)

ENC-1641 (`b2-results-nvda.md`) measured B2 on three NVDA days at engine `75a5616`.
This file re-measures the same grid at krn `master` `da161fc`, which is past ENC-1634
(`930c344`, copy-on-write listener snapshots). It then sets B2 beside B1
(`b1_nvda_results.md`) and beside ENC-1751's SQL baseline (`sql-baseline-nvda.md`).

- **Engine.** `KRN_DATA_KRN_COMMIT = da161fc711206e61848ad8963306556c7e6bfd31`
  (`git merge-base --is-ancestor 930c344 da161fc` holds). That is 11 engine commits past
  `75a5616`. Release build, `-DKRN_DATA_BUILD_BENCHMARKS=ON`, no FP-changing flags; the
  configure prints `krn-data: engine pinned at da161fc…`.
- **Machine.** AMD Ryzen 7 5800XT (8 cores / 16 threads; CPU n and n+8 are SMT
  siblings), 62 GB, kernel 7.3.4-200.fc44. Shared with other sessions throughout.
- **Evidence.** Raw outputs are in
  `encultured-workspace/trees/data-layer-bench/_ENC-1750/`.

## Verdict

**B2 < B1 on every day, graph and schema. ENC-1634 does not change that.**

- **On trades, default graph:** krn's best B2 step runs at 102–104k rows/s, and B1 at
  13.3–17.3M. B1 is **128–168× faster** than krn's best step, or **153–204×** against
  step 3 (the inline DAG).
- **On trades, wide graph:** B1 is **733–923× faster.**
- **Where the time goes** (trades step 3, one thread; §5): recomputing statistics over
  1000-value windows on every record, in three places.
  - **The Dispatcher's builtins over each field's history.** For each record, each
    listened field (price and size) copies its whole 1000-value history into a new
    vector. Every subscribed builtin then reduces over all of it.
    - On the default graph this is about 43% of the samples: mean and stddev 30%, the
      copy 13%.
    - On the wide graph it is 83%, and `median`'s sort alone is 65%.
    - Cutting `taHistoryMax` from 1000 to 1 takes step 3 from about 87k to 147k rows/s
      on the default graph, and from 18.5k to 100k on the wide graph.
  - **The graph's `Worker(sum)` (volume) over its own 1000-value window.** About 29% on
    the default graph. Every value front-erases a 1000-element vector before the sum.
    `taHistoryMax` does not touch it.
  - **The subscription check.** About 15% on the default graph: each listened field of
    each record walks every registered reducer, about 56 of them, with a map lookup
    each.
  - Delivery through the DAG, including the harness's capture sink, is about 9%.
- **Even at a 1-value history, B1 is still about 94× faster** (10-29 default). What
  remains then is mostly the Worker window and the reducer walk, not the transport.
- **A same-algorithm yardstick** (ENC-1751). ClickHouse SQL computing the same two-pass
  statistics runs at 0.95–1.02× this file's step 3 on the default graph, and 1.21–1.27×
  on the wide graph. ClickHouse's one-pass operators are 7× and 2.2× faster, at the
  cost of up to 1.6e-4 relative error. B1 only moves bytes. Most of the B2 vs B1 gap is
  the cost of recomputing over windows on every record: the work itself, in the form
  the engine does it.

"B2 ≥ B1" was the data-layer target (data-layer SPEC D13). This measurement says it is
out of reach by two to three orders of magnitude on trades while the graph keeps
1000-value histories, and by 5–36× per mbo record (§4).

## 1. What was measured, and what was not

| | B1 (ENC-1662) | B2 (this file) |
|---|---|---|
| input | L1 ClickHouse tables `krn.trades` / `krn.book_events` (offset 130 at the time), native protocol, warm | the retained vendor DBN files, decoded in memory before timing |
| work | transport only: rows arrive in krn's address space, no compute | `Dispatcher::onRecord` per record, the request graph, delivery to captured terminals |
| trades rows | 155,905 / 176,160 / 959,298 | the same counts (ENC-1751 matched them row for row on L1) |
| mbo rows | 7,010,872 / 9,375,081 / 30,176,956 (F_SNAPSHOT excluded, ENC-1640) | 7,014,988 / 9,378,378 / 30,183,483 records, of which 274,351 / 309,310 / 1,724,300 carry fields |

**The scope mismatch is real and is stated, not removed.**
- B1 reads L1 and B2 reads the retained DBN. So no B2 number below includes reading L1.
  If it did, B2 would get slower, not faster, so the verdict's direction is safe.
- B1 is a ceiling with no compute. It is the target the data-layer SPEC set, not a
  like-for-like rival.
- On mbo the row counts differ by the start-of-day snapshot records (3,297 to
  6,527 per day), which B1's L1 excludes and B2's DBN keeps. That is under 0.07%.
- mbo rates are per record, and 94–97% of mbo records carry no field. They cost the engine
  little, which is why mbo looks closer to B1 than trades does.

## 2. Setup and confound control

- **The gate.** Every timing row ran under the shared lock
  `trees/gma-v3-data-layer-l1-clickhouse-gma-as-t/_bench.lock` and started only when the
  1-minute load was < 2.5 and the 5-minute load < 4 (ENC-1641's gate). The gate is
  checked at the start of a row only; each row's *load after* is the record of what
  happened during it. Start loads in the tables are 1.12–2.44.
- **Pinning.** 1-thread rows ran under `taskset -c 2,3` (two physical cores: ingress
  and one pool thread). `hw` rows ran on `0-15`, i.e. nominally pinned: all 16 hardware
  threads, the Host default.
- **ClickHouse.** B2 does not touch ClickHouse. The only running server on the box was
  `encultured-clickhouse-50`; `STACK_PORT_OFFSET=50 tools/stack.sh doctor` showed its
  caps in force: `max_server_memory_usage` 8 GiB, `max_memory_usage` 4 GiB, and both
  evasions (a raise to 8 GiB and `= 0`) refused with SETTING_CONSTRAINT_VIOLATION.
  Nothing shared was changed (`doctor-offset50.log`).
- **Inputs.** The six DBNs are ENC-1641's files, re-hashed before the grid
  (`input-integrity.txt`, all OK).
- **Iterations.** As ENC-1641: `max(3, ceil(1.5M / rows))` measured, after 1 warm-up.
  Trades 10 / 9 / 3; mbo 3.

## 3. Old pin vs new pin

### 3.1 Trades (median rows/s; "old" is ENC-1641 at `75a5616`, a different session)

| day | graph | thr | iters | step 1 new / old | step 2 new / old | step 3 new / old | step 5 new / old | Δ step 3 | step 3 p10–p90 | load before | load after | identical |
|---|---|---|---:|---:|---:|---:|---:|---:|---|---|---|---|
| 10-27 | default | hw | 10 | 67,653 / 62,112 | 67,462 / 62,412 | 82,792 / 82,972 | 83,363 / 83,011 | -0.2% | 81,825–83,194 | 2.43 3.97 5.07 | 3.73 3.99 4.97 | yes |
| 10-27 | default | 1 | 10 | 100,750 / 93,940 | 101,798 / 96,239 | 82,029 / 84,018 | 82,928 / 84,709 | -2.4% | 79,369–83,272 | 2.43 3.11 4.22 | 3.67 3.38 4.22 | yes |
| 10-27 | wide | hw | 10 | 13,419 / 13,233 | 13,450 / 13,257 | 17,850 / 17,909 | 18,028 / 18,108 | -0.3% | 17,712–18,049 | 2.40 2.97 3.95 | 3.93 3.77 3.97 | yes |
| 10-27 | wide | 1 | 10 | 17,575 / 17,005 | 17,692 / 17,169 | 17,932 / 17,964 | 18,095 / 18,164 | -0.2% | 17,891–18,062 | 2.24 3.21 3.74 | 2.46 2.76 3.34 | yes |
| 10-29 | default | hw | 9 | 66,416 / 63,124 | 67,460 / 63,357 | 83,312 / 83,479 | 83,700 / 84,471 | -0.2% | 81,108–83,586 | 2.15 2.81 3.01 | 3.50 3.07 3.08 | yes |
| 10-29 | default | 1 | 9 | 100,093 / 93,540 | 102,374 / 96,126 | 83,644 / 83,918 | 83,986 / 84,301 | -0.3% | 82,709–83,848 | 2.12 2.65 2.92 | 2.40 2.62 2.89 | yes |
| 10-29 | wide | hw | 9 | 13,625 / 13,141 | 13,650 / 13,163 | 17,984 / 17,679 | 18,213 / 17,878 | +1.7% | 17,947–18,034 | 2.22 2.71 2.87 | 3.01 2.94 2.91 | yes |
| 10-29 | wide | 1 | 9 | 17,638 / 16,825 | 17,665 / 17,014 | 18,083 / 17,810 | 18,270 / 17,966 | +1.5% | 18,042–18,092 | 2.21 2.40 2.64 | 2.29 2.34 2.52 | yes |
| 11-05 | default | hw | 3 | 69,158 / 64,462 | 69,951 / 65,347 | 84,204 / 84,223 | 84,534 / 84,776 | -0.0% | 83,621–84,544 | 2.40 2.44 2.54 | 3.11 2.92 2.73 | yes |
| 11-05 | default | 1 | 3 | 101,334 / 94,193 | 102,953 / 94,646 | 84,421 / 84,480 | 84,607 / 85,004 | -0.1% | 84,268–84,489 | 2.33 2.74 2.67 | 2.49 2.63 2.64 | yes |
| 11-05 | wide | hw | 3 | 13,695 / 13,245 | 13,816 / 13,301 | 17,879 / 17,994 | 18,127 / 18,130 | -0.6% | 17,857–18,409 | 2.37 2.59 2.62 | 1.42 2.38 2.66 | yes |
| 11-05 | wide | 1 | 3 | 18,015 / 16,847 | 18,073 / 17,091 | 18,696 / 17,931 | 18,876 / 18,081 | +4.3% | 18,679–18,725 | 1.31 2.26 2.61 | 1.15 1.31 1.81 | yes |

### 3.2 mbo (median rows/s, per record)

| day | graph | thr | iters | step 1 new / old | step 2 new / old | step 3 new / old | step 5 new / old | Δ step 3 | step 3 p10–p90 | load before | load after | identical |
|---|---|---|---:|---:|---:|---:|---:|---:|---|---|---|---|
| 10-27 | default | hw | 3 | 1,442,543 / 1,406,254 | 1,511,955 / 1,492,698 | 1,824,981 / 1,878,705 | 1,836,193 / 1,857,850 | -2.9% | 1,785,344–1,833,785 | 2.43 2.75 3.33 | 3.61 2.96 3.35 | yes |
| 10-27 | default | 1 | 3 | 1,978,131 / 1,916,743 | 2,148,781 / 2,102,088 | 1,839,812 / 1,885,251 | 1,809,005 / 1,876,647 | -2.4% | 1,828,646–1,849,859 | 2.39 2.72 3.26 | 2.70 2.76 3.23 | yes |
| 10-27 | wide | hw | 3 | 358,934 / 352,850 | 370,326 / 359,382 | 489,011 / 493,997 | 496,816 / 500,210 | -1.0% | 488,432–490,133 | 2.36 2.68 3.20 | 2.68 2.87 3.15 | yes |
| 10-27 | wide | 1 | 3 | 468,878 / 452,765 | 483,154 / 470,194 | 488,947 / 498,470 | 496,244 / 503,205 | -1.9% | 488,096–490,831 | 2.28 2.77 3.11 | 2.48 2.59 2.95 | yes |
| 10-29 | default | hw | 3 | 1,689,099 / 1,631,923 | 1,830,632 / 1,762,838 | 2,167,877 / 2,186,357 | 2,155,040 / 2,185,478 | -0.8% | 2,156,785–2,180,192 | 2.37 2.43 2.53 | 3.45 2.73 2.62 | yes |
| 10-29 | default | 1 | 3 | 2,294,203 / 2,199,807 | 2,524,528 / 2,433,463 | 2,164,914 / 2,189,688 | 2,147,524 / 2,184,439 | -1.1% | 2,162,226–2,172,958 | 2.34 2.43 2.48 | 2.57 2.49 2.50 | yes |
| 10-29 | wide | hw | 3 | 428,498 / 412,118 | 440,153 / 419,734 | 584,416 / 577,441 | 586,413 / 586,859 | +1.2% | 583,784–585,169 | 2.44 2.81 2.67 | 2.61 2.85 2.74 | yes |
| 10-29 | wide | 1 | 3 | 553,905 / 528,388 | 573,648 / 549,824 | 586,031 / 583,453 | 591,909 / 589,334 | +0.4% | 585,037–586,643 | 2.14 2.46 2.60 | 2.40 2.47 2.57 | yes |
| 11-05 | default | hw | 3 | 1,113,531 / 1,015,967 | 1,180,604 / 1,066,996 | 1,389,248 / 1,333,437 | 1,384,957 / 1,340,543 | +4.2% | 1,385,479–1,392,027 | 1.16 1.23 1.70 | 1.94 1.99 1.90 | yes |
| 11-05 | default | 1 | 3 | 1,511,341 / 1,415,391 | 1,604,963 / 1,510,211 | 1,381,019 / 1,354,848 | 1,380,624 / 1,351,179 | +1.9% | 1,372,868–1,381,838 | 1.21 1.73 1.82 | 1.17 1.42 1.66 | yes |
| 11-05 | wide | hw | 3 | 267,233 / 245,473 | 272,995 / 246,774 | 362,708 / 347,133 | 366,926 / 350,594 | +4.5% | 361,271–363,707 | 1.60 1.46 1.64 | 1.15 1.69 1.86 | yes |
| 11-05 | wide | 1 | 3 | 338,984 / 318,838 | 347,117 / 326,158 | 361,178 / 347,860 | 364,218 / 351,289 | +3.8% | 360,759–361,219 | 1.12 1.16 1.49 | 1.20 1.30 1.36 | yes |

**Noisy rows, rerun.**
- **Trades 10-27 default/1** had a step-3 p10–p90 of 79,369–83,272 (4.8%). The
  10-iteration rerun gives **86,743** (86,287–87,073); `rerun/new-trades-20261027-default-1.txt`.
- **Trades 10-27 default/hw** started with a 15-minute load of 5.07. The rerun gives
  81,372 (81,061–81,520); `rerun/new-trades-20261027-default-hw.txt`.
- The side-by-side in §4 uses the reruns for these two rows. Both still sit within ±4%
  of ENC-1641's numbers.
- **Trades 11-05 wide/1** (+4.3%) ran at the lowest load of the grid (1.31) against
  ENC-1641's 5-minute 2.99; read it as load, not engine.
- **Not rerun, and noisier than the 10-27 row that was:** the old-pin control row
  trades 10-29 default/hw (§3.3; step 3 p10–p90 74,788–80,485, 7.1%). Its noise
  inflates that one A/B delta, and the reversed-order rerun of the same cell (+3.9%)
  is the better figure. The reversed-order reruns themselves started at 15-minute
  loads of 4.41–6.34 (1- and 5-minute inside the gate), up to above the 5.07 that sent
  10-27 default/hw to a rerun; that rerun rule was applied to the grid only.
- **The same binary moves by up to 5.7% between runs of one cell.** The 10-27 default/1
  rerun is +5.7% over the grid row at step 3. That is the noise floor for any
  single-row comparison in this file.

### 3.3 Same-session A/B on 10-29

The cross-session deltas above mix the engine change with a day's worth of machine
drift. So 10-29 was also run with both binaries back to back, same day, same gate:

| schema | graph | thr | step 1 old→new | step 2 old→new | step 3 old→new | step 5 old→new | load (old run, before) | load (new run, before) |
|---|---|---|---|---|---|---|---|---|
| trades | default | hw | 62,284 → 66,416 (+6.6%) | 63,044 → 67,460 (+7.0%) | 80,090 → 83,312 (+4.0%) | 79,675 → 83,700 (+5.1%) | 2.48 2.59 2.95 | 2.15 2.81 3.01 |
| trades | default | 1 | 94,919 → 100,093 (+5.5%) | 95,183 → 102,374 (+7.6%) | 79,989 → 83,644 (+4.6%) | 80,706 → 83,986 (+4.1%) | 2.36 2.82 2.99 | 2.12 2.65 2.92 |
| trades | wide | hw | 13,136 → 13,625 (+3.7%) | 13,209 → 13,650 (+3.3%) | 17,432 → 17,984 (+3.2%) | 17,620 → 18,213 (+3.4%) | 2.44 2.62 2.88 | 2.22 2.71 2.87 |
| trades | wide | 1 | 16,710 → 17,638 (+5.6%) | 16,733 → 17,665 (+5.6%) | 17,516 → 18,083 (+3.2%) | 17,666 → 18,270 (+3.4%) | 2.44 2.81 2.87 | 2.21 2.40 2.64 |
| mbo | default | hw | 1,634,309 → 1,689,099 (+3.4%) | 1,745,697 → 1,830,632 (+4.9%) | 2,120,848 → 2,167,877 (+2.2%) | 2,101,531 → 2,155,040 (+2.5%) | 2.25 2.30 2.50 | 2.37 2.43 2.53 |
| mbo | default | 1 | 2,195,820 → 2,294,203 (+4.5%) | 2,439,636 → 2,524,528 (+3.5%) | 2,101,865 → 2,164,914 (+3.0%) | 2,089,632 → 2,147,524 (+2.8%) | 2.31 2.52 2.56 | 2.34 2.43 2.48 |
| mbo | wide | hw | 410,835 → 428,498 (+4.3%) | 422,100 → 440,153 (+4.3%) | 564,997 → 584,416 (+3.4%) | 569,237 → 586,413 (+3.0%) | 2.37 2.45 2.49 | 2.44 2.81 2.67 |
| mbo | wide | 1 | 524,105 → 553,905 (+5.7%) | 542,171 → 573,648 (+5.8%) | 569,726 → 586,031 (+2.9%) | 573,915 → 591,909 (+3.1%) | 2.31 2.76 2.72 | 2.14 2.46 2.60 |

**Reversed order.** The A/B above always ran the old pin first. To rule out a position
effect, three cells were rerun with the new pin first (`rerun/`):

| cell | step 3 new (first) | step 3 old (second) | Δ |
|---|---:|---:|---:|
| trades default hw | 82,241 | 79,148 | +3.9% |
| trades default 1 | 82,563 | 79,388 | +4.0% |
| mbo default hw | 2,114,933 | 2,048,264 | +3.3% |

**Reading it.** In adjacent runs the new pin is faster in every one of the 8 cells, by
+2.2% to +7.6%. Step 3 is +2.2% to +4.6%. The three cells rerun in reverse order kept
the sign (+3.3% to +4.0%), so a run-order effect does not explain it.
- This is **consistent with an engine gain of a few percent, not proof of one.** The gain
  is inside the 5.7% same-binary swing above. Only default-graph cells were reversed.
  And two different binaries can also differ by code layout.
- Either way it is far too small to move the verdict. The cross-session table cannot
  see it under day-to-day drift (−2.9% to +4.5% at step 3).

**Outputs are unchanged.** Every trades day × graph was dumped with both binaries
(`--dump-dir`, §6). In all 6 new/old pairs, the `MANIFEST.tsv` files are identical:
per-terminal delivery count, bytes and FNV-1a 64.

## 4. B1 vs B2 side by side

B1 is native warm (cold in brackets), from `b1_nvda_results.md`. B2 is the new pin.
"Best B2" is the fastest step and pool size for that cell. The SQL column is ENC-1751's
warm rows/s: same-algorithm (two-pass stddev/variance, as krn) / one-pass.

| schema | day | graph | B1 native warm (cold) | B2 step 3, 1 thr / hw | best B2 (step, thr) | B1 ÷ step 3 (1 thr) | B1 ÷ best B2 | SQL same-alg / one-pass |
|---|---|---|---|---|---|---:|---:|---|
| trades | 10-27 | default | 13.26M (12.09M) | 86,743 / 81,372 | 103,882 (step 2, 1) | 153× | 128× | 81,988 / 587,464 |
| trades | 10-29 | default | 13.75M (12.12M) | 83,644 / 83,312 | 102,374 (step 2, 1) | 164× | 134× | 85,394 / 586,485 |
| trades | 11-05 | default | 17.25M (13.70M) | 84,421 / 84,204 | 102,953 (step 2, 1) | 204× | 168× | 85,583 / 618,646 |
| trades | 10-27 | wide | 13.26M (12.09M) | 17,932 / 17,850 | 18,095 (step 5, 1) | 739× | 733× | 22,783 / 40,281 |
| trades | 10-29 | wide | 13.75M (12.12M) | 18,083 / 17,984 | 18,270 (step 5, 1) | 760× | 753× | 22,590 / 39,739 |
| trades | 11-05 | wide | 17.25M (13.70M) | 18,696 / 17,879 | 18,876 (step 5, 1) | 923× | 914× | 22,614 / 39,960 |
| mbo | 10-27 | default | 12.77M (11.28M) | 1,839,812 / 1,824,981 | 2,148,781 (step 2, 1) | 7× | 6× | — |
| mbo | 10-29 | default | 12.84M (10.88M) | 2,164,914 / 2,167,877 | 2,524,528 (step 2, 1) | 6× | 5× | — |
| mbo | 11-05 | default | 12.86M (11.91M) | 1,381,019 / 1,389,248 | 1,604,963 (step 2, 1) | 9× | 8× | — |
| mbo | 10-27 | wide | 12.77M (11.28M) | 488,947 / 489,011 | 496,816 (step 5, hw) | 26× | 26× | — |
| mbo | 10-29 | wide | 12.84M (10.88M) | 586,031 / 584,416 | 591,909 (step 5, 1) | 22× | 22× | — |
| mbo | 11-05 | wide | 12.86M (11.91M) | 361,178 / 362,708 | 366,926 (step 5, hw) | 36× | 35× | — |

**The verdict in one sentence:** B2 < B1 on every cell; on NVDA trades B1 is 128–168×
faster than krn's best step on the default graph and 733–923× on the wide graph, and
the time goes into recomputing statistics over 1000-value windows on every record — the
Dispatcher's builtins over each field's history (about 43% default, 83% wide), the
graph's `Worker(sum)` window (about 29% default) and the walk over every registered
reducer (about 15% default) (§5).

**What the ratios do and do not say.**
- B1 moves bytes and B2 computes, so the ratio is "what the computation costs", not
  "how much slower krn's transport is".
- **Against SQL.** SQL that computes the same statistics the same way runs at
  0.95–1.02× this file's step 3 (1 thread) on the default graph, and 1.21–1.27× on
  the wide graph.
  - ENC-1751 quoted 0.98–1.02× and 1.26–1.27× against ENC-1641's old-pin column.
  - This file's step 3 is up to 3.2% (default) and 4.3% (wide) above that column.
- **Best B2 is step 2 on the default graph, not step 3.** In every grid row at one pool
  thread, step 3 is slower than step 2 (0.82–0.84×), as ENC-1641 found.
- **Steps 1 and 2 at one thread are not stable.** In the 10-29 default/1 control
  reruns they fell to 57–60k for both pins, against 94–102k in the grid. Step 3 in the
  same runs did not move: 82.6k new, 79.4k old.
  - So in those runs step 3 was 1.38× step 2.
  - Something the load gate does not see is involved, most likely contention on CPUs
    2–3 or their SMT siblings (10–11).
  - "Best B2" uses the grid's step 2. If step 2 is the low figure instead, the ratio
    widens: about 230× against B1.
- **mbo is per record.** Per *fielded* record, mbo default runs at about 71–79k/s, the
  same regime as trades. That figure is an upper bound: it assumes the fieldless
  records cost nothing.

## 5. Where the time goes (trades, step 3)

`perf` is not installed on this machine (no `perf`, `valgrind` or `uftrace`), so this
section uses two instruments instead: an ablation and a gdb stack sampler.

### 5.1 Ablation: `taHistoryMax`

`--only-step 3 --ta-history-max H`, 10-29 trades, 1 pool thread on CPUs 2,3, 9
iterations after 1 warm-up, each row under the same lock and load gate
(`abl.sh`, `ablation/`). Changing the history changes the values, so these rows are
checked against their own first iteration, not against step 1 at the default history;
they are diagnostics, never timing-table rows. Run alone, step 3 at 1000 is 86.8k, about 4% above the full grid's 10-29 row (83.6k), where steps 1, 2 and 5 run between its iterations. Several rows started with a 15-minute load of 6.5–7.7 left over from other sessions; the 1- and 5-minute values were inside the gate and every p10–p90 is within 1.4%.

| graph | taHistoryMax | step 3 rows/s (p10–p90) | µs/row | vs 1000 | load before → after |
|---|---:|---:|---:|---:|---|
| default | 1000 | 86,761 (86,711–86,976) | 11.53 | 1.00× | 0.90 1.35 1.61 → 1.06 1.36 1.61 |
| default | 100 | 137,035 (136,328–137,494) | 7.30 | 1.58× | 0.90 3.95 7.66 → 0.92 3.81 7.56 |
| default | 10 | 145,226 (144,793–146,446) | 6.89 | 1.67× | 0.92 3.81 7.56 → 1.02 3.73 7.49 |
| default | 1 | 146,688 (145,859–147,242) | 6.82 | 1.69× | 1.02 3.73 7.49 → 1.09 3.61 7.39 |
| wide | 1000 | 18,536 (18,507–18,562) | 53.95 | 1.00× | 1.09 3.61 7.39 → 1.29 2.97 6.79 |
| wide | 100 | 70,804 (70,440–71,083) | 14.12 | 3.82× | 1.29 2.97 6.79 → 1.25 2.83 6.64 |
| wide | 10 | 96,974 (96,050–97,379) | 10.31 | 5.23× | 1.25 2.83 6.64 → 1.38 2.76 6.54 |
| wide | 1 | 99,574 (98,723–100,034) | 10.04 | 5.37× | 1.38 2.76 6.54 → 1.30 2.67 6.45 |

**What the ablation shows.**
- **Default graph.** Shrinking the field history from 1000 values to 1 saves 41% of step
  3's per-row time: 11.53 µs at 1000, 6.82 µs at 1. Cutting it to 100 values already
  recovers most of that (7.30 µs).
  - At 1 value step 3 runs at about 147k rows/s, about what the MSFT sample measured.
    That sample's history never filled, which is the main reason step 3 lost speed on
    real volume. This measures ENC-1641 §7's hypothesis 1.
- **Wide graph.** The saving is 81%: 54 µs at 1000 values, 10 µs at 1. The wide graph's
  `median` sorts a copy of the history on every delivery.
- **What the ablation cannot remove.** `taHistoryMax` is the Dispatcher's per-field
  history only. The graph's own `Worker(sum)` keeps a separate 1000-value window
  (`MAX_ACC`), and the reducer walk does not depend on history length. Both survive at
  1 value (§5.2).
- **Even at 1 value, B1 is still about 94× faster** on 10-29 (13.75M vs 147k).

The default-graph row at 1000 was taken twice. The first run's 1-minute load went from
0.80 to 8.51 during the row, and its p10–p90 was 46,419–55,835 (kept as
`default-hist-1000-disturbed.txt`). The rerun is the row shown. The ablation output's
"reference: step 1, first measured iteration" line is the harness's fixed label. Under
`--only-step 3` the reference is step 3's own first iteration.

### 5.2 Stack samples (gdb)

**Method.** `prof.sh` samples step 3 alone on 10-29 trades:
- one pool thread on CPUs 2,3, under the lock;
- a binary built with `-g -fno-omit-frame-pointer` (`build-prof`), otherwise the same
  Release build.

The ingress thread's stack was sampled 150 times per graph with `gdb -p … bt 40`, about
once every 10 s. `profagg.py` (v2) classifies each sample by its **deepest engine
location**; the first rule that matches wins.
- **v1 was wrong; the refuter pass caught it.** It matched type names anywhere on the
  stack. `krn::INode` appears in the template arguments of the listener map, so the
  per-record subscription check was counted as "delivery". v1 also missed the
  `Worker`'s own window. The v1 table is not used.

| where the ingress thread was | default graph | wide graph |
|---|---:|---:|
| Dispatcher builtins over the 1000-value field history (`computeAndStoreAtomics`) | 45 (30%): mean 24, stddev 21 | 122 (81%): **median 97**, mean 7, variance 5, sum 4, stddev 4, max 2, min 2, range 1 |
| field history lookup, push and deque → vector copy (`Dispatcher.cpp:350-358`) | 19 (13%) | 3 (2%) |
| the graph's `Worker(sum)` (volume) over its own 1000-value window (`MAX_ACC`): front-erase of the 1000-element vector (`Worker.cpp:29`), then sum and push | 43 (29%): erase 24, sum/push 19 | 8 (5%): erase 4, sum/push 4 |
| subscription check: each listened field of each record walks every registered reducer (`FunctionMap::forEach`, ~56) with a `symListeners.find` each (`Dispatcher.cpp:440-475`) | 22 (15%) | 1 (1%) |
| DAG and delivery: `Listener`, `Strand`, `Aggregate`, the capture sink | 13 (9%) | 12 (8%) |
| AtomicStore write | 3 (2%) | 1 (1%) |
| other (allocator, locks) | 5 (3%) | 3 (2%) |

**What the samples show.**
- **The two instruments are consistent, though they measure different things.**
  - The samples count *all* the time in the field-history builtins and copy: 43% on the
    default graph, 83% on wide.
  - The ablation counts only the part that goes away between 1000 values and 1: 41% and
    81%.
  - They match if the fixed cost of those rows at 1 value is small. It should be: the
    builtins then reduce over one value.
  - The default graph's split also roughly accounts for the 6.82 µs left at 1 value:
    `Worker` 29% of 11.53 µs ≈ 3.3 µs, the reducer walk 15% ≈ 1.7 µs, and delivery,
    store and other 14% ≈ 1.6 µs, about 6.6 µs in all.
- **The harness's capture sink is not where the time goes.** `CaptureSink` appears on
  the stack in 3 of 150 default-graph samples and 1 of 150 wide-graph samples. It is
  never within the innermost four frames. So ENC-1641 §7's hypothesis 2, that the
  harness's capture buffers cause the step-3 slowdown, is ruled out.
- **The cause.** ENC-1634 removed the per-call copy of the listener map. What remains is
  recomputation over windows, and it is structural.
  - For each record, each listened field (price and size) copies its whole history into
    a new vector. Every subscribed builtin then reduces over all of it, so mean and
    stddev cost O(1000) per delivery, not O(1) incremental.
  - Before that, each field walks every registered reducer and looks each one up in the
    symbol's listener map. Only then does it skip the reducers nothing subscribes to.
  - The graph's `Worker(sum)` front-erases one element from a 1000-element vector of
    variants (shifting the other 999), then sums all 1000, on every value.
  - The wide graph adds a sort of 1000 values per delivery for `median`.

**Limits.**
- **A gdb sampler is not `perf`.** There are 150 samples per graph, taken about every
  10 s. Each attach stops the process, so the samples are low resolution and not
  cycle-weighted.
- **Sampling error.** With n = 150, a 30% share has a 95% interval of about ±7 points.
- **The binaries differ.** The sampled binary has frame pointers and the ablation's
  does not.
- **`perf` was not available.** It would need `sudo dnf install perf`, which was not run
  for this ticket.
- **One sampler run hung** inside gdb for 3 h 44 min and was killed. Its 18 samples are
  kept in `prof-default-hung/` and are not used. Each gdb sample now has a 20 s kill
  timeout.

## 6. Krn output bytes for ENC-1751

`krn_b2_bench --dump-dir DIR` (added in this ticket) writes step 1's reference
deliveries after timing:
- `<terminal>.bin`: the exact captured bytes;
- `<terminal>.tsv`: seq, bucket start (ms), the value as `%a` and as `%.17g`;
- `store.bin`;
- `MANIFEST.tsv`: per terminal, deliveries, bytes and FNV-1a 64.

Paths, per day and graph (new pin; `old/` holds the same files from `75a5616`):

```
trees/data-layer-bench/_ENC-1750/dumps/new/<YYYYMMDD>-<default|wide>/
```

for `20261027`, `20261029`, `20261105`. Every dump run printed `IDENTICAL`. ENC-1751
used the same flag at `d1dd3b5` for its comparison.

## 7. Correctness: byte-identical and falsifications

**Byte-identical: 24 of 24 new-pin timing rows** (2 schemas × 3 days × 2 graphs × 2
pool sizes) exit 0 with `IDENTICAL`, and so do all 8 old-pin control rows, all 8
reruns, the 12 dumps and the 8 ablation rows.

**Falsifications: 60 of 60 red.** 5 mutations × 2 graphs × 2 schemas × 3 days, on the
new pin, each under the lock. Red means exit 1, a `MISMATCH` line and
`falsify: applied` (`run_b2.sh`'s rule). `falsify/summary.txt`:

| schema | day | default (ulp drop swap store readkey) | wide | total |
|---|---|---|---|---|
| trades | 10-27 | 5/5 red | 5/5 red | 10/10 |
| trades | 10-29 | 5/5 red | 5/5 red | 10/10 |
| trades | 11-05 | 5/5 red | 5/5 red | 10/10 |
| mbo | 10-27 | 5/5 red | 5/5 red | 10/10 |
| mbo | 10-29 | 5/5 red | 5/5 red | 10/10 |
| mbo | 11-05 | 5/5 red | 5/5 red | 10/10 |
| **all** | | | | **60/60** |

**The harness at its defaults.** After the last change to `krn_b2_bench.cpp`,
`data/bench/run_b2.sh build` (the MSFT sample, trades and mbo, both graphs) was run under
the lock. It exits 0: "steps 1-3 and 5 byte-identical under their contracts on trades mbo,
both graphs; 20 of 20 falsifications red" (`msft-control.txt`). `ctest --test-dir build`
in the same Release tree passed 3 of 3: `krn_schema_no_compute`, its selftest, and
`krn_data_tests` (`final-ctest.log`).

## 8. Commands

**Build.**

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON
cmake --build build -j8
ctest --test-dir build --output-on-failure
# old-pin control tree:
cmake -B build-old -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON \
  -DKRN_DATA_KRN_COMMIT=75a5616d7574961a88bdb8496118b0756343aaf3
```

*Since ENC-1770 krn-data takes krn only through krn-common's pin, and that override alone
fails the configure (no krn-common commit pins 75a5616). Reproduce the old-pin tree with
`-DFETCHCONTENT_SOURCE_DIR_KRN=<a krn checkout at 75a5616>` instead.*

**A timing row** (`row.sh <old|new> <schema> <day> <graph> <hw|1> <iters> <out>`): the
gate above, then

```bash
taskset -c <2,3|0-15> build/data/krn_b2_bench --dbn xnas-itch-<day>.<schema>.dbn \
  --iterations <N> --warmup 1 --graph=<default|wide> [--threads 1]
```

**A falsification:** `krn_b2_bench --dbn … --iterations 1 --warmup 0 --graph=<g>
--falsify=<ulp|drop|swap|store|readkey>` under `flock _bench.lock`.

**A dump:** `krn_b2_bench --dbn … --iterations 1 --warmup 0 --graph=<g> --dump-dir <dir>`.

**The ablation:** `abl.sh <graph> <H> <out>`, i.e. `taskset -c 2,3 krn_b2_bench --dbn
xnas-itch-20261029.trades.dbn --iterations 9 --warmup 1 --graph=<g> --threads 1
--only-step 3 --ta-history-max <H>` behind the gate.

## 9. Harness changes in this ticket

`krn_b2_bench.cpp` only; `run_b2.sh` is unchanged.
- `--dump-dir DIR` writes the reference bytes (§6). It runs after timing, and is refused
  with `--falsify`.
- `--only-step N` and `--ta-history-max H` are diagnostics for §5. They are inert at
  their defaults, and refused with `--dump-dir` or `--falsify`, so they can never
  produce reference bytes or a verdict.
