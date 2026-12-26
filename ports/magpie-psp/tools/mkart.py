#!/usr/bin/env python3
"""The shapes for squares of 17 pixels that dxtiles did not have, begun by rule (dxtiles/tools/plain.py): letters 8 high, 6 for a disc, labels 5 high, the marks, and a '?' for the rack's letters.
   mkart.py [--force]     writes those that are not there into dxtiles/gray and dxtiles/bits. They may be drawn over by hand after that, so a file that is there stays unless --force."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); D = HERE + '/../dxtiles/'; sys.path.insert(0, D + 'tools')
import plain, grays
from shapes import Hinter
GRAY = D + 'gray'; BITS = D + 'bits'; force = '--force' in sys.argv
def both(name, items):
    items = [(i[0], i[1], *i[2:]) for i in items]
    for where, f in ((GRAY, lambda m: m), (BITS, lambda m: [[15 * (v > 7) for v in r] for r in m])):
        p = where + '/' + name + '.txt'
        if os.path.exists(p) and not force: continue
        with open(p, 'w') as o: o.write('\n'.join(grays.text(n, whole(f(m), m), *r) for n, m, *r in items))
def whole(b, m): return b if any(map(any, b)) else [[15 * (v == max(map(max, m))) for v in r] for r in m]      # nothing vanishes altogether
U = plain.U; L = U + U.lower()
both('letters8', plain.shapes_of(Hinter(11, 8, 6, 353, 288), '8', L))
both('letters6', plain.shapes_of(Hinter(8.58, 6, 5, 353, 288, 1.35, 1.1), '8', L))
both('labels5', plain.shapes_of(Hinter(7.2, 5, None, 267, 228, 1.2, 1.05), '6', 'DLTW'))
plain.MARKS.clear(); plain.MARKS[480] = (17, 27, 2, 2)
plain.LETTERS.clear(); plain.VALUES = (); plain.LABELS.clear(); plain.COORDS.clear()
got = {}; plain.write = lambda d, name, it: got.__setitem__(name, list(it));
os.makedirs(GRAY, exist_ok=True); plain.main(GRAY); both('marks480', got['marks480'])
q = list(plain.shapes_of(Hinter(16.47, 12, 9, 353, 288), '8', '?'))[0]
for where, th in ((GRAY, 0), (BITS, 1)):
    p = where + '/letters12.txt'; s = open(p).read()
    if '\n?' not in s: open(p, 'w').write(s.rstrip('\n') + '\n\n' + grays.text('?', [[15 * (v > 7) for v in r] for r in q[1]] if th else q[1], *q[2:]))
