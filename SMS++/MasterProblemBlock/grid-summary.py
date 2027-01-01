#!/usr/bin/env python3
#
# usage: grid-summary.py <outdir> [<csv prefix>]
#
# The tables of the grid of batch-grid, out of the <name>.out of <outdir>:
# for each Solver and form, in each class of master problems (the
# stabilization, the box, the bounds and the constraints), the masters
# certified and failed, the empty ones told and untold (no verdict), the
# time of the solver and of the interface, and the growth of the time with
# N and K, i.e., the exponents a_N and a_K of the least-squares fit of
# log T = c + a_N log N + a_K log K over the shapes (T the mean time of a
# case over the seeds), with T extrapolated to the largest shape of the
# second phase, leaving out the cases from which -X has dropped the
# Solver, which are counted apart. The classes are also merged along each
# dimension, so that a Solver can be kept for the classes it solves well.
# With a csv prefix, the tables are also written as <prefix>-class.csv and
# <prefix>-growth.csv.

import csv
import math
import os
import re
import sys
from collections import defaultdict

STAB = {"0": "proximal", "1": "level", "2": "doubly", "3": "none",
        "4": "trust"}
BOX = {"0": "nobox", "22": "box22", "31": "box31", "33": "box33"}
BND = {"0": "nobound", "1": "bounds"}
CON = {"0": "nocons", "0.1": "few", "0.5": "many"}
TARGET = (10000, 100)

NAME = re.compile(r"N(\d+)K(\d+)s(\d)d(\d)x(\d+)b(\d)V([\d.]+)e(\d+)$")
CERT = re.compile(r"^(\S+) cert: (\d+) solves, (\d+) failed, (\d+) with no "
                  r"dual, .* empty (\d+) told (\d+) untold (\d+)")
DROP = re.compile(r"^(\S+) dropped: ")
TIME = re.compile(r"^(\S+) time: solver (\S+) interface (\S+) changes "
                  r"(\S+) s")


def read(outdir):
    """one record per Solver and case"""
    rows = []
    for f in sorted(os.listdir(outdir)):
        if not f.endswith(".out"):
            continue
        m = NAME.match(f[:-4])
        if not m:
            continue
        N, K, s, d, x, b, V, e = m.groups()
        rc = open(os.path.join(outdir, f[:-4] + ".rc")).read().strip() \
            if os.path.exists(os.path.join(outdir, f[:-4] + ".rc")) else "?"
        cert, tim, drp = {}, {}, set()
        for line in open(os.path.join(outdir, f), errors="replace"):
            c = CERT.match(line)
            if c:
                cert[c.group(1)] = [int(v) for v in c.groups()[1:]]
            dm = DROP.match(line)
            if dm:
                drp.add(dm.group(1))
            t = TIME.match(line)
            if t:
                tim[t.group(1)] = [float(v) for v in t.groups()[1:]]
        for slv, (ns, nf, nd, ne, nt, nu) in cert.items():
            ts, ti, _ = tim.get(slv, (math.nan, math.nan, math.nan))
            # the time of a Solver dropped by -X is that of a part of the
            # sequence: it is counted apart, not in the time nor in the fit
            if slv in drp:
                ts = ti = math.nan
            rows.append(dict(N=int(N), K=int(K), stab=STAB[s],
                             form="pd"[int(d)],
                             box=BOX.get(x, x), bnd=BND[b], con=CON.get(V, V),
                             seed=e, rc=rc, solver=slv, solves=ns, failed=nf,
                             empty=ne, told=nt, untold=nu, tsolver=ts,
                             tinter=ti, dropped=slv in drp))
    return rows


def broken(outdir):
    """the cases that ended with no summary: timeout, crash, no .rc"""
    bad = []
    for f in sorted(os.listdir(outdir)):
        if f.endswith(".rc"):
            rc = open(os.path.join(outdir, f)).read().strip()
            if rc not in ("0", "1", "77"):
                bad.append((f[:-3], rc))
    return bad


def fit(points):
    """least squares of log T on log N, log K; None if too few shapes"""
    pts = [(math.log(n), math.log(k), math.log(t)) for n, k, t in points
           if t > 0]
    if len(pts) < 3 or len({p[1] for p in pts}) < 2:
        if len(pts) >= 2 and len({p[0] for p in pts}) >= 2:
            # K fixed: the exponent of N alone
            xs, ys = [p[0] for p in pts], [p[2] for p in pts]
            mx, my = sum(xs) / len(xs), sum(ys) / len(ys)
            sxx = sum((x - mx) ** 2 for x in xs)
            a = sum((x - mx) * (y - my) for x, y in zip(xs, ys)) / sxx
            return my - a * mx, a, 0.0
        return None
    # normal equations of 3 unknowns
    A = [[0.0] * 3 for _ in range(3)]
    r = [0.0] * 3
    for ln, lk, lt in pts:
        v = (1.0, ln, lk)
        for i in range(3):
            r[i] += v[i] * lt
            for j in range(3):
                A[i][j] += v[i] * v[j]
    try:
        return solve3(A, r)
    except ZeroDivisionError:
        return None


def solve3(A, r):
    n = 3
    M = [A[i][:] + [r[i]] for i in range(n)]
    for c in range(n):
        p = max(range(c, n), key=lambda i: abs(M[i][c]))
        if abs(M[p][c]) < 1e-12:
            raise ZeroDivisionError
        M[c], M[p] = M[p], M[c]
        for i in range(n):
            if i != c:
                f = M[i][c] / M[c][c]
                for j in range(c, n + 1):
                    M[i][j] -= f * M[c][j]
    return tuple(M[i][n] / M[i][i] for i in range(n))


def summarize(rows, keys):
    """per Solver, form and the class of keys: counts, time and growth"""
    g = defaultdict(list)
    for r in rows:
        g[(r["solver"], r["form"]) + tuple(r[k] for k in keys)].append(r)
    out = []
    for key, rs in sorted(g.items()):
        solves = sum(r["solves"] for r in rs)
        failed = sum(r["failed"] for r in rs)
        empty = sum(r["empty"] for r in rs)
        untold = sum(r["untold"] for r in rs)
        dropped = sum(r["dropped"] for r in rs)
        tt = [r["tsolver"] + r["tinter"] for r in rs
              if not math.isnan(r["tsolver"])]
        byshape = defaultdict(list)
        for r in rs:
            if not math.isnan(r["tsolver"]):
                byshape[(r["N"], r["K"])].append(r["tsolver"] + r["tinter"])
        pts = [(n, k, sum(v) / len(v)) for (n, k), v in byshape.items()]
        f = fit(pts)
        big = max(byshape) if byshape else None
        out.append(dict(
            solver=key[0], form=key[1], cls="/".join(key[2:]) or "all",
            cases=len(rs), solves=solves, failed=failed,
            failpct=100.0 * failed / max(1, solves + failed),
            empty=empty, untold=untold, dropped=dropped,
            tsolver=sum(r["tsolver"] for r in rs
                        if not math.isnan(r["tsolver"])),
            tinter=sum(r["tinter"] for r in rs
                       if not math.isnan(r["tinter"])),
            tbig=(sum(byshape[big]) / len(byshape[big])) if big else math.nan,
            big="%d:%d" % big if big else "",
            aN=f[1] if f else math.nan, aK=f[2] if f else math.nan,
            ttarget=math.exp(f[0] + f[1] * math.log(TARGET[0]) +
                             f[2] * math.log(TARGET[1])) if f else math.nan))
    return out


def show(title, tab):
    print("\n" + title)
    print("    %-22s %1s %-28s %5s %4s %7s %6s %6s %6s %9s %9s %8s %5s %5s "
          "%9s" % ("Solver", "f", "class", "cases", "drop", "solves",
                   "fail%", "empty", "untold", "solver", "interf", "T_big",
                   "a_N", "a_K", "T_target"))
    for r in tab:
        print("    %-22s %1s %-28s %5d %4d %7d %6.2f %6d %6d %9.1f %9.1f "
              "%8.2f %5.2f %5.2f %9.3g" % (
                  r["solver"][:22], r["form"], r["cls"][:28], r["cases"],
                  r["dropped"], r["solves"], r["failpct"], r["empty"],
                  r["untold"], r["tsolver"], r["tinter"], r["tbig"], r["aN"], r["aK"],
                  r["ttarget"]))


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: grid-summary.py <outdir> [<csv prefix>]")
    rows = read(sys.argv[1])
    if not rows:
        sys.exit("no case in " + sys.argv[1])
    print("cases: %d, Solver lines: %d; T is solver + interface of a case, "
          "in s, T_big at the largest shape, T_target extrapolated to "
          "N:K %d:%d" % (len({(r["N"], r["K"], r["stab"], r["form"],
                                r["box"], r["bnd"], r["con"], r["seed"])
                               for r in rows}), len(rows), *TARGET))
    for name, rc in broken(sys.argv[1]):
        print("case %s ended with %s (124 the timeout): no line of it is "
              "counted" % (name, rc))
    tabs = [("all the classes", [])]
    for k in ("stab", "box", "bnd", "con"):
        tabs.append(("by " + k, [k]))
    tabs.append(("by class", ["stab", "box", "bnd", "con"]))
    allrows = []
    for title, keys in tabs:
        tab = summarize(rows, keys)
        show(title, tab)
        for r in tab:
            allrows.append(dict(view=title, **r))
    if len(sys.argv) > 2:
        cols = ["view", "solver", "form", "cls", "cases", "dropped",
                "solves", "failed",
                "failpct", "empty", "untold", "tsolver", "tinter", "big",
                "tbig", "aN", "aK", "ttarget"]
        with open(sys.argv[2] + "-class.csv", "w", newline="") as f:
            w = csv.DictWriter(f, fieldnames=cols, extrasaction="ignore")
            w.writeheader()
            w.writerows(allrows)
        with open(sys.argv[2] + "-growth.csv", "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["solver", "form", "N", "K", "cases", "T_mean"])
            g = defaultdict(list)
            for r in rows:
                if not math.isnan(r["tsolver"]):
                    g[(r["solver"], r["form"], r["N"], r["K"])].append(
                        r["tsolver"] + r["tinter"])
            for (s, fm, n, k), v in sorted(g.items()):
                w.writerow([s, fm, n, k, len(v), sum(v) / len(v)])


if __name__ == "__main__":
    main()
