#!/usr/bin/env python3
"""native.py LEXICON POSITIONS OUT endgame|peg [EXTRA COMMANDS]: what native MAGPIE (../tools-dl, read only) says of the positions of host/genpos.c. OUT: number, value, play; for peg: a line for each play listed"""
import sys, os, re, subprocess
from concurrent.futures import ThreadPoolExecutor
here = os.path.dirname(os.path.abspath(__file__)); D = os.path.join(here, '../../tools-dl/magpie-main/MAGPIE')
lex, pos, out, what = sys.argv[1:5]; extra = sys.argv[5] if len(sys.argv) > 5 else ''
P = [l.split(None, 2) for l in open(pos)]
def run(part):
    r = []
    for n, bag, cgp in part:
        c = 'set -lex %s -threads 1 -savesettings false -autosavegcg false\ncgp %s\n%s %s\nquit\n' % (lex, cgp.strip(), what, extra)
        o = subprocess.run(['nice', './bin/magpie'], input=c, capture_output=True, text=True, cwd=D).stdout; r.append((int(n), o))
    return r
with ThreadPoolExecutor(4) as ex: R = sorted(x for part in ex.map(run, [P[i::4] for i in range(4)]) for x in part)
f = open(out, 'w')
for n, o in R:
    if what == 'endgame':
        L = o.split('\n'); k = [i for i, l in enumerate(L) if l.startswith('Play ')]
        if not k: print(n, 'no answer', o[-300:]); continue
        head, l = L[k[0]], L[k[0] + 1]; v = l[:head.index(' S ') + 1]; m = re.match(r'(.*?)\s+(-?\d+)\s*$', v); f.write('%d %s %s\n' % (n, m[2], re.sub(r'\s+', ' ', m[1])))
    else: f.write('## %d\n%s\n' % (n, o))
