#!/usr/bin/env python3
"""Plain coverage of Inter's outlines by rule (shapes.py), as text art like that in ../gray: what the drawn smooth shapes began with, and are compared with.
   plain.py DIR     writes the files there. Never into ../gray: those are drawn since."""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from shapes import load, glyph, Hinter, cover
import grays
G = load(HERE + '/../outlines.txt'); U = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
LETTERS = {10: (13.15, 7), 12: (16.86, 9), 15: (21.07, 12), 17: (23.79, 13), 20: (27.09, 15), 21: (29.28, 16), 26: (35.99, 20)}       # capital: MAGPIEdx's size in pixels an em, small x
VALUES = (5, 6, 7, 8, 10)
LABELS = {6: (8.2, 1.3, 1.15), 7: (9.5, 1.45, 1.3), 9: (12, 1.7, 1.5)}          # size, stem, bar. MAGPIEdx's own at a square of 34: 9.2 with stems of 1.2
COORDS = {7: (10.4, 1.8, 1.5), 9: (12.2, 2, 1.65), 10: (13.9, 2.2, 1.9)}        # and 12 with 1.56
UNIT = (600 - 18 - 14) / 15 + 1
MARKS = {640: (28, 39, 2, 3), 800: (35, 48, 3, 4), 1024: (45, 59, 3, 4)}        # pitch, rack tile's height, ring round a held tile, arrow's thickness

def disc(n, inside, S=16):
    return [[int(sum(inside(x + (i % S + .5) / S, y + (i // S + .5) / S) for i in range(S * S)) / S / S * 15 + .5) for x in range(n)] for y in range(n)]
def trim(m):
    while not any(m[0]): m = m[1:]
    while not any(m[-1]): m = m[:-1]
    while not any(r[0] for r in m): m = [r[1:] for r in m]
    while not any(r[-1] for r in m): m = [r[:-1] for r in m]
    return m
def corner(r):
    """the upper left corner of a box with round corners: how much of each pixel is inside"""
    n = max(1, math.ceil(r - .05)); m = disc(n, lambda u, v: u >= r or v >= r or (r - u) ** 2 + (r - v) ** 2 <= r * r)
    while len(m) > 1 and all(v == 15 for v in m[-1]) and all(q[-1] == 15 for q in m): m = [q[:-1] for q in m[:-1]]
    return m
def frame(r, w):
    within = lambda u, v, r: u >= 0 and v >= 0 and (u >= r or v >= r or (r - u) ** 2 + (r - v) ** 2 <= r * r)
    return disc(max(math.ceil(r - .05), w), lambda u, v: within(u, v, r) and not within(u - w, v - w, max(0, r - w)))
def arrow(sq, wide):
    """M4 12h15M13 6l6 6-6 6 in a box of 24, 78% of the square, round ends"""
    k = .78 * sq / 24; o = sq * .11; c = sq / 2; tip = o + 19 * k; parts = [((o + 4 * k, c), (tip, c)), ((o + 13 * k, c - 6 * k), (tip, c)), ((tip, c), (o + 13 * k, c + 6 * k))]
    def dist(x, y, a, b): dx, dy = b[0] - a[0], b[1] - a[1]; t = max(0, min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy))); return math.hypot(x - a[0] - t * dx, y - a[1] - t * dy)
    return disc(sq, lambda x, y: any(dist(x, y, *p) <= wide / 2 for p in parts), 8)
def star(sq):
    R = sq * .19; cx, cy = sq / 2, sq / 2 + R * .08; P = [[(cx + (R if i % 2 == 0 else R * .45) * math.sin(math.pi * i / 5), sq - cy + (R if i % 2 == 0 else R * .45) * math.cos(math.pi * i / 5), 1) for i in range(10)]]
    return [[int((a + b) / 2 * 15 + .5) for a, b in zip(r, r[::-1])] for r in cover(P, 0, sq, sq, sq)]

def write(where, name, items):
    with open('%s/%s.txt' % (where, name), 'w') as f: f.write('\n'.join(grays.text(*i) for i in items))
def shapes_of(h, tag, chars):
    for ch in chars: m, top, *_ = glyph(h, ch, G[tag, ch][1]); yield ch, m, len(m) - top
def main(d):
    os.makedirs(d, exist_ok=True)
    for cap, (px, xh) in LETTERS.items(): write(d, 'letters%d' % cap, shapes_of(Hinter(px, cap, xh, 353, 288), '8', U + ('?' if cap in (17, 21, 26) else U.lower())))
    for cap in VALUES: write(d, 'values%d' % cap, shapes_of(Hinter(cap * 2048 / 1490, cap, None, 265, 215), '6', '0123456789'))
    for f, t, chars in (('labels', LABELS, 'DLTW'), ('coords', COORDS, U[:15] + '0123456789')):
        for cap, v in t.items(): write(d, '%s%d' % (f, cap), shapes_of(Hinter(v[0], cap, None, 267, 228, v[1], v[2]), '6', chars))
    for n, (pitch, rh, held, aw) in MARKS.items():
        k = pitch / UNIT; sq = pitch - 1; sp = .78 * 23.4 * k; c = 20 if sq % 2 == 0 else 20.5; it = [('star', trim(star(sq))), ('arrow', trim(arrow(sq, aw)))]
        R = min((r / 2 for r in range(10, 40) if (sq / 2 - r / 2) % 1 == 0), key=lambda r: abs(r - .725 * sp)); RD = R + .5 if sp * .025 > .4 else R; c = math.ceil(RD) + R % 1
        for w in range(1, 5): it.append(('circle%d' % w, trim(disc(int(2 * c), lambda x, y: (R - w) ** 2 < (x - c) ** 2 + (y - c) ** 2 <= R * R))))
        it.append(('disc', trim(disc(int(2 * c), lambda x, y: (x - c) ** 2 + (y - c) ** 2 <= RD * RD))))
        for w in range(1, 5): it.append(('frame%d' % w, frame(3 * k, w)))
        for name, r in (('square', 3 * k), ('tile', 4 * k), ('inner', max(.6, 3 * k - 2)), ('tileinner', max(1, 4 * k - 2)), ('rack', 5 * rh / 44), ('rackinner', 5 * rh / 44 - 2), ('held', 5 * rh / 44 + held)): it.append(('corner/' + name, corner(r)))
        write(d, 'marks%d' % n, it)
if __name__ == '__main__': main(sys.argv[1])
