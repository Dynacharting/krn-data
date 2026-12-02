#!/usr/bin/env bash
# run_b3.sh — B3 (ENC-1778; chart fill SPEC D-y, §2.5): fill latency, p50 and
# p99, cold and warm, end to end through krn_fill, for the B3 cells.
#
#   data/bench/run_b3.sh [build-dir]
#
# build-dir defaults to ./build and must have been configured with
#   -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON
#
# Needs a ClickHouse from `tools/stack.sh up clickhouse` at STACK_PORT_OFFSET
# with the symbol's trades ingested (the NVDA month: 2026-10-17 to 2026-11-16).
# This script starts its OWN krn_fill (the build's, on a port the OS picks,
# reading that ClickHouse), pinned to one core, and stops it on exit.
#
# THE CELLS (SPEC §2.5 B3). Each is one region and the trees a view sends for
# it, all on one connection; the latency is to the last region-end.
#   ohlc-1m   OHLC (four trees: first, max, min, last of lastPrice in a
#             TumblingWindow) over a region 1000 one-minute buckets wide:
#             2026-11-12 07:20Z to 2026-11-13 00:00Z, the month's busiest day
#             (1.65 M trades). The minutes before the first trade are computed
#             and empty, so fewer than 1000 buckets come back (the run prints
#             the count).
#   ohlc-1h   the same four trees over a region 1000 one-hour buckets wide ending
#             2026-11-17 00:00Z: the whole ingested month (from 2026-10-17), the
#             rest answered not-ingested. One month has far fewer than 1000
#             trading hours; the region is the largest the data allows.
#   ohlc-1d   the same at one-day buckets. At the pinned engine `TumblingWindow`
#             (and BucketTime, Interval) refuses a period over one hour, so this
#             cell is answered UNFILLABLE (the period cap leaves no event-time key) and recorded as that finding.
#   line-1m   a line: one tree, the 1-minute close (last of lastPrice), over the
#             ohlc-1m region.
#   line-1h   the same line at 1 hour over the ohlc-1h region (the whole month).
#   The depth heat map (H) reads the book (ob.*), which is unfillable until
#   ENC-1757 lands (SPEC §5 R3-Q1 (a)); it is not a cell here.
#
# Every cell runs even when an earlier one has a finding; the exit code is the
# worst. A cell whose p99 is a minute or more fails the D-y gate (krn_b3_bench
# --gate-ms; KRN_B3_GATE_MS overrides).
#
# Environment:
#   STACK_PORT_OFFSET       selects the ClickHouse (native 9000 + offset)
#   KRN_B3_SYMBOL           default NVDA
#   KRN_B3_CELLS            cells to run (default all, in the order above)
#   KRN_B3_COLD_ITERS / KRN_B3_WARM_ITERS / KRN_B3_WARMUP_ITERS
#                           per cell (default 3 / 5 / 1)
#   KRN_B3_CSV              per-run CSV path (default: none)
#   KRN_B3_LOCK             a lock file held with flock for each cell, so two
#                           benchmarks never time at once (default: none)
#   KRN_B3_MAX_LOAD / KRN_B3_MAX_LOAD5
#                           a cell starts only once the 1-minute (and 5-minute)
#                           load is below these, re-checked after taking the lock;
#                           gives up (exit 2) after KRN_B3_GATE_WAIT s (default 3600)
#   KRN_B1_WORKSPACE, KRN_B1_CH_CPUS, KRN_B1_BENCH_CPU
#                           as run_b1.sh (server CPUs default 0-5,8-13; client 7)
#   KRN_B3_FILL_CPU         krn_fill's CPU (default 6)
#
# CONFOUND CONTROL (data-layer D13), as run_b1.sh and run_sql_baseline.sh:
# ClickHouse pinned (original affinity restored on exit), krn_fill and the client
# each on their own core, the caps read back and proven binding by the client
# (exit 1 before anything is timed otherwise), /proc/loadavg printed around
# every cell.
#
# Exit: 0 ran, 1 a finding (a cap not in force, a region-error, a lossy or
# non-deterministic reply, a cold run that was not cold), 2 could not run.
set -uo pipefail

build="${1:-build}"
bench="$build/data/krn_b3_bench"
fill="$build/data/krn_fill"
here=$(cd "$(dirname "$0")" && pwd)
off="${STACK_PORT_OFFSET:-0}"
ch_cpus="${KRN_B1_CH_CPUS:-0-5,8-13}"
bench_cpu="${KRN_B1_BENCH_CPU:-7}"
fill_cpu="${KRN_B3_FILL_CPU:-6}"
symbol="${KRN_B3_SYMBOL:-NVDA}"
read -r -a cells <<<"${KRN_B3_CELLS:-ohlc-1m ohlc-1h ohlc-1d line-1m line-1h}"

for b in "$bench" "$fill"; do
  [[ -x "$b" ]] || { echo "run_b3.sh: $b not built; configure with -DKRN_DATA_BUILD_BENCHMARKS=ON" >&2; exit 2; }
done
btype=$(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$build/CMakeCache.txt" 2>/dev/null)
if [[ "$btype" != "Release" ]]; then
  echo "run_b3.sh: $build is CMAKE_BUILD_TYPE='$btype'; timings need Release" >&2
  exit 2
fi

if [[ -n "${KRN_B1_WORKSPACE:-}" ]]; then ws="$KRN_B1_WORKSPACE"
else
  common=$(git -C "$here" rev-parse --path-format=absolute --git-common-dir 2>/dev/null) \
    || { echo "run_b3.sh: not in a git checkout; set KRN_B1_WORKSPACE" >&2; exit 2; }
  ws=$(dirname "$(dirname "$common")")     # <ws>/krn-data/.git -> <ws>
fi
run="$ws/.run"; [[ "$off" == 0 ]] || run="$ws/.run-$off"
data="$run/clickhouse/data"
[[ -d "$data/store" ]] || { echo "run_b3.sh: no ClickHouse data at $data (STACK_PORT_OFFSET=$off?)" >&2; exit 2; }

ctr="encultured-clickhouse"; [[ "$off" == 0 ]] || ctr="$ctr-$off"
pid=$(podman inspect -f '{{.State.Pid}}' "$ctr" 2>/dev/null)
[[ -n "$pid" && "$pid" != 0 ]] || { echo "run_b3.sh: container $ctr is not running" >&2; exit 2; }

# Event-time ns of a UTC instant. Calendar arithmetic on fixed dates only.
ns() { echo "$(date -u -d "$1" +%s)000000000"; }
end_month=$(ns "2026-11-17 00:00:00")
min_ns=60000000000
hour_ns=3600000000000
day_ns=86400000000000

tree() {  # tree <periodMs> <fn>
  printf '{"field":"lastPrice","pipeline":[{"type":"TumblingWindow","periodMs":%s},{"type":"VectorReducer","fn":"%s"}]}' "$1" "$2"
}
ohlc() { local p=$1; echo "$(tree "$p" first)"$'\n'"$(tree "$p" max)"$'\n'"$(tree "$p" min)"$'\n'"$(tree "$p" last)"; }

# cell <name> -> "lo hi" on line 1, then one tree per line
cell_def() {
  local lo1m hi1m
  hi1m=$(( $(ns "2026-11-13 00:00:00") - 1 ))
  lo1m=$(( hi1m + 1 - 1000 * min_ns ))
  case "$1" in
    ohlc-1m) echo "$lo1m $hi1m"; ohlc 60000 ;;
    ohlc-1h) echo "$(( end_month - 1000 * hour_ns )) $(( end_month - 1 ))"; ohlc 3600000 ;;
    ohlc-1d) echo "$(( end_month - 1000 * day_ns )) $(( end_month - 1 ))"; ohlc 86400000 ;;
    line-1m) echo "$lo1m $hi1m"; tree 60000 last; echo ;;
    line-1h) echo "$(( end_month - 1000 * hour_ns )) $(( end_month - 1 ))"; tree 3600000 last; echo ;;
    *) return 1 ;;
  esac
}
for c in "${cells[@]}"; do
  cell_def "$c" >/dev/null || { echo "run_b3.sh: unknown cell $c" >&2; exit 2; }
done

pids=$(ps -o pid= --ppid "$pid"; echo "$pid")
declare -A orig
for p in $pids; do orig[$p]=$(taskset -p -c "$p" | sed 's/.*: //'); done
tmp=$(mktemp -d "${TMPDIR:-/tmp}/run_b3.XXXXXX")
fill_pid=""
cleanup() {
  for p in $pids; do taskset -a -p -c "${orig[$p]}" "$p" >/dev/null 2>&1; done
  if [[ -n "$fill_pid" ]]; then kill -TERM "$fill_pid" 2>/dev/null; wait "$fill_pid" 2>/dev/null; fi
  rm -rf "$tmp"
}
trap cleanup EXIT
for p in $pids; do
  taskset -a -p -c "$ch_cpus" "$p" >/dev/null \
    || { echo "run_b3.sh: could not pin ClickHouse pid $p to $ch_cpus" >&2; exit 2; }
done

# krn_fill: ours, on a port the OS picks, pinned; its ready line names the port.
# --native names the server the client checks and evicts; CH_NATIVE_PORT would
# otherwise outrank the offset in krn_fill (resolveNativeConfig).
native_port=$((9000 + off))
env -u CH_NATIVE_PORT -u KRN_FILL_PORT taskset -c "$fill_cpu" "$fill" --port 0 \
  --native "127.0.0.1:$native_port" >"$tmp/fill.out" 2>"$tmp/fill.err" &
fill_pid=$!
port=""
for _ in $(seq 1 100); do
  port=$(sed -n 's/^krn_fill: listening on .*:\([0-9]*\)$/\1/p' "$tmp/fill.out")
  [[ -n "$port" ]] && break
  kill -0 "$fill_pid" 2>/dev/null || break
  sleep 0.1
done
if [[ -z "$port" ]]; then
  echo "run_b3.sh: krn_fill did not come up:" >&2; cat "$tmp/fill.err" >&2; exit 2
fi

echo "=== run_b3.sh (ENC-1778) ==="
echo "build:     $build ($btype), engine $(git -C "$build/_deps/krn-src" rev-parse HEAD 2>/dev/null) via krn-common $(git -C "$build/_deps/krn_common-src" rev-parse HEAD 2>/dev/null)"
echo "krn-data:  $(git -C "$here" rev-parse HEAD 2>/dev/null)$(git -C "$here" diff --quiet HEAD 2>/dev/null || echo ' (+ uncommitted changes)')"
echo "server:    $ctr pid $pid, data $data"
for p in $pids; do
  echo "pinned:    pid $p ($(cat /proc/$p/comm)) Cpus_allowed_list=$(awk '/Cpus_allowed_list/{print $2}' /proc/$p/status)"
done
echo "krn_fill:  pid $fill_pid on 127.0.0.1:$port, Cpus_allowed_list=$(awk '/Cpus_allowed_list/{print $2}' /proc/$fill_pid/status); $(head -1 "$tmp/fill.err")"
echo "client:    CPU $bench_cpu"
echo "kernel:    $(uname -r)   cpu: $(lscpu | sed -n 's/^Model name:[[:space:]]*//p')"
echo "loadavg:   $(cat /proc/loadavg)  (start)"

csvflag=(); [[ -n "${KRN_B3_CSV:-}" ]] && csvflag=(--csv "$KRN_B3_CSV")
maxload="${KRN_B3_MAX_LOAD:-}"
maxload5="${KRN_B3_MAX_LOAD5:-}"
gate_wait="${KRN_B3_GATE_WAIT:-3600}"
load1() { cut -d' ' -f1 /proc/loadavg; }
below() {
  awk -v l="$(load1)" -v m="$1" -v l5="$(cut -d' ' -f2 /proc/loadavg)" -v m5="${maxload5:-1e9}" \
    'BEGIN { exit !(l < m && l5 < m5) }'
}

one_cell() {
  local c=$1 waited=0 lo hi
  local -a treeflags=()
  {
    read -r lo hi
    while IFS= read -r t; do [[ -n "$t" ]] && treeflags+=(--tree "$t"); done
  } < <(cell_def "$c")
  (
    while :; do
      if [[ -n "$maxload" ]]; then
        until below "$maxload"; do
          (( waited >= gate_wait )) && { echo "run_b3.sh: load $(load1) stayed above the gate for ${gate_wait}s" >&2; exit 2; }
          sleep 20
          waited=$((waited + 20))
        done
      fi
      if [[ -n "${KRN_B3_LOCK:-}" ]]; then
        exec 9>>"$KRN_B3_LOCK"
        flock -w "$gate_wait" 9 || { echo "run_b3.sh: $KRN_B3_LOCK held for ${gate_wait}s" >&2; exit 2; }
      fi
      if [[ -z "$maxload" ]] || below "$maxload"; then break; fi
      [[ -n "${KRN_B3_LOCK:-}" ]] && flock -u 9
    done
    echo "## $c — loadavg at start: $(cat /proc/loadavg)${maxload:+ (gate: 1-min < $maxload${maxload5:+, 5-min < $maxload5})}"
    taskset -c "$bench_cpu" "$bench" \
      --fill "127.0.0.1:$port" --name "$c" --symbol "$symbol" --lo "$lo" --hi "$hi" \
      "${treeflags[@]}" --native-port "$native_port" --host-data-dir "$data" \
      --gate-ms "${KRN_B3_GATE_MS:-60000}" \
      --cold-iters "${KRN_B3_COLD_ITERS:-3}" --warm-iters "${KRN_B3_WARM_ITERS:-5}" \
      --warmup-iters "${KRN_B3_WARMUP_ITERS:-1}" "${csvflag[@]}"
  )
}

worst=0
for c in "${cells[@]}"; do
  echo
  one_cell "$c"
  rc=$?
  echo "  loadavg after: $(cat /proc/loadavg)"
  kill -0 "$fill_pid" 2>/dev/null || { echo "run_b3.sh: krn_fill died:" >&2; cat "$tmp/fill.err" >&2; exit 2; }
  if [[ $rc -ne 0 ]]; then
    echo "run_b3.sh: cell $c exited $rc" >&2
    (( rc > worst )) && worst=$rc
  fi
done
echo
echo "loadavg:   $(cat /proc/loadavg)  (end)"
exit "$worst"
