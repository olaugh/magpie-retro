#!/usr/bin/env python3
"""Pictures of the smooth shapes in the real shades of the palette (run mkdx.py first).
   graysheet.py PLAIN DIR      the sheets: each shape as a large Inter letter, as plain coverage (plain.py PLAIN), and as drawn in ../gray; below each line the same at true size, plain and drawn
   graysheet.py PLAIN OUT.png FILE PX ZOOM ROW [ROW ...]      chosen shapes of a file, names parted by commas; PX 0: without the large letter"""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import grays, png, shapes
G = shapes.load(HERE + '/../outlines.txt'); WHITE = (255, 255, 255)
SRC = open(HERE + '/../dxdata.c').read()
def table(name): return [list(map(int, re.findall(r'\d+', r))) for r in re.findall(r'\{([\d,\s]+)\}', re.search(name + r'\[.*?= \{\n(.*?)\n?\};', SRC, re.S).group(1))]
DAC, KIND, RAMP = table('dx_dac'), table('dx_kind')[0], table('dx_ramp')
def shades(kind, i, light=1):
    """the 16 colors of a ramp, as in dxdata.h; the light theme's are the second half"""
    return [tuple(round(DAC[light][(c - 32) * 3 + j] * 255 / 63) for j in range(3)) for c in RAMP[light * (len(RAMP) // 2) + KIND[kind] + i]]
INK, VALUE, LABEL, COORD, ARROW, MARK, CORNER = (8, 0), (9, 0), (4, 3), (3, 0), (5, 0), (10, 0), (1, 0)
def outline(ch, tag, px, Z, W, up, rows, sh):
    c = shapes.flat(G[tag, ch][1]); s = px * Z / 2048; xs = [p[0] for q in c for p in q]; o = (W * Z - (max(xs) - min(xs)) * s) / 2 - min(xs) * s
    return [[sh[int(v * 15 + .5)] for v in map(lambda v: min(1, v), r)] for r in shapes.cover([[(p[0] * s + o, p[1] * s, 1) for p in q] for q in c], 0, W * Z, up * Z, rows * Z)]
def drawn(a, Z, W, up, rows, sh, line=1):
    x0 = (W - a.w) // 2; im = [[sh[0]] * W for _ in range(rows)]
    for y, r in enumerate(a.m): im[up - a.top + y][x0:x0 + a.w] = [sh[v] for v in r]
    im = png.big(im, Z)
    if line and Z > 3:
        for y in (up * Z,): im[y] = [(214, 120, 110) if x % 4 < 2 else p for x, p in enumerate(im[y])]
    return im
def line(items, px, Z, sh, tag='8'):
    """items: pairs plain, drawn"""
    up = max(a.top for p in items for a in p) + 1; rows = up + max(max(a.below for p in items for a in p), 0) + 1; out = [[] for _ in range(rows * Z)]; small = [[] for _ in range(rows)]; second = [[] for _ in range(rows)]
    for p, a in items:
        W = max(p.w, a.w) + 2
        for im in ([outline(a.name[0], tag, px, Z, W, up, rows, sh)] if px else []) + [drawn(q, Z, W, up, rows, sh) for q in (p, a)]:
            for l, r in zip(out, im): l += r + [WHITE] * 2
        for t, q in ((small, p), (second, a)):
            for l, r in zip(t, drawn(q, 1, W, up, rows, sh)): l += r
        for l in out: l += [WHITE] * 4
    return out + [[WHITE]] * 3 + small + [[WHITE]] * 2 + second
def save(path, lines):
    w = max(len(r) for l in lines for r in l); o = []
    for l in lines: o += [r + [WHITE] * (w - len(r)) for r in l] + [[WHITE] * w] * 6
    png.save(path, o); print(path, w, len(o))
SIZES = {10: (13.15, 12), 12: (16.86, 12), 15: (21.07, 12), 17: (23.79, 12), 20: (27.09, 10), 21: (29.28, 10), 26: (35.99, 8)}
CAPS = ('BDPR', 'CGOQ', 'EFLTIHJU', 'MNWVA', 'XYKZS?'); SMALL = ('bdpqg', 'oceas', 'hmnur', 'iljft', 'kvwxyz')
def main(plain, out):
    def two(f): return grays.load(f, plain + '/'), grays.load(f)
    def pick(P, A, names): return [(P[c], A[c]) for c in names if c in A and c in P]
    if out.endswith('.png'):
        f = sys.argv[3]; P, A = two(f); px, Z = float(sys.argv[4]), int(sys.argv[5]); sh = shades(*(INK if f[0] == 'l' and f[1] == 'e' else VALUE if f[0] == 'v' else COORD if f[0] == 'c' else LABEL if f[0] == 'l' else MARK))
        return save(out, [line(pick(P, A, r.split(',') if ',' in r else [r] if r in A else r), px, Z, sh, '8' if f[1] == 'e' else '6') for r in sys.argv[6:]])
    for n, (px, Z) in SIZES.items(): P, A = two('letters%d.txt' % n); save('%s/gray_letters%d.png' % (out, n), [line(pick(P, A, r), px, Z, shades(*INK)) for r in CAPS + (SMALL if 'a' in A else ()) if pick(P, A, r)])
    save(out + '/gray_values.png', [line(pick(*two('values%d.txt' % n), r), n * 2048 / 1490, 12, shades(*VALUE), '6') for n in (5, 6, 7, 8, 10) for r in ('01234', '56789')])
    save(out + '/gray_coords.png', [line(pick(*two('coords%d.txt' % n), r), n * 2048 / 1490, 10, shades(*COORD, light), '6') for light in (1, 0) for n in (7, 9, 10) for r in ('ABCDEFGH', 'IJKLMNO', '01234', '56789')])
    save(out + '/gray_labels.png', [line(pick(*two('labels%d.txt' % n), 'DLTW'), n * 2048 / 1490, 10, shades(*LABEL, light), '6') for light in (1, 0) for n in (6, 7, 9)])
    rows = []
    for n in (640, 800, 1024):
        P, A = two('marks%d.txt' % n); rows += [line(pick(P, A, ['star']), 0, 8, shades(*LABEL)), line(pick(P, A, ['arrow']), 0, 8, shades(*ARROW)), line(pick(P, A, ['circle1', 'circle2']), 0, 8, shades(*MARK)), line(pick(P, A, ['circle3', 'circle4']), 0, 8, shades(*MARK)), line(pick(P, A, ['disc']), 0, 8, shades(11, 0)), line(pick(P, A, ['frame%d' % i for i in range(1, 5)]), 0, 12, shades(*MARK)), line(pick(P, A, [k for k in A if k[:3] == 'cor']), 0, 12, shades(*CORNER))]
    save(out + '/gray_marks.png', rows)
main(*sys.argv[1:3])
