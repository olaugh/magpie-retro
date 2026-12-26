#!/usr/bin/env python3
"""Pictures of the one-bit shapes in ../bits.   bitsheet.py DIR              the sheets: letters of each size beside Inter's outline, and figures, labels, coordinates and marks
   bitsheet.py OUT.png FILE PX ZOOM ROW [ROW ...]     chosen letters of a file, with Inter at PX pixels an em on their left; PX 0: without it"""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import bits, png, shapes
G = shapes.load(HERE + '/../outlines.txt'); shapes.SUB = 2; TILE, INK, LINE, WHITE = (239, 227, 200), (20, 17, 12), (62, 57, 49), (255, 255, 255); BASE = (214, 120, 110)
def outline(ch, px, Z, W, up, rows):
    c = shapes.flat(G['8', ch][1]); s = px * Z / 2048; xs = [p[0] for q in c for p in q]; o = (W * Z - (max(xs) - min(xs)) * s) / 2 - min(xs) * s
    return [[tuple(int(238 * (1 - min(1, v)) + 20 * min(1, v)) for _ in 'rgb') for v in r] for r in shapes.cover([[(p[0] * s + o, p[1] * s, 1) for p in q] for q in c], 0, W * Z, up * Z, rows * Z)]
def drawn(a, Z, W, up, rows):
    im = [[TILE] * (W * Z) for _ in range(rows * Z)]; x0 = (W - a.w) // 2; im[up * Z] = [BASE] * (W * Z)
    for y, r in enumerate(a.rows):
        for x, c in enumerate(r):
            if c == '#':
                for j in range(Z): q = im[(up - a.top + y) * Z + j]; q[(x0 + x) * Z:(x0 + x + 1) * Z] = [LINE] + [INK if j else LINE] * (Z - 1)
    return im
def line(items, px, Z):
    """shapes side by side; with px their outline left of each"""
    up = max(a.top for a in items) + 1; rows = up + max(a.below for a in items) + 1; out = [[] for _ in range(rows * Z)]
    for a in items:
        for im in ([outline(a.name[0], px, Z, a.w + 2, up, rows)] if px else []) + [drawn(a, Z, a.w + 2, up, rows)]:
            for l, r in zip(out, im): l += r + [WHITE] * 2
    return out
def save(path, lines):
    w = max(len(l[0]) for l in lines); o = []
    for l in lines: o += [r + [WHITE] * (w - len(r)) for r in l] + [[WHITE] * w] * 6
    png.save(path, o); print(path, w, len(o))
def pick(A, row): return [A[c] for c in row if c in A]
SIZES = {10: (13.15, 12), 12: (16.86, 12), 15: (21.07, 12), 17: (23.79, 10), 20: (27.09, 8), 21: (29.28, 8), 26: (35.99, 7)}
CAPS = ('BDPRCGOQ', 'EFLTIHJU', 'MNWVA', 'XYKZS?'); SMALL = ('bdpqgoce', 'hmnuras', 'iljftkvwxyz')
if len(sys.argv) > 3: A = bits.load(sys.argv[2]); save(sys.argv[1], [line(pick(A, r), float(sys.argv[3]), int(sys.argv[4])) for r in sys.argv[5:]]); sys.exit()
for n, (px, Z) in SIZES.items():
    A = bits.load('letters%d.txt' % n); l = [line(pick(A, r), px, Z) for r in CAPS + (SMALL if 'a' in A else ())]
    if 'W/circle' in A: l.append(line([A['W/circle']], px, Z))
    save('%s/bits_letters%d.png' % (sys.argv[1], n), l)
for f, sizes in (('values', (5, 6, 7, 8, 10)), ('coords', (7, 9, 10)), ('labels', (6, 7, 9))):
    save('%s/bits_%s.png' % (sys.argv[1], f), [line(list(A.values())[i:i + 13], 0, 8) for n in sizes for A in [bits.load('%s%d.txt' % (f, n))] for i in range(0, len(A), 13)])
save(sys.argv[1] + '/bits_marks.png', [line(list(bits.load('marks%d.txt' % n).values())[i:i + 6], 0, 7) for n in (640, 800, 1024) for i in (0, 6)])
