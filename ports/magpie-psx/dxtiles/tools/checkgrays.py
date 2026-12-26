#!/usr/bin/env python3
"""Looks over the smooth shapes in ../gray by rule, then their places in ../dxdata.c (run mkdx.py first).
   checkgrays.py [-v] [DIR]     Says what is out of rule and not in ALLOWED; each entry there was looked at and is meant. -v prints the darkness of each letter. DIR: other shapes than those in ../gray.
Darkness is measured as light: how much less of it a tile sends out, with the shades of the palette. A pixel half covered is blended half way between two sRGB numbers, and that takes 3/4 of the light."""
import os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import grays
from shapes import load, cover, flat
from plain import LETTERS, G, U
where = ([a for a in sys.argv[1:] if a[0] != '-'] or [HERE + '/../gray'])[0] + '/'; L = U.lower(); bad = []; used = set(); done = 0
SIZES = {10: (2, 2, 3), 12: (3, 2, 3), 15: (4, 3, 4), 17: (4, 3, 0), 20: (5, 4, 6), 21: (5, 4, 0), 26: (6, 5, 0)}         # capital: stem, bar, rows under the line of p and q
SMALL = {('values', 5): 1, ('values', 6): 1, ('values', 7): 1, ('values', 8): 1, ('values', 10): 2, ('labels', 6): 1, ('labels', 7): 1, ('labels', 9): 2, ('coords', 7): 2, ('coords', 9): 2, ('coords', 10): 2}
# (rule, shape, size or 0 for all): why
ALLOWED = {
 ('even', 'W', 15): 'the two inner strokes are still one under the peak', ('darkness', 'W/circle', 15): 'narrow, to stand free in the circle',
 ('margin', 'Q', '640x480 board'): 'the tail goes below the line, as in Inter, and there the 10 stands: the letter lies on top, as before', ('margin', 'Q', '640x480 rack'): '', ('margin', 'Q', '800x600 rack'): '', ('margin', 'Q', '1024x768 rack'): '',
 ('margin', 'circle', '640x480'): 'M V W Y are as wide as the circle there: their corners come to the pixel beside it, not onto it',
 ('sharp', 'i', 0): 'the dot is round, its first row has less than a full stem', ('sharp', 'j', 0): '',
 ('symmetry', 'T', 'labels6'): 'its stroke of 1.2 or 1.47 pixels stands in the middle of a bar 4 pixels longer', ('symmetry', 'T', 'labels7'): '', ('symmetry', 'H', 21): 'an odd number of rows is left over from three bars and two openings: the lower opening has the one more', ('symmetry', 'H', 26): '', ('symmetry', 'E', 21): '', ('symmetry', 'E', 26): '',
}
def say(rule, ch, size, text):
    for k in ((rule, ch, size), (rule, ch, 0)):
        if k in ALLOWED: used.add(k); return
    bad.append('%s %s %s: %s' % (size, ch, rule, text))
def lin(c): return sum(k * (v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4) for k, v in zip((.2126, .7152, .0722), c))
SRC = open(HERE + '/../dxdata.c').read()
def table(name): return [list(map(int, re.findall(r'-?\d+', r))) for r in re.findall(r'\{([-\d,\s]+)\}', re.search(name + r'\[.*?= \{\n(.*?)\n?\};', SRC, re.S).group(1))]
DAC, KIND, RAMP = table('dx_dac'), table('dx_kind')[0], table('dx_ramp')
Y = [lin([DAC[1][(c - 32) * 3 + j] / 63 for j in range(3)]) for c in RAMP[len(RAMP) // 2 + KIND[8]]]; LIGHT = [(Y[0] - y) / (Y[0] - Y[15]) for y in Y]      # letters on an ivory tile
def turn(m): return [list(c) for c in zip(*m)]
def runs(v, test):
    out = []; a = None
    for i, x in enumerate(list(v) + [None]):
        t = x is not None and test(x)
        if t and a is None: a = i
        if not t and a is not None: out.append((a, i)); a = None
    return out
def fringe(m, least):
    """a straight edge that is gray: so many equal levels in a column, all with full ink on the same side and nothing on the other"""
    w = len(m[0]); out = []
    for x in range(w):
        for side in (-1, 1):
            n = 0; last = None
            for y in range(len(m) + 1):
                v = m[y][x] if y < len(m) and 0 < m[y][x] < 15 and 0 <= x + side < w and m[y][x + side] == 15 and (not 0 <= x - side < w or m[y][x - side] == 0) else None
                if v is not None and v == last: n += 1
                else:
                    if last is not None and n >= least: out.append((x, y - n, n))
                    n = 1
                last = v
    return out
def strokes(m, least):
    """widths of the full strokes that run straight for at least so many rows, with nothing on either side: (width, column, row, rows)"""
    open_ = {}; out = []
    for y in range(len(m) + 1):
        now = {k for k in (runs(m[y], lambda v: v == 15) if y < len(m) else []) if (k[0] == 0 or m[y][k[0] - 1] == 0) and (k[1] == len(m[y]) or m[y][k[1]] == 0)}
        for k in list(open_):
            if k not in now:
                if y - open_[k] >= least: out.append((k[1] - k[0], k[0], open_[k], y - open_[k]))
                del open_[k]
        for k in now: open_.setdefault(k, y)
    return out
def common(m, size, name, straight):
    global done
    done += 1; h, w = len(m), len(m[0])
    if any(v == 1 for r in m for v in r) and name[:6] != 'corner': say('level', name, size, 'a pixel of level 1, not to be seen')
    if name[:6] == 'corner': return
    if not (any(m[0]) and any(m[-1]) and any(r[0] for r in m) and any(r[-1] for r in m)): say('empty', name, size, 'an empty row or column at the edge')
    for what, t in (('gray edge', m), ('gray line', turn(m))):
        for x, y, n in fringe(t, straight): say(what, name, size, '%d equal grays along a straight edge, at %d, from %d' % (n, x, y))
    for y in range(1, h - 1):                # a light spot in a stroke: gray with full ink on all four sides
        for x in range(1, w - 1):
            if m[y][x] < 15 and all(m[y + j][x + i] == 15 for i, j in ((0, 1), (0, -1), (1, 0), (-1, 0))): say('light spot', name, size, 'at %d, %d' % (x, y))
def outer(m, right=0, low=0):
    """the outer quarter of a round letter, up to the first full pixel in each row"""
    o = []
    for r in m[::-1] if low else m:
        r = r[::-1] if right else r; i = next(i for i, v in enumerate(r) if v == 15); o.append(tuple(r[:i]))
        if i == 0: break
    return o
AREA = {}
def area(ch):
    if ch not in AREA: AREA[ch] = sum(map(sum, cover([[(x / 32, y / 32, t) for x, y, t in p] for p in flat(G['8', ch][1])], -4, 80, 56, 76))) / 4096 * (1 if ch != 'l' else 1.18)      # l: with its foot, which the outline has not
    return AREA[ch]
dark = {}
for size, (s, b, desc) in SIZES.items():
    A = grays.load('letters%d.txt' % size, where); px, xh = LETTERS[size]; want = U + (L if desc else '?'); assert {c[0] for c in A} == set(want), (size, set(A) ^ set(want))
    for name, g in A.items():
        ch = name[0]; m = g.m; common(m, size, name, max(4, s)); up = size if ch in U + 'bdhkl?' else xh if ch in 'acegmnopqrsuvwxyz' else size + (size > 10) if ch in 'fij' else g.top; dn = desc if ch in 'pqyj' else g.below if ch in 'gQ' else 0
        if (g.top, g.below) != (up, dn): say('height', ch, size, '%d above the line and %d below, not %d and %d' % (g.top, g.below, up, dn))
        # sharp above and below: the first and last row hold full ink, for flat letters as much as a stem
        for what, r in (('top', m[0]), ('foot', m[-1])):
            n = sum(v == 15 for v in r); flat_ = ch in 'HIKLMNPRTXYZBDEFhiklmnrz' or ch == 'U' and what == 'top' or ch in 'AVWvwxy' and (what == 'top') == (ch != 'A')
            if n < (s - (s > 3) if flat_ and ch in 'KXYVWvwxyRA' else s if flat_ else 1): say('sharp', ch, size, '%s row has %d full pixels' % (what, n))
        if ch not in 'AKMVWXYZkvwxyzS?sQ':
            for w, x, y, n in strokes(m, b + 1):
                if w != s and w < 2 * s and len(m[0]) != w: say('stem', ch, size, '%d wide at %d, %d, not %d' % (w, x, y, s))
        if ch not in 'AKVWXYMNkvwxyS?sijQR':
            for w, x, y, n in strokes(turn(m), max(3, s)):
                if w != b and w < size * .5 and w < 2 * b: say('bar', ch, size, '%d high at row %d, not %d' % (w, x, b))
        if ch in 'AHIMOTUVWXYiovwx' and any(r != r[::-1] for r in m): say('symmetry', ch, size, 'left and right differ')
        if ch in 'CDEHIOco' and m != m[::-1]: say('symmetry', ch, size, 'upper and lower half differ')
        if ch in 'NSZIOHszo' and m != [r[::-1] for r in m[::-1]]: say('symmetry', ch, size, 'not the same turned round')
        # slanted strokes: the light each takes from a row
        if ch in 'AVWvw':
            v = []; full = 2 if ch in 'AVv' else 4
            for r in m:
                p = runs(r, lambda v: v > 0)
                if len(p) == full: v += [sum(LIGHT[r[i]] for i in range(*q)) for q in p]
            if v and max(v) / min(v) > 1.25: say('even', ch, size, 'a stroke takes from %.2f to %.2f pixels a row' % (min(v), max(v)))
        dark.setdefault(size, {})[name] = sum(LIGHT[v] for r in m for v in r) / (area(ch) * px * px)
    for a, others in (('O', 'CGQ'),):
        for ch in others:
            if [len(q) for q in outer(A[ch].m)][:3] != [len(q) for q in outer(A[a].m)][:3]: say('bowl', ch, size, 'its upper left corner is not that of ' + a)
    if desc:
        if A['g'].below < A['p'].below: say('height', 'g', size, 'its hook ends above the feet of p and q')
        dot = lambda c: [[v for v in r][-A['i'].w:] for r in A[c].m[:next(y for y, r in enumerate(A[c].m) if not any(r))]]
        if dot('i') != dot('j'): say('dot', 'ij', size, 'differ')
        mir = lambda c: [r[::-1] for r in A[c].m]
        if mir('d') != A['b'].m or mir('q') != A['p'].m: say('bowl', 'bdpq', size, 'not each other in a mirror')
        if [r[::-1] for r in A['n'].m[::-1]] != A['u'].m: say('arch', 'nu', size, 'not each other turned round')
        if A['h'].m[-xh:] != A['n'].m: say('arch', 'hn', size, 'differ')
for (f, n), s in SMALL.items():
    A = grays.load('%s%d.txt' % (f, n), where)
    for ch, g in A.items():
        m = g.m; common(m, f + str(n), ch, 99 if f == 'labels' and n < 9 else 4)       # labels at 6 and 7: strokes of 1.2 and 1.47 pixels, full ink and gray beside it, for MAGPIEdx's weight
        if g.h != n: say('height', ch, f + str(n), 'is %d' % g.h)
        if ch not in '247AKMNW10':
            for w, x, y, k in strokes(m, 3):
                if w != s: say('stem', ch, f + str(n), '%d wide, not %d' % (w, s))
        if ch in 'AHIMOTW08' and any(r != r[::-1] for r in m): say('symmetry', ch, f + str(n), 'left and right differ')
        if ch in 'CDHINO0' and m != ([r[::-1] for r in m[::-1]] if ch == 'N' else m[::-1]): say('symmetry', ch, f + str(n), 'upper and lower half differ')
    if '6' in A and [r[::-1] for r in A['6'].m[::-1]] != A['9'].m: say('turned', '69', f + str(n), '9 is not 6 turned round')
for n in (640, 800, 1024):
    A = grays.load('marks%d.txt' % n, where)
    for k, g in A.items():
        m = g.m; common(m, n, k, 9)
        if k == 'arrow':
            if m != m[::-1]: say('symmetry', k, n, 'upper and lower half differ')
        elif k[:5] != 'frame' and k[:6] != 'corner' and any(r != r[::-1] for r in m): say('symmetry', k, n, 'left and right differ')
        if k[:5] in ('circl', 'disc', 'frame', 'corne') and turn(m) != m: say('symmetry', k, n, 'not the same turned over its diagonal')
    if [outer([r])[0] for r in A['disc'].m if 15 in r] != [outer([r])[0] for r in A['circle1'].m if 15 in r] and len(A['disc'].m) != len(A['circle1'].m): say('outline', 'disc', n, 'not that of the circle')

print('darkness: the light a letter takes, against Inter\'s outline')
for size, d in dark.items():
    for grp in (U, L):
        v = {c: x for c, x in d.items() if c[0] in grp}
        if not v: continue
        k = sum(v.values()) / len(v); r = sorted((x / k, c) for c, x in v.items()); sd = (sum((x - 1) ** 2 for x, c in r) / len(r)) ** .5
        print('  %d %s: mean %.2f of the outline, spread %.1f%%; lightest %s, darkest %s' % (size, grp[0] + '-' + grp[-1], k, 100 * sd, ' '.join('%s %.2f' % (c, x) for x, c in r[:3]), ' '.join('%s %.2f' % (c, x) for x, c in r[-3:])))
        if '-v' in sys.argv: print('   ', ' '.join('%s %.2f' % (c, x / k) for c, x in v.items()))
        for x, c in r:
            if abs(x - 1) > (.16 if size == 10 else .10): say('darkness', c, size, '%.2f of the mean' % x)

# ---- places, from dxdata.c ----
hdr = re.search(r'const char \*name;(.*?)\} DxSize', open(HERE + '/../dxtiles.h').read(), re.S).group(1)
F = [re.sub(r'\[.*', '', f).strip() for f in re.sub(r'/\*.*?\*/', '', hdr, flags=re.S).replace('short', '').replace(';', ',').split(',') if f.strip()]
Z = [dict(zip(['name'] + F, eval('[' + l.strip().rstrip(',')[1:-1].replace('{', '[').replace('}', ']') + ']'))) for l in re.search(r'dx_size\[3\] = \{\n(.*?)\n\};', SRC, re.S).group(1).split('\n')]
S = [tuple(map(int, re.findall(r'\{([\d,-]+)\}', l)[0].split(','))) for l in re.search(r'dx_shape\[\d+\]\[2\] = \{\n(.*?)\n\};', SRC, re.S).group(1).split('\n')]
B = list(map(int, re.search(r'dx_bits\[\d+\] = \{\n(.*?)\n\};', SRC, re.S).group(1).replace('\n', '').split(',')))
SEEN = 4                                     # lighter pixels do not make two shapes one
def put(n): p, x, y, w, h = S[n]; t = (w + 1) // 2; return {(x + i, y + r) for r in range(h) for i in range(w) if (B[p + r * t + i // 2] >> (0 if i & 1 else 4)) & 15 > SEEN}
def gap(a, b): return min((max(abs(x - u), abs(y - v)) - 1 for x, y in a for u, v in b), default=99)
VAL = {1: 'AEILNORSTU', 2: 'DG', 3: 'BCMP', 4: 'FHVWY', 5: 'K', 8: 'JX', 10: 'QZ'}
print('places: free pixels between shapes, without the faintest grays')
for z in Z:
    sq = z['sq']; let, val, rl, rv = ([put(z[k] + i) for i in range(n)] for k, n in (('let', 52), ('val', 11), ('rlet', 27), ('rval', 11))); out = []
    for what, a, b in (('board', let, val), ('rack', rl, rv)):
        g = {c: gap(a[U.index(c)], b[n]) for n in VAL for c in VAL[n]}; out.append('letter to its number, %s: %d%s' % (what, min(v for c, v in g.items() if c != 'Q'), ', Q %d' % g['Q'])); near = ''.join(c for c in g if g[c] < 1)
        for c in near: say('margin', c, '%s %s' % (z['name'], what), 'touches its number')
    ci = put(z['circle'] + z['cstroke'] - 1); near = ''.join(c for i, c in enumerate(U + L) if gap(put(z['slet'] + i), ci) < 1); i = z['inset'] + z['stroke']
    if near: say('margin', 'circle', z['name'], near + ' touch the circle')
    near = ''.join(c for c, q in zip(U + L, let) if min(min(x, y, sq - 1 - x, sq - 1 - y) for x, y in q) - i < 1)
    if near: say('margin', 'square', z['name'], near + ' touch the square')
    off = max((abs((min(x for x, y in q) + max(x for x, y in q) + 1 - sq) / 2), c) for c, q in zip(U + L, let)); out.append('off the middle at most %.1f (%s)' % off); print('  %s: %s' % (z['name'], '; '.join(out)))
print('%d shapes looked over' % done)
for k in sorted(ALLOWED, key=str):
    if k not in used: print('not needed any more: %s %s %s' % k)
print('meant to be out of rule:'); [print('  %s %s%s%s' % (k[1], k[0], ' at %s' % k[2] if k[2] else '', ': ' + v if v else '')) for k, v in ALLOWED.items()]
print('\n'.join(['OUT OF RULE:'] + bad) if bad else 'all else is in rule'); sys.exit(bool(bad))
