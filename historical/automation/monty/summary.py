#!/usr/bin/env python3
"""summary.py FOLDER: results and thinking times of the games that game.py wrote"""
import glob, os, re, statistics as st, sys
for m in ("mmonty", "monty"):
    R, T, tot, blank, odd = [], [], [], [], 0
    for f in glob.glob(os.path.join(sys.argv[1], m + "-[0-9]*.txt")):
        s = open(f).read(); q = re.search(r"RESULT Monty (\d+) opponent (\d+)", s)
        if not q or "DIFFERENT" in s or "note:" in s or "  !" in s: odd += 1
        if not q: continue
        R.append((int(q[1]), int(q[2]))); t = [float(x) for x in re.findall(r"^Monty (?:\S+ +\S+ +\d+ +\d+|pass) +(\d+) s", s, re.M)]
        T += t; tot.append(sum(t) / 60)
    if not R: continue
    d = [a - b for a, b in R]
    print("%s: %d games (%d with something to look at), Monty won %d lost %d drew %d, mean %.0f to %.0f, difference %+.0f +-%.0f" % (m, len(R), odd, sum(x > 0 for x in d), sum(x < 0 for x in d), sum(x == 0 for x in d), st.mean(a for a, b in R), st.mean(b for a, b in R), st.mean(d), st.stdev(d) / len(d) ** .5))
    print("  a move: median %.0f s, mean %.0f, longest %.0f; thinking in a game: mean %.0f min, %.0f to %.0f" % (st.median(T), st.mean(T), max(T), st.mean(tot), min(tot), max(tot)))
