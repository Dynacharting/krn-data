#!/usr/bin/env python3
"""compare_sql_krn.py — row-aligned value comparison of the SQL baseline against krn
(ENC-1751; chart-fill SPEC §2 D-d).

BENCH ONLY. A deviation found here is evidence FOR data-layer D1 (ClickHouse
selects, krn computes: one implementation of every operator), not a defect.

    compare_sql_krn.py --krn <dir> --sql <dir> [--graph default|wide]
                       [--falsify ulp|drop|swap|gate]

  --krn  a `krn_b2_bench --dump-dir` directory (ENC-1750): <terminal>.bin holds each
         terminal's deliveries as the harness captured them, per delivery
         u64 symbol length | symbol | u8 ArgType index | 8-byte value | i64 bucketStartMs.
  --sql  a `krn_sql_baseline --dump-dir` directory: <column>.f64 (and ts_ns.i64),
         one little-endian word per row, rows in (ts_event, provider_seq) order.

How krn's terminals map onto SQL rows. A trade carries `price` then `size`; the
Dispatcher walks its listened fields in std::map order, so for every trade a
builtin terminal (mean, stddev, and the wide graph's seven) receives the value
over the PRICE history and then over the SIZE history (atomicKeyNamespaceByField
is off, so both land on one bare key). Even deliveries are price, odd are size.
`pull` is Aggregate(mean, stddev) clocked by price: per trade, mean then stddev of
price. `raw` and `volume` deliver once per trade.

THE GATE. Columns whose value is deterministic — raw, volume, min, max, range,
count, sum of sizes (integers below 2^53), and mean of sizes (that exact sum, then
one correctly rounded division) — must be bit-identical on every row. They are
what proves the two sides are row-aligned, the price/size interleave is split
right, and the history window is 1000; one that is not is a finding (exit 1), and
so is any row-count mismatch. Columns that round in an order-dependent way (mean
and sum of prices, stddev, variance, median) are reported, not gated: exact
matches, max |abs| and max relative deviation, exact max ULP distance, and the
first 5 rows that differ.

--falsify mutates the krn side in memory and must turn the verdict red (exit 1):
  ulp   one raw price one ULP up            drop  one raw delivery removed
  swap  two adjacent distinct raw prices    gate  one volume value one ULP up
  slot  one mean price/size delivery pair swapped (a wrong interleave)

Exit: 0 compared (gate green), 1 a finding (gate red / row counts differ),
2 could not run (including any crash: exit 1 always means a real mismatch).
"""
import argparse
import os
import sys

try:
    import numpy as np
except ImportError as e:  # exit 1 means "mismatch"; a missing numpy is "could not run"
    print(f"compare_sql_krn: COULD NOT RUN: {e}", file=sys.stderr)
    sys.exit(2)

EXIT_OK, EXIT_FINDING, EXIT_COULD_NOT = 0, 1, 2
DOUBLE_INDEX = 2  # std::variant<bool, int, double, ...> in krn StreamValue.hpp

DEFAULT_TERMINALS = ["raw", "mean", "stddev", "pull", "volume"]
WIDE_EXTRA = ["sum", "min", "max", "median", "variance", "range", "count"]
EXACT_FNS = {"min", "max", "range", "count"}


class CouldNotRun(Exception):
    pass


def load_krn_terminal(path):
    with open(path, "rb") as f:
        buf = f.read()
    if not buf:
        raise CouldNotRun(f"{path} is empty")
    symlen = int(np.frombuffer(buf[:8], "<u8")[0])
    rec = 8 + symlen + 1 + 8 + 8
    if len(buf) % rec:
        raise CouldNotRun(f"{path}: {len(buf)} bytes is not a whole number of {rec}-byte deliveries "
                          "(a non-double value, or a mixed-length symbol)")
    dt = np.dtype([("len", "<u8"), ("sym", f"S{symlen}"), ("tag", "u1"),
                   ("val", "<f8"), ("bucket", "<i8")])
    a = np.frombuffer(buf, dt)
    if not (a["len"] == symlen).all() or not (a["sym"] == a["sym"][0]).all():
        raise CouldNotRun(f"{path}: deliveries do not share one symbol")
    if not (a["tag"] == DOUBLE_INDEX).all():
        raise CouldNotRun(f"{path}: a delivery is not a double")
    return a["val"].copy(), a["sym"][0].decode()


def load_sql(d):
    cols = {}
    for name in os.listdir(d):
        p = os.path.join(d, name)
        if name.endswith(".f64"):
            cols[name[:-4]] = np.fromfile(p, "<f8")
        elif name.endswith(".i64"):
            cols[name[:-4]] = np.fromfile(p, "<i8")
    if "raw" not in cols or "ts_ns" not in cols:
        raise CouldNotRun(f"{d}: no raw.f64 / ts_ns.i64 (not a krn_sql_baseline --dump-dir?)")
    return cols


def max_ulp_distance(a, b):
    """Largest distance in representable doubles, exact (Python ints: a float64
    subtraction of 2^62-sized bit patterns would round every distance to 1024s)."""
    ia = a.view("<i8")
    ib = b.view("<i8")
    # map the sign-magnitude bit patterns onto one monotonic integer line
    ka = np.where(ia < 0, np.int64(-0x8000000000000000) - ia, ia)
    kb = np.where(ib < 0, np.int64(-0x8000000000000000) - ib, ib)
    idx = np.flatnonzero(ka != kb)
    return max((abs(int(ka[i]) - int(kb[i])) for i in idx), default=0)


def compare(name, k, s, ts, gated):
    out = {"name": name, "krn_rows": len(k), "sql_rows": len(s), "gated": gated}
    if len(k) != len(s):
        out["count_mismatch"] = True
        return out
    same = k.view("<u8") == s.view("<u8")
    out["exact"] = int(same.sum())
    diff = np.abs(k - s)
    denom = np.maximum(np.abs(k), np.abs(s))
    rel = np.divide(diff, denom, out=np.zeros_like(diff), where=denom > 0)
    out["max_abs"] = float(diff.max()) if len(k) else 0.0
    out["max_rel"] = float(rel.max()) if len(k) else 0.0
    out["max_ulp"] = max_ulp_distance(k, s)
    bad = np.flatnonzero(~same)[:5]
    out["first"] = [(int(i), int(ts[i]), float(k[i]), float(s[i]), float(diff[i])) for i in bad]
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--krn", required=True)
    ap.add_argument("--sql", required=True)
    ap.add_argument("--graph", choices=["default", "wide"], default="default")
    ap.add_argument("--falsify", choices=["ulp", "drop", "swap", "gate", "slot"])
    a = ap.parse_args()

    terminals = DEFAULT_TERMINALS + (WIDE_EXTRA if a.graph == "wide" else [])
    krn, sym = {}, None
    for t in terminals:
        p = os.path.join(a.krn, t + ".bin")
        if not os.path.exists(p):
            raise CouldNotRun(f"{p} missing: is {a.krn} a {a.graph}-graph dump?")
        krn[t], s = load_krn_terminal(p)
        sym = sym or s
    extra = [f[:-4] for f in os.listdir(a.krn) if f.endswith(".bin") and f[:-4] not in terminals + ["store"]]
    if extra:
        raise CouldNotRun(f"{a.krn} holds terminals this graph does not have: {extra} (wrong --graph?)")
    sql = load_sql(a.sql)
    n = len(sql["ts_ns"])

    note = ""
    if a.falsify == "ulp":
        i = len(krn["raw"]) // 2
        krn["raw"][i] = np.nextafter(krn["raw"][i], np.inf)
        note = f"raw row {i} one ULP up"
    elif a.falsify == "drop":
        i = len(krn["raw"]) // 2
        krn["raw"] = np.delete(krn["raw"], i)
        note = f"raw row {i} dropped"
    elif a.falsify == "swap":
        r = krn["raw"]
        i = len(r) // 2
        while i + 1 < len(r) and r[i] == r[i + 1]:
            i += 1
        if i + 1 >= len(r):
            raise CouldNotRun("no distinct adjacent raw pair to swap")
        r[i], r[i + 1] = r[i + 1], r[i]
        note = f"raw rows {i} and {i + 1} swapped"
    elif a.falsify == "gate":
        i = len(krn["volume"]) // 2
        krn["volume"][i] = np.nextafter(krn["volume"][i], np.inf)
        note = f"volume row {i} one ULP up"
    elif a.falsify == "slot":
        m = krn["mean"]
        if len(m) < 2:
            raise CouldNotRun("mean terminal too short to swap a price/size slot")
        i = (len(m) // 2) & ~1  # an even (price) delivery and its size twin
        m[i], m[i + 1] = m[i + 1], m[i]
        note = f"mean deliveries {i} (price) and {i + 1} (size) swapped: a wrong interleave"

    # (krn series, sql column, gated) per compared column.
    pairs = [("raw", krn["raw"], "raw", True), ("volume", krn["volume"], "volume", True)]
    for t in ["mean", "stddev"] + (WIDE_EXTRA if a.graph == "wide" else []):
        v = krn[t]
        if len(v) != 2 * n:
            print(f"FINDING: krn terminal '{t}' has {len(v)} deliveries; 2 per trade would be {2 * n}")
            return EXIT_FINDING
        for slot, field in ((0, "price"), (1, "size")):
            # sum and mean of sizes are exact integer sums (below 2^53), and a mean is
            # then one correctly rounded division on both sides: deterministic. Gating
            # mean[size] is what proves the default graph's even/odd split and its
            # 1000-row history window (volume is Worker's own 1000, not the history).
            gated = t in EXACT_FNS or (t in ("sum", "mean") and field == "size")
            pairs.append((f"{t}[{field}]", v[slot::2], f"{t}_{field}", gated))
    pv = krn["pull"]
    if len(pv) != 2 * n:
        print(f"FINDING: krn terminal 'pull' has {len(pv)} deliveries; 2 per trade would be {2 * n}")
        return EXIT_FINDING
    pairs.append(("pull[mean]", pv[0::2], "mean_price", False))
    pairs.append(("pull[stddev]", pv[1::2], "stddev_price", False))

    print(f"compare_sql_krn (ENC-1751): {a.graph} graph, symbol {sym}, {n} SQL rows, "
          f"{len(krn['raw'])} krn raw deliveries")
    if note:
        print(f"FALSIFY: {note}")
    # krn-internal sanity: pull samples the builtins it should.
    for lab, x, y in (("pull[mean] vs mean[price]", pv[0::2], krn["mean"][0::2]),
                      ("pull[stddev] vs stddev[price]", pv[1::2], krn["stddev"][0::2])):
        eq = int((x.view("<u8") == y.view("<u8")).sum()) if len(x) == len(y) else -1
        print(f"  krn internal: {lab}: bit-identical on {eq}/{len(x)} rows")

    rows, red = [], []
    for name, k, col, gated in pairs:
        if col not in sql:
            raise CouldNotRun(f"SQL dump has no column {col}")
        r = compare(name, k, sql[col], sql["ts_ns"], gated)
        r["col"] = col
        rows.append(r)
        if r.get("count_mismatch"):
            red.append(f"{name}: krn {r['krn_rows']} rows vs SQL {r['sql_rows']}")
        elif gated and r["exact"] != n:
            red.append(f"{name}: gated column bit-identical on only {r['exact']}/{n} rows")

    print("\n| krn terminal | SQL column | gated | rows krn / SQL | bit-identical | max abs dev | max rel dev | max ULPs |")
    print("|---|---|---|---|---:|---:|---:|---:|")
    for r in rows:
        if r.get("count_mismatch"):
            print(f"| {r['name']} | {r['col']} | {'yes' if r['gated'] else 'no'} | "
                  f"{r['krn_rows']} / {r['sql_rows']} | ROW COUNTS DIFFER | | | |")
            continue
        print(f"| {r['name']} | {r['col']} | {'yes' if r['gated'] else 'no'} | {r['krn_rows']} / {r['sql_rows']} | "
              f"{r['exact']}/{n} | {r['max_abs']:.3g} | {r['max_rel']:.3g} | {r['max_ulp']} |")
    for r in rows:
        if r.get("first"):
            print(f"\nfirst differing rows, {r['name']} vs {r['col']} (row, ts_ns, krn, sql, |diff|):")
            for i, t, kv, sv, d in r["first"]:
                print(f"  {i}\t{t}\t{kv:.17g}\t{sv:.17g}\t{d:.3g}")

    if red:
        print("\nMISMATCH (gate):")
        for m in red:
            print("  " + m)
        return EXIT_FINDING
    print(f"\nGATE GREEN: every gated column bit-identical on {n}/{n} rows; row counts agree")
    return EXIT_OK


if __name__ == "__main__":
    try:
        sys.exit(main())
    except CouldNotRun as e:
        print(f"compare_sql_krn: COULD NOT RUN: {e}", file=sys.stderr)
        sys.exit(EXIT_COULD_NOT)
    except Exception as e:  # a crash is never a finding: exit 1 must mean "mismatch"
        print(f"compare_sql_krn: COULD NOT RUN: {type(e).__name__}: {e}", file=sys.stderr)
        sys.exit(EXIT_COULD_NOT)
