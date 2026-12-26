#!/usr/bin/env python3
"""Looks over the one-bit shapes in ../bits by rule, then their places on the squares and tiles in ../dxdata.c (run mkdx.py first).
   checkbits.py [-v]     Says what is out of rule and not in ALLOWED below; each entry there was looked at and is meant. -v prints the darkness of each letter."""
import math, os, re, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
import bits
from shapes import load, cover, flat, rnd
G = load(HERE + '/../outlines.txt'); U = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'; L = U.lower(); bad = []; used = set(); done = 0
# height of a capital: stem, bar, height of a small x, descender, and MAGPIEdx's size in pixels an em
SIZES = {10: (2, 2, 7, 3, 13.15), 12: (3, 2, 9, 3, 16.86), 15: (4, 3, 12, 4, 21.07), 17: (4, 3, 0, 0, 23.79), 20: (5, 4, 15, 6, 27.09), 21: (5, 4, 0, 0, 29.28), 26: (6, 5, 0, 0, 35.99)}
# (rule, letter, size or 0 for all): why
ALLOWED = {
 ('height', 'f', 0): 'f, i and j pass the ascender by a row, as in Inter; at 10 they do not', ('height', 'i', 0): '', ('height', 'j', 0): '',
 ('height', 't', 0): 't is lower than the ascender, as in Inter',
 ('bar', 'e', 10): 'the middle bar of a and e is a pixel thinner where the height does not leave room for three bars and two openings', ('bar', 'a', 10): '', ('bar', 'e', 15): '', ('bar', 'e', 20): '', ('symmetry', 'H', 21): 'the rows left over from three bars and two openings are odd: the lower opening has the one more', ('symmetry', 'H', 26): '',
}
def say(rule, ch, size, text):
    global done
    for k in ((rule, ch, size), (rule, ch, 0)):
        if k in ALLOWED: used.add(k); return
    bad.append('%s %s %s: %s' % (size, ch, rule, text))
def runs(r):
    """the runs of ink in a row: [from, to)"""
    return [(m.start(), m.end()) for m in re.finditer('#+', r)]
def turn(a): return [''.join(c) for c in zip(*a)]
def strokes(a, least):
    """widths of the strokes that run straight down for at least that many rows"""
    out = []; open_ = {}
    for y, r in enumerate(list(a) + ['']):
        now = set(runs(r))
        for k in list(open_):
            if k not in now:
                if y - open_[k] >= least: out.append((k[1] - k[0], k[0], open_[k], y - open_[k]))
                del open_[k]
        for k in now: open_.setdefault(k, y)
    return out
def parts(a, c, eight):
    """connected parts of the pixels c, each a list"""
    left = {(x, y) for y, r in enumerate(a) for x, v in enumerate(r) if v == c}; out = []
    while left:
        q = [left.pop()]; p = []
        while q:
            x, y = q.pop(); p.append((x, y))
            for i, j in ((1, 0), (-1, 0), (0, 1), (0, -1)) + (((1, 1), (1, -1), (-1, 1), (-1, -1)) if eight else ()):
                if (x + i, y + j) in left: left.remove((x + i, y + j)); q.append((x + i, y + j))
        out.append(p)
    return out
def steps(v):
    """lengths of the runs of equal numbers"""
    out = []; last = None
    for x in v:
        if x == last: out[-1] += 1
        else: out.append(1); last = x
    return out
def corner(a, right=0, bottom=0):
    """how far in each row begins, from a corner on, until the first that is not in at all"""
    o = []
    for r in a[::-1] if bottom else a:
        r = r[::-1] if right else r; i = r.find('#')
        if i <= 0: break
        o.append(i)
    return o
def common(a, size, name, comps=1, holes=0, thin=False):
    """what holds for every shape: no lone pixel, no pinhole, so many parts and closed counters"""
    global done
    done += 1
    for p in parts(a, '#', thin):
        if len(p) == 1: say('lone', name, size, 'a pixel by itself at %d, %d' % p[0])
    pad = ['.' * (len(a[0]) + 2)] + ['.' + r + '.' for r in a] + ['.' * (len(a[0]) + 2)]; h = parts(pad, '.', 0); n = len(h) - 1
    for p in h:
        if len(p) == 1: say('pinhole', name, size, 'an opening of one pixel')
    if len(parts(a, '#', 1)) != comps: say('parts', name, size, '%d parts, not %d' % (len(parts(a, '#', 1)), comps))
    if n != holes: say('counters', name, size, '%d closed openings, not %d' % (n, holes))
    if not (any(r[0] == '#' for r in a) and any(r[-1] == '#' for r in a) and '#' in a[0] and '#' in a[-1]): say('empty', name, size, 'an empty row or column at the edge')

HOLES = dict(dict.fromkeys('ADOPQRabdegopq', 1), B=2)
def area(ch, tag='8'):
    """ink of the outline in square ems"""
    m = cover([[(x * 64 / 2048, y * 64 / 2048, t) for x, y, t in p] for p in flat(G[tag, ch][1])], -4, 80, 56, 76); return sum(map(sum, m)) / 4096
AREA = {c: area(c) for c in U + L + '?'}
AREA['l'] += .8 * (AREA['l'] / .756) ** 2         # its foot, which the outline has not: a stem long, four fifths of one thick
dark = {}
for size, (s, b, xh, desc, px) in SIZES.items():
    A = bits.load('letters%d.txt' % size); want = U + (L if xh else '?'); assert {c[0] for c in A} == set(want), (size, set(A) ^ set(want))
    for name, g in A.items():
        ch = name[0]; a = g.rows; common(a, size, name, 2 if ch in 'ij?' else 1, HOLES.get(ch, 0))
        up = size if ch in U + 'bdhkl?' else xh if ch in 'acegmnopqrsuvwxyz' else size; dn = desc if ch in 'gjpqy' else 0
        if (g.top, g.below) != (up, dn): say('height', ch, size, '%d above the line and %d below, not %d and %d' % (g.top, g.below, up, dn))
        # upright strokes, those of slanted letters by their feet
        if ch not in 'AKMVWXYZkvwxyzS?s':
            for w, x, y, n in strokes(a, b + 1):
                if w != s and w < 2 * s and len(a[0]) != w: say('stem', ch, size, '%d wide at %d, %d, not %d' % (w, x, y, s))
        if ch not in 'AKVWXYMNkvwxyS?sij':
            for w, x, y, n in strokes(turn(a), max(3, s)):
                if w != b and w < min(size, xh or size) * .6 and w < 2 * b: say('bar', ch, size, '%d high at row %d, not %d' % (w, x, b))
        if ch in 'AHIMOTUVWXYovwx' and any(r != r[::-1] for r in a): say('symmetry', ch, size, 'left and right differ')
        if ch in 'HIOXNSZKoxszkCEBD' and ch not in 'BEC':
            o = a[-xh:] if ch == 'k' else a
            t = [r[::-1] for r in o[::-1]] if ch in 'NSZsz' else o[::-1]
            if t != o: say('symmetry', ch, size, 'upper and lower half differ')
        # slanted strokes: the steps of the outer edge
        if ch in 'AVWXYMNKZvwxkyz':
            e = {'A': [r.index('#') for r in a], 'V': 0, 'W': 0, 'v': 0, 'w': 0}.get(ch, 1)
            half = [r for r in (a[:len(a) // 2] if ch in 'XxK' else a[-xh:][:xh // 2] if ch == 'k' else a[:xh] if ch == 'y' else a[b:-b] if ch in 'Zz' else a)]
            if ch in 'AVWXxvwy': v = [r.index('#') for r in half]
            elif ch in 'Kk': v = [len(r) - r.rindex('#') for r in half]
            elif ch in 'Zz': v = [r.index('#') for r in half]
            elif ch == 'Y': v = [r.index('#') for r in half]; v = v[:v.index(max(v))]
            elif ch == 'N': v = [runs(r)[0][1] for r in half]; v = v[:next(i for i, (p, q) in enumerate(zip(v, v[1:] + [0])) if q < p) + 1]
            else: v = [runs(r)[0][1] for r in half][:len(half) // 2]
            q = steps(v); d = [abs(p - r) for p, r in zip(v, v[1:]) if p != r]; q = q[1:-1] if len(q) > 3 else q
            if d and max(d) > 1 or q and max(q) - min(q) > 1: say('slope', ch, size, 'uneven steps %s' % v)
        dark.setdefault(size, {})[name] = sum(r.count('#') for r in a) / (AREA[ch] * px * px)
    # families
    g = A['G'].rows; m = 0                       # rows of the mouth of G: free at the right edge
    for x in g: m += x[-1] == '.' and x[:s] == '#' * s and x.rstrip('.') == '#' * len(x.rstrip('.'))
    if m < 2: say('mouth', 'G', size, 'only %d free rows between terminal and bar' % m)
    if '.' in A['Q'].rows[-1].strip('.'): say('foot', 'Q', size, 'a notch between bowl and tail')
    c = {ch: corner(A[ch].rows) for ch in 'OCGQ'}
    if len(set(map(str, c.values()))) > 1 or len({str(corner(A[ch].rows, 0, 1)) for ch in 'OCGQ'} | {str(c['O'])}) > 1: say('bowl', 'CGOQ', size, str(c))
    c = {'B': corner(A['B'].rows, 1, 1), 'P': corner(A['P'].rows, 1), 'R': corner(A['R'].rows, 1)}
    if len(set(map(str, c.values()))) > 1: say('corner', 'BPR', size, str(c))
    if corner(A['D'].rows, 1) != corner(A['O'].rows): say('corner', 'D', size, 'not that of O')
    for ch in 'OBUJDS' + ('ocnbe' if xh else ''):
        for v in (corner(A[ch].rows, ch in 'BDPR', ch in 'UJB'),):
            d = [p - q for p, q in zip(v, v[1:] + [0]) if p != q]; t = steps(v)      # level steps grow shorter, upright ones longer
            if d != sorted(d, reverse=True) or t != sorted(t): say('curve', ch, size, 'steps %s' % v)
    if xh:
        w = {k: A[k].rows for k in 'bdpqnhum'}; b_ = w['b'][-xh:]
        if [r[::-1] for r in w['d'][-xh:]] != b_ or w['p'][:xh] != b_ or [r[::-1] for r in w['q'][:xh]] != b_ or b_ != b_[::-1]: say('bowl', 'bdpq', size, 'differ')
        if w['h'][-xh:] != w['n'] or [r[::-1] for r in w['n'][::-1]] != w['u']: say('arch', 'hnu', size, 'differ')
        if any(corner(w['m'], 1) != corner(w['n'], 1) for _ in (1,)): say('arch', 'm', size, 'not that of n')
FIG = {'0': 1, '4': 1, '6': 1, '8': 2, '9': 1, '10': 1}; HL = dict(A=1, B=2, D=1, O=1)
for f in ('values', 'coords', 'labels'):
    for n in {'values': (5, 6, 7, 8, 10), 'coords': (7, 9, 10), 'labels': (6, 7, 9)}[f]:
        A = bits.load('%s%d.txt' % (f, n)); s = 2 if n >= 9 or f == 'coords' else 1
        for ch, g in A.items():
            a = g.rows; common(a, f + str(n), ch, 2 if ch == '10' else 1, 0 if ch == '4' and (f, n) in (('values', 5), ('coords', 7)) else dict(FIG, **HL).get(ch, 0), s == 1)
            if g.h != n: say('height', ch, f + str(n), 'is %d' % g.h)
            if ch not in '247AKMNW10' or ch in '1':
                for w, x, y, m in strokes(a, 3):
                    if w != s: say('stem', ch, f + str(n), '%d wide, not %d' % (w, s))
            if ch in 'AHIMOTW08' and any(r != r[::-1] for r in a): say('symmetry', ch, f + str(n), 'left and right differ')
        if f == 'coords' and A['O'].rows == A['0'].rows: say('alike', 'O0', f + str(n), 'the same shape')
        if '6' in A and [r[::-1] for r in A['6'].rows[::-1]] != A['9'].rows: say('turned', '69', f + str(n), '9 is not 6 turned round')
for n in (640, 800, 1024):
    A = bits.load('marks%d.txt' % n)
    if [corner([x]) for x in A['disc'].rows] != [corner([x]) for x in A['circle1'].rows]: say('outline', 'disc', n, 'not that of the circle')
    for k, g in A.items():
        a = g.rows
        if k == 'arrow':
            if a != a[::-1]: say('symmetry', k, n, 'upper and lower half differ')
        elif any(r != r[::-1] for r in a) and k[:5] != 'frame': say('symmetry', k, n, 'left and right differ')
        if k[:5] in ('circl', 'disc', 'frame') and turn(a) != a: say('symmetry', k, n, 'not the same turned over its diagonal')

print('darkness: ink against Inter\'s own outline, each size\'s mean = 1')
for size, d in dark.items():
    for grp in (U, L):
        v = {c: x for c, x in d.items() if c[0] in grp}
        if not v: continue
        m = sum(v.values()) / len(v); r = sorted((x / m, c) for c, x in v.items()); print('  %d %s: mean %.2f of the outline; lightest %s, darkest %s' % (size, grp[0] + '-' + grp[-1], m, ' '.join('%s %.2f' % (c, x) for x, c in r[:3]), ' '.join('%s %.2f' % (c, x) for x, c in r[-3:])))
        if '-v' in sys.argv: print('   ', ' '.join('%s %.2f' % (c, x / m) for c, x in v.items()))
        for x, c in r:                       # at 10 one pixel is 2 to 4%
            if abs(x - 1) > (.17 if size == 10 else .14):  say('darkness', c, size, '%.2f of the mean' % x)

# ---- places, from dxdata.c ----
src = open(HERE + '/../dxdata.c').read(); hdr = re.search(r'const char \*name;(.*?)\} DxSize', open(HERE + '/../dxtiles.h').read(), re.S).group(1)
F = [re.sub(r'\[.*', '', f).strip() for f in re.sub(r'/\*.*?\*/', '', hdr, flags=re.S).replace('short', '').replace(';', ',').split(',') if f.strip()]
Z = [dict(zip(['name'] + F, eval('[' + l.strip().rstrip(',')[1:-1].replace('{', '[').replace('}', ']') + ']'))) for l in re.search(r'dx_size\[3\] = \{\n(.*?)\n\};', src, re.S).group(1).split('\n')]
S = [tuple(map(int, re.findall(r'\{([\d,-]+)\}', l)[1].split(','))) for l in re.search(r'dx_shape\[\d+\]\[2\] = \{\n(.*?)\n\};', src, re.S).group(1).split('\n')]
B = list(map(int, re.search(r'dx_bits\[\d+\] = \{\n(.*?)\n\};', src, re.S).group(1).replace('\n', '').split(',')))
def put(n): p, x, y, w, h = S[n]; t = (w + 7) // 8; return {(x + i, y + r) for r in range(h) for i in range(w) if B[p + r * t + i // 8] >> (7 - i % 8) & 1}
def gap(a, b):
    """free pixels between two shapes, slantwise too"""
    return min((max(abs(x - u), abs(y - v)) - 1 for x, y in a for u, v in b), default=99)
print('places (free pixels):'); near = lambda q, w, h: min(min(x, y, w - 1 - x, h - 1 - y) for x, y in q)
VAL = {1: 'AEILNORSTU', 2: 'DG', 3: 'BCMP', 4: 'FHVWY', 5: 'K', 8: 'JX', 10: 'QZ'}
for z in Z:
    sq, name = z['sq'], z['name']; ring = 3 if z['inset'] > 2 else 2; let = [put(z['let'] + i) for i in range(52)]; val = [put(z['val'] + i) for i in range(11)]; rl = [put(z['rlet'] + i) for i in range(27)]; rv = [put(z['rval'] + i) for i in range(11)]
    v1 = min(gap(let[U.index(c)], val[n]) for n in VAL for c in VAL[n]); v2 = min(gap(rl[U.index(c)], rv[n]) for n in VAL for c in VAL[n]); v3 = min(gap(p, q) for p in let[:26] for q in val)
    e1 = min(near(q, sq, sq) for q in val) - ring; e2 = min(near(q, z['rw'], z['rh']) for q in rv); f = []
    for k in range(1, 5): i = z['inset']; n = sq - 2 * i; f.append(min(near(q, sq, sq) for q in let) - i - k)
    cs = [min(gap(put(z['slet'] + i), put(z['circle'] + k)) for i in range(52)) for k in range(4)]; near_ = [c for i, c in enumerate(U + L) if gap(put(z['slet'] + i), put(z['circle'] + z['cstroke'] - 1)) < 1]
    off = [(ch, (min(x for x, y in q) + max(x for x, y in q) + 1 - sq) / 2) for ch, q in zip(U + L, let)]; lab = min(near(put(z['lab'] + i), sq, sq) for i in range(4))
    print('  %s: letter to its number %d (any number %d), on the rack %d; number to the ring of a held tile %d, to the edge of a rack tile %d; letter to a square 1 to 4 thick %s, to a circle %s; label to the edge %d; off the middle at most %.1f' % (name, v1, v3, v2, e1, e2, f, cs, lab, max(abs(o) for c, o in off)))
    for what, v in (('letter and number', v3), ('letter and number on the rack', v2), ('number and ring', e1), ('letter and square of normal thickness', f[z['stroke'] - 1]), ('letter and circle of normal thickness', cs[z['cstroke'] - 1])):
        if v < 1: say('margin', what, name, 'touch ' + (''.join(near_) if 'circle' in what else ''))
    # told apart, each on its tile
    for p in ('Il', 'Ii', 'OQ', 'CG', 'uv', 'nr', 'nm', 'oe', 'ce', 'ij', 'BR', 'PR', 'DO', 'gq', 'VY', 'UV', 'aoe'[:2]):
        d = len(let[(U + L).index(p[0])] ^ let[(U + L).index(p[1])]); m = len(let[(U + L).index(p[0])]); 
        if d < .07 * m: say('alike', p, name, 'only %d pixels differ' % d)
print('%d shapes looked over' % done)
for k in sorted(ALLOWED, key=str):
    if k not in used: print('not needed any more: %s %s %s' % k)
print('meant to be out of rule:'); [print('  %s %s%s%s' % (k[1], k[0], ' at %s' % k[2] if k[2] else '', ': ' + v if v else '')) for k, v in ALLOWED.items()]
print('\n'.join(['OUT OF RULE:'] + bad) if bad else 'all else is in rule'); sys.exit(bool(bad))
