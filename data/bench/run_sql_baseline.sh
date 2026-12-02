#!/usr/bin/env bash
# run_sql_baseline.sh — the SQL baseline for B2 (ENC-1751; chart-fill SPEC D-d):
# B2's graphs as ClickHouse window functions, per day and graph, cold and warm.
#
#   data/bench/run_sql_baseline.sh [build-dir]
#
# BENCH ONLY: a yardstick for what data-layer D1 (ClickHouse selects, krn
# computes) costs in speed. Never a code path; never feeds a chart.
#
# build-dir defaults to ./build and must have been configured with
#   -DCMAKE_BUILD_TYPE=Release -DKRN_DATA_BUILD_BENCHMARKS=ON
#
# Needs a ClickHouse from `tools/stack.sh up clickhouse` at STACK_PORT_OFFSET
# with `krn.trades` ingested for the days below.
#
# Environment:
#   STACK_PORT_OFFSET     selects the server, as run_b1.sh
#   KRN_SQL_DAYS          days to run (default "2026-10-27 2026-10-29 2026-11-05",
#                         B2's NVDA days, ENC-1641)
#   KRN_SQL_GRAPHS        graphs to run, by sql_baseline/<name>.sql (default
#                         "default wide"; "default-stable wide-stable" are the
#                         same-algorithm variants: two-pass stddev/variance, as krn)
#   KRN_SQL_COLD_ITERS / KRN_SQL_WARM_ITERS   timed runs per cell (default 5 / 7;
#                         at least 3, the binary refuses fewer)
#   KRN_SQL_WARMUP_ITERS  untimed runs before the warm cell (default 1)
#   KRN_SQL_DUMP_DIR      if set, each (graph, day)'s reference columns go to
#                         $KRN_SQL_DUMP_DIR/<graph>-<day>/ for compare_sql_krn.py
#   KRN_SQL_CSV           per-run CSV path (default: none)
#   KRN_SQL_LOCK          a lock file to hold for each (graph, day) with flock, so
#                         two benchmarks never time at once (default: none)
#   KRN_SQL_MAX_LOAD      if set, a (graph, day) starts only once the 1-minute load
#                         is below it, re-checked after taking KRN_SQL_LOCK; it
#                         gives up (exit 2) after KRN_SQL_GATE_WAIT seconds
#                         (default 3600). KRN_SQL_MAX_LOAD5 adds the same bound on
#                         the 5-minute load (ENC-1641's gate is 2.5 / 4). Checked
#                         at the START of a cell only: the
#                         load printed after it is the record of what happened.
#   KRN_B1_WORKSPACE, KRN_B1_CH_CPUS, KRN_B1_BENCH_CPU
#                         exactly as run_b1.sh: the workspace root, the server's
#                         CPUs (default 0-5,8-13) and the client's (default 7)
#
# CONFOUND CONTROL (data-layer D13), the same apparatus as run_b1.sh:
#   - cores: every server thread pinned to KRN_B1_CH_CPUS, the client to
#     KRN_B1_BENCH_CPU, both read back and printed; each server process's original
#     affinity is restored on exit.
#   - memory: krn_sql_baseline reads max_server_memory_usage / max_memory_usage
#     back and proves the per-query cap binding (a raise and a 0 are refused);
#     otherwise it exits 1 before running anything, and so does this script.
#   - load: /proc/loadavg is printed before and after every cell.
#
# Exit: 0 ran, 1 a finding (a cap not in force, values that changed between
# runs, a cold run that was not cold), 2 could not run.
set -uo pipefail

build="${1:-build}"
bin="$build/data/krn_sql_baseline"
here=$(cd "$(dirname "$0")" && pwd)
off="${STACK_PORT_OFFSET:-0}"
ch_cpus="${KRN_B1_CH_CPUS:-0-5,8-13}"
bench_cpu="${KRN_B1_BENCH_CPU:-7}"
read -r -a days <<<"${KRN_SQL_DAYS:-2026-10-27 2026-10-29 2026-11-05}"
read -r -a graphs <<<"${KRN_SQL_GRAPHS:-default wide}"

if [[ ! -x "$bin" ]]; then
  echo "run_sql_baseline.sh: $bin not built; configure with -DKRN_DATA_BUILD_BENCHMARKS=ON" >&2
  exit 2
fi
btype=$(sed -n 's/^CMAKE_BUILD_TYPE:[A-Z]*=//p' "$build/CMakeCache.txt" 2>/dev/null)
if [[ "$btype" != "Release" ]]; then
  echo "run_sql_baseline.sh: $build is CMAKE_BUILD_TYPE='$btype'; timings need Release" >&2
  exit 2
fi
for g in "${graphs[@]}"; do
  [[ -r "$here/sql_baseline/$g.sql" ]] || { echo "run_sql_baseline.sh: no $here/sql_baseline/$g.sql" >&2; exit 2; }
done

if [[ -n "${KRN_B1_WORKSPACE:-}" ]]; then ws="$KRN_B1_WORKSPACE"
else
  common=$(git -C "$here" rev-parse --path-format=absolute --git-common-dir 2>/dev/null) \
    || { echo "run_sql_baseline.sh: not in a git checkout; set KRN_B1_WORKSPACE" >&2; exit 2; }
  ws=$(dirname "$(dirname "$common")")     # <ws>/krn-data/.git -> <ws>
fi
run="$ws/.run"; [[ "$off" == 0 ]] || run="$ws/.run-$off"
data="$run/clickhouse/data"
[[ -d "$data/store" ]] || { echo "run_sql_baseline.sh: no ClickHouse data at $data (STACK_PORT_OFFSET=$off?)" >&2; exit 2; }

ctr="encultured-clickhouse"; [[ "$off" == 0 ]] || ctr="$ctr-$off"
pid=$(podman inspect -f '{{.State.Pid}}' "$ctr" 2>/dev/null)
[[ -n "$pid" && "$pid" != 0 ]] || { echo "run_sql_baseline.sh: container $ctr is not running" >&2; exit 2; }

pids=$(ps -o pid= --ppid "$pid"; echo "$pid")
# Restore each process's ORIGINAL affinity on exit (not "all CPUs": someone else may
# have set it).
declare -A orig
for p in $pids; do orig[$p]=$(taskset -p -c "$p" | sed 's/.*: //'); done
restore() { for p in $pids; do taskset -a -p -c "${orig[$p]}" "$p" >/dev/null 2>&1; done; }
trap restore EXIT
for p in $pids; do
  taskset -a -p -c "$ch_cpus" "$p" >/dev/null \
    || { echo "run_sql_baseline.sh: could not pin ClickHouse pid $p to $ch_cpus" >&2; exit 2; }
done

echo "=== run_sql_baseline.sh (ENC-1751) ==="
echo "build:     $build ($btype), engine $(git -C "$build/_deps/krn-src" rev-parse HEAD 2>/dev/null) via krn-common $(git -C "$build/_deps/krn_common-src" rev-parse HEAD 2>/dev/null) (unused by the SQL; recorded)"
echo "server:    $ctr pid $pid, data $data"
for p in $pids; do
  echo "pinned:    pid $p ($(cat /proc/$p/comm)) Cpus_allowed_list=$(awk '/Cpus_allowed_list/{print $2}' /proc/$p/status), threads $(ls /proc/$p/task | wc -l)"
done
echo "client:    CPU $bench_cpu"
echo "kernel:    $(uname -r)   cpu: $(lscpu | sed -n 's/^Model name:[[:space:]]*//p')"
echo "loadavg:   $(cat /proc/loadavg)  (start)"

csvflag=(); [[ -n "${KRN_SQL_CSV:-}" ]] && csvflag=(--csv "$KRN_SQL_CSV")
maxload="${KRN_SQL_MAX_LOAD:-}"
gate_wait="${KRN_SQL_GATE_WAIT:-3600}"
maxload5="${KRN_SQL_MAX_LOAD5:-}"
load1() { cut -d' ' -f1 /proc/loadavg; }
below() {
  awk -v l="$(load1)" -v m="$1" -v l5="$(cut -d' ' -f2 /proc/loadavg)" -v m5="${maxload5:-1e9}" \
    'BEGIN { exit !(l < m && l5 < m5) }'
}

# One cell: the gate (if any), then the binary, under the lock (if any). Runs in
# a subshell so the lock is held only for the cell; fd 9 carries it.
cell() {
  local g=$1 d=$2 waited=0
  local dumpflag=(); [[ -n "${KRN_SQL_DUMP_DIR:-}" ]] && dumpflag=(--dump-dir "$KRN_SQL_DUMP_DIR/$g-$d")
  (
    while :; do
      if [[ -n "$maxload" ]]; then
        until below "$maxload"; do
          (( waited >= gate_wait )) && { echo "run_sql_baseline.sh: load $(load1) stayed >= $maxload for ${gate_wait}s" >&2; exit 2; }
          sleep 20
          waited=$((waited + 20))
        done
      fi
      [[ -n "${KRN_SQL_LOCK:-}" ]] && { exec 9>>"$KRN_SQL_LOCK"; flock 9; }
      if [[ -z "$maxload" ]] || below "$maxload"; then break; fi
      [[ -n "${KRN_SQL_LOCK:-}" ]] && flock -u 9   # load rose while waiting for the lock
    done
    echo "## $g graph, NVDA $d — loadavg at start: $(cat /proc/loadavg)${maxload:+ (gate: 1-min < $maxload${maxload5:+, 5-min < $maxload5})}"
    STACK_PORT_OFFSET="$off" taskset -c "$bench_cpu" "$bin" \
      --sql "$here/sql_baseline/$g.sql" --day "$d" --host-data-dir "$data" \
      --cold-iters "${KRN_SQL_COLD_ITERS:-5}" --warm-iters "${KRN_SQL_WARM_ITERS:-7}" \
      --warmup-iters "${KRN_SQL_WARMUP_ITERS:-1}" "${dumpflag[@]}" "${csvflag[@]}"
  )
}

rc_all=0
for g in "${graphs[@]}"; do
  for d in "${days[@]}"; do
    echo
    cell "$g" "$d"
    rc=$?
    echo "  loadavg after: $(cat /proc/loadavg)"
    if [[ $rc -ne 0 ]]; then
      echo "run_sql_baseline.sh: $g $d exited $rc" >&2
      exit "$rc"
    fi
  done
done
echo
echo "loadavg:   $(cat /proc/loadavg)  (end)"
exit $rc_all
