#!/usr/bin/env python3
"""raw2png.py IN.raw W OUT.png [ZOOM [X Y W H]]: a picture of dxtest's, its 6-bit colors as a monitor shows them"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import png
def load(f, w): d = open(f, 'rb').read(); p = [tuple((v * 255 + 31) // 63 for v in d[i * 3:i * 3 + 3]) for i in range(256)]; d = d[768:]; return [[p[c] for c in d[i:i + w]] for i in range(0, len(d), w)]
if __name__ == '__main__':
    a = sys.argv; im = load(a[1], int(a[2]))
    if len(a) > 5: x, y, w, h = map(int, a[5:9]); im = [r[x:x + w] for r in im[y:y + h]]
    png.save(a[3], png.big(im, int(a[4])) if len(a) > 4 else im)
