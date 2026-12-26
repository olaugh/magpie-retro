#!/usr/bin/env python3
"""comb.py FILES.ppm: does a picture have two states, one in the even and one in the odd lines? Rows of the board in which every other line differs"""
import sys
for f in sys.argv[1:]:
    d = open(f, 'rb').read()[-640 * 480 * 3:]; r = []
    for y in range(20, 400):
        n = 0
        for x in range(36, 410, 3):
            a, b, c, e = (d[(yy * 640 + x) * 3 + 1] for yy in (y - 1, y, y + 1, y + 2)); n += abs(a - c) < 24 and abs(b - e) < 24 and abs(a - b) > 60
        if n > 2: r.append(y)
    print(f.split('/')[-1], len(r), (r[0], r[-1]) if r else '')
