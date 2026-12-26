#!/usr/bin/env python3
"""The marks (circle, disc, star, arrow, corners) for squares of 25 pixels that dxtiles did not have, by dxtiles' own rule (dxtiles/tools/plain.py). Letters and figures are those drawn by hand for 640 x 480.
   mkart.py [--force]     writes dxtiles/gray and dxtiles/bits, marks600.txt; what is there stays unless --force. Then dxtiles/tools/mkdx.py makes dxtiles/dxdata.c"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); D = HERE + '/../dxtiles/'; sys.path.insert(0, D + 'tools')
import plain, grays
plain.MARKS.clear(); plain.MARKS[600] = (25, 39, 2, 2); plain.LETTERS.clear(); plain.VALUES = (); plain.LABELS.clear(); plain.COORDS.clear()
got = {}; plain.write = lambda d, name, it: got.__setitem__(name, list(it)); plain.main(D + 'gray')
def whole(b, m): return b if any(map(any, b)) else [[15 * (v == max(map(max, m))) for v in r] for r in m]
for where, f in (('gray', lambda m: m), ('bits', lambda m: whole([[15 * (v > 7) for v in r] for r in m], m))):
    p = D + where + '/marks600.txt'
    if '--force' in sys.argv or not os.path.exists(p):
        with open(p, 'w') as o: o.write('\n'.join(grays.text(i[0], f(i[1]), *i[2:]) for i in got['marks600']))
