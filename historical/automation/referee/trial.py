#!/usr/bin/env python3
"""trial.py: Crab against Crab with different lists, under each rule: a first real use of the referee, not a result"""
import os, statistics as st, sys, time
from referee import *
R = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); P = os.path.expanduser("~/sources/retro-scrabble-private/files/retro-scrabble")
big, small = P + "/period-long-words/OSPD1-era-2-15-estimate.txt", R + "/disk-images/monty/master-expanded.txt"
load = lambda f: {w.strip().upper() for w in open(f) if w.strip()}
C = R + "/engines/fast/work/crab_line"; pairs = int(sys.argv[1]) if len(sys.argv) > 1 else 100
B, S = load(big), load(small); print("lists %d and %d words; %d of the small one are not in the big one" % (len(B), len(S), len(S - B)))
for n, (a, b) in check_lists(S, {"big": B, "small": S}, [B]).items(): print("judge small: %d valid words of %s would be refused" % (len(a), n))
for n, f, w in (("big", big, B), ("small", small, S)): x = LineBot(n, [C, f]); print("word exam", n, exam(x, w, B | S)); x.close()
for rule in RULES:
    for judge, name in ((B, "big"), (S, "small")):
        p = [LineBot("Crab-big", [C, big], list=big), LineBot("Crab-small", [C, small], list=small)]; t = time.time(); out, tot = match(p, judge, rule, pairs)
        d = [(x[0] - x[1] + y[0] - y[1]) / 2 for x, y in out]; w = sum((a > b) + .5 * (a == b) for x in out for a, b in x)
        print("%-6s judge %-5s: big list wins %.1f of %d, %+.1f +- %.1f a game, %.0f s\n   big   %s\n   small %s" % (rule, name, w, 2 * pairs, st.mean(d), st.stdev(d) / len(d) ** .5, time.time() - t, tot[0], tot[1])); [x.close() for x in p]
