#!/usr/bin/env python3
"""Join MEMBENCH's window labels with the plugin's window totals.

usage: report.py <name.txt> <name.win> [--mhz 233] [--detail CFG]
Prints, for each window and configuration, clocks a unit; the unit (a load, a line, a
lookup) is what the label says. --detail lists the parts for one configuration.
A chase's figure is stall + 2, the load-to-use latency. The others are the memory stalls
plus the pipeline clocks that p5model.py finds for the loop (PIPE below, no stalls).
"""
import sys

# pipeline clocks a unit, from p5model.py --listing on MEMBENCH.EXE
def pipe(text):
    if text.startswith("sequential"):
        return 18
    if text.startswith("random reads"):
        return 18 * int(text.split()[3]) + 7
    if text.startswith("WMP-like"):
        return 30 if ", 2 entr" in text else 21
    return 32 if "as it is" in text else 20  # real WMP, mispredictions included; 12 for misaligned reads

args = sys.argv[1:]
def opt(name, default):
    if name in args:
        i = args.index(name)
        v = args[i + 1]
        del args[i:i + 2]
        return v
    return default
mhz = float(opt("--mhz", "233.3"))
detail = opt("--detail", None)
labels, offset = {}, 0
for line in open(args[0]):
    if line.startswith("W "):
        _, n, units, text = line.rstrip("\n").split(" ", 3)
        if int(n) == 0 and labels:  # a second program in the same run counts from 0 again
            offset = max(labels) + 1
        labels[offset + int(n)] = (int(units), text)
rows, cfgs = {}, []
for line in open(args[1]):
    if line.startswith("#"):
        keys = line[1:].split()
        continue
    f = line.split()
    if f[1] not in cfgs:
        cfgs.append(f[1])
    rows[int(f[0]), f[1]] = dict(zip(keys, [None, None] + [float(x) for x in f[2:]]))

def clocks(r, units, text):
    stall = r["dstall"] + r["wstall"] + r["istall"]
    return stall / units + (2 if text.startswith("chase") else pipe(text))

w = max(len(t) for u, t in labels.values() if u) + 1
if detail:
    print(f"{detail:{w}} {'clocks':>7} {'stall':>7} {'walks':>7} | a unit: {'L1 miss':>7} {'L2 miss':>7} {'TLB':>5} "
          f"{'row hit':>7} {'other':>6} {'above':>6}")
    for n, (u, t) in labels.items():
        if u:
            r = rows[n, detail]
            print(f"{t:{w}} {clocks(r, u, t):7.1f} {(r['dstall'] + r['wstall'] + r['istall']) / u:7.1f} {r['walkclk'] / u:7.1f} |"
                  f"         {r['l1r'] / u:7.2f} {r['l2r'] / u:7.2f} {r['dtlb'] / u:5.2f} {r['rowhit'] / u:7.2f} "
                  f"{(r['rowempty'] + r['rowconf']) / u:6.2f} {r['uncached'] / u:6.2f}")
else:
    cw = max(9, max(map(len, cfgs)) + 1)
    print(f"{'clocks a unit':{w}}" + "".join(f"{c:>{cw}}" for c in cfgs))
    for n, (u, t) in labels.items():
        if u:
            print(f"{t:{w}}" + "".join(f"{clocks(rows[n, c], u, t):{cw}.1f}" for c in cfgs))
    print(f"\n{'microseconds a unit at %.0f MHz' % mhz:{w}}" + "".join(f"{c:>{cw}}" for c in cfgs))
    for n, (u, t) in labels.items():
        if u and ("lookup" in t or "random" in t):
            print(f"{t:{w}}" + "".join(f"{clocks(rows[n, c], u, t) / mhz:{cw}.2f}" for c in cfgs))
