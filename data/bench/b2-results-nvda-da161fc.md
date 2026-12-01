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
- **Where the time goes:** the engine's per-field history.
  - For each record, each listened field copies a history of up to 1000 values, and
    every subscribed builtin then reduces over all 1000.
  - Cutting `taHistoryMax` from 1000 to 1 takes trades step 3 from about 83k to 147k
    rows/s (default graph), and from 18.5k to 100k (wide graph).
  - Even at 1 value, B1 is still about 94× faster, so the rest of the gap is the
    per-record dispatch, the DAG and the delivery itself (§5).
- **A like-for-like yardstick** (ENC-1751): ClickHouse SQL computing the same
  two-pass statistics runs at 0.98–1.02× krn on the default graph and 1.27× on the
  wide graph. The gap to B1 is the computation, not the engine; B1 only moves bytes.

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

TRADES_TABLE

### 3.2 mbo (median rows/s, per record)

MBO_TABLE

**Noisy rows, rerun.**
- **Trades 10-27 default/1** had a step-3 p10–p90 of 79,369–83,272 (4.8%). The
  10-iteration rerun gives **86,743** (86,287–87,073); `rerun/new-trades-20261027-default-1.txt`.
- **Trades 10-27 default/hw** started with a 15-minute load of 5.07. The rerun gives
  81,372 (81,061–81,520); `rerun/new-trades-20261027-default-hw.txt`.
- The side-by-side in §4 uses the reruns for these two rows. Both still sit within ±4%
  of ENC-1641's numbers.
- **Trades 11-05 wide/1** (+4.3%) ran at the lowest load of the grid (1.31) against
  ENC-1641's 5-minute 2.99; read it as load, not engine.

### 3.3 Same-session A/B on 10-29

The cross-session deltas above mix the engine change with a day's worth of machine
drift. So 10-29 was also run with both binaries back to back, same day, same gate:

SAME_SESSION_TABLE

**Reversed order.** The A/B above always ran the old pin first. To rule out a position
effect, three cells were rerun with the new pin first (`rerun/`):

| cell | step 3 new (first) | step 3 old (second) | Δ |
|---|---:|---:|---:|
| trades default hw | 82,241 | 79,148 | +3.9% |
| trades default 1 | 82,563 | 79,388 | +4.0% |
| mbo default hw | 2,114,933 | 2,048,264 | +3.3% |

**Reading it.** In adjacent runs the new pin is faster in every one of the 8 cells, by
+2.2% to +7.6%. Step 3 is +2.2% to +4.6%. The gain holds in both orders, so it is the
engine. It is too small to move the verdict, and the cross-session table cannot see it
under day-to-day drift (−2.9% to +4.5% at step 3).

**Outputs are unchanged.** Every trades day × graph was dumped with both binaries
(`--dump-dir`, §6). All 12 `MANIFEST.tsv` files (per-terminal delivery count, bytes,
FNV-1a 64) are identical between pins.

## 4. B1 vs B2 side by side

B1 is native warm (cold in brackets), from `b1_nvda_results.md`. B2 is the new pin.
"Best B2" is the fastest step and pool size for that cell. The SQL column is ENC-1751's
warm rows/s: same-algorithm (two-pass stddev/variance, as krn) / one-pass.

SIDE_BY_SIDE

**The verdict in one sentence:** B2 < B1 on every cell; on NVDA trades B1 is 128–168×
faster than krn's best step on the default graph and 733–923× on the wide graph, and
the time goes into reducing each field's 1000-value history on every record (§5).

**What the ratios do and do not say.**
- B1 moves bytes and B2 computes, so the ratio is "what the computation costs", not
  "how much slower krn's transport is".
- Against SQL that computes the same statistics the same way, krn is at parity on the
  default graph and 1.27× slower on the wide graph. ENC-1751's SQL timings are the old
  pin's era, but this file's new-pin step 3 is within 3% of the krn column there.
- The best B2 step on the default graph is step 2 at one pool thread, not step 3. At one
  thread, step 3 is still slower than step 2 (0.82–0.84×), as ENC-1641 found; §5 shows
  why.
- mbo is per record; per *fielded* record, mbo default runs at about 71–79k/s, the
  same regime as trades.

## 5. Where the time goes (trades, step 3)

`perf` is not installed on this machine (no `perf`, `valgrind` or `uftrace`), so this
section uses two instruments instead: an ablation and a gdb stack sampler.

### 5.1 Ablation: `taHistoryMax`

`--only-step 3 --ta-history-max H`, 10-29 trades, 1 pool thread on CPUs 2,3, 9
iterations after 1 warm-up, each row under the same lock and load gate
(`abl.sh`, `ablation/`). Changing the history changes the values, so these rows are
checked against their own first iteration, not against step 1 at the default history;
they are diagnostics, never timing-table rows.

ABLATION_TABLE

PROFILE_SECTION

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

FALSIFY_TABLE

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
