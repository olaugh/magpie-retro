#!/usr/bin/env python3
"""Makes dxdata.c, all that dxtiles.c draws with: the shapes of MAGPIEdx's squares and tiles at the size of the PSP's screen (magpie-dos has those of three SVGA modes), smooth and in one bit, and for each theme a palette and the tables that lead into it.
   Both are drawn: the smooth shapes in ../gray (see grays.py; checkgrays.py looks them over), the one-bit ones in ../bits (see bits.py; checkbits.py).
   mkdx.py [OUT.c]. Measures and colors are MAGPIEdx's (gui/src/platform/board_image.rs, gui/assets/main.css); its unit is a board 600 wide, squares 37.87 and gaps of 1."""
import math, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE)
from shapes import load, rnd
import bits, grays
G = load(HERE + '/../outlines.txt')

UNIT = (600 - 18 - 14) / 15 + 1
# name, pitch, rack tile w h, rows of the value, label, coordinate and rack value, ring round a held tile, how far it rises, thickness of the typing ring
MODES = [('480x272', 17, 27, 27, 5, 5, 7, 6, 2, 2, 2)]
# the PSP's squares are too small for the rules below, which would make the letters 7 high and lay the numbers over them: letters 8 high from row 1 to row 8, row 9 free, numbers from row 10 to row 14. A letter that has no number under it stands two rows lower (dxtiles.c, letter)
PX, BASE, FOOT = 11, 9, 1
LINES = 4                                   # a blank's square or circle: 1 to 4 pixels thick
FIRST, COUNT = 32, int(os.environ.get('COUNT', 160))                      # the palette entries that are ours

# ---- the store of bits ----
blob, seen, table, levels = bytearray(), {}, [], []
def store(m, smooth):
    b = bytearray()
    for r in m:
        if smooth: r = r + [0] * (len(r) & 1); b += bytes(r[i] << 4 | r[i + 1] for i in range(0, len(r), 2))
        else: r = r + [0] * (-len(r) & 7); b += bytes(sum((r[i + k] > 7) << (7 - k) for k in range(8)) for i in range(0, len(r), 8))
    b = bytes(b)
    if b not in seen: seen[b] = len(blob); blob.extend(b)
    return seen[b]
def put(pair):
    """a shape in both forms, each (rows, x, y) from the corner of the square"""
    e = []
    for (m, x, y), smooth in zip(pair, (1, 0)):
        while m and all(r[0] == 0 for r in m) and len(m[0]) > 1: m = [r[1:] for r in m]; x += 1
        while m and all(r[-1] == 0 for r in m) and len(m[0]) > 1: m = [r[:-1] for r in m]
        e.append((store(m, smooth), x, y, len(m[0]), len(m)))
    table.append(e); levels.append({v for r in pair[0][0] for v in r}); return len(table) - 1

# ---- the smooth shapes ----
def soft_letter(font, ch, px, w, base, circle):
    """in its place by Inter's own side bearings, to the nearest whole pixel; in a circle as drawn below"""
    a = font.get(ch + '/circle', font[ch]) if circle else font[ch]; base -= circle and a.below > 0 and ch != 'Q'; adv, c = G['8', ch]; k = px / 2048; q = [v for s in c for t in s for v in t[1::2]]; return a.m, rnd((w - adv * k + (min(q) + max(q)) * k - a.w) / 2) + a.move, base - a.top
def soft_word(font, text, gap):
    """letters of one height side by side"""
    return [sum(([0] * gap * (i > 0) + font[c].m[y] for i, c in enumerate(text)), []) for y in range(font[text[0]].h)]
def soft_middle(m, w):
    """as middle below"""
    d = w - len(m[0]); n = sum(v for r in m for v in r); mass = sum(v * (i + .5) for r in m for i, v in enumerate(r)) / n; return d // 2 if d % 2 == 0 or mass + d // 2 >= w / 2 else d // 2 + 1

# ---- the one-bit shapes ----
def ink(rows): return [[15 if c == '#' else 0 for c in r] for r in rows]
def word(font, text, gap):
    """letters of one height side by side"""
    return [('.' * gap).join(r) for r in zip(*(font[c].rows for c in text))]
def middle(rows, w):
    """where it stands in a width w: in the middle; if half a pixel is left over, to the side that brings its weight nearer to the middle"""
    d = w - len(rows[0]); n = [i for r in rows for i, c in enumerate(r) if c == '#']; mass = sum(n) / len(n) + .5
    return d // 2 if d % 2 == 0 or mass + d // 2 >= w / 2 else d // 2 + 1
def drawn(font, name, w, base, circle):
    """in a circle some letters have a shape of their own, NAME/circle, and those that go below the line stand a row higher"""
    a = font.get(name + '/circle', font[name]) if circle else font[name]; base -= circle and a.below > 0; return ink(a.rows), middle(a.rows, w) + a.move, base - a.top
def onto(m, cx, cy):
    """with its middle at cx, cy"""
    x, y = cx - len(m[0]) / 2, cy - len(m) / 2; assert x % 1 == y % 1 == 0; return m, int(x), int(y)

def disc_corner(r):
    """the upper left corner of a box with its corners rounded: how much of each pixel is inside"""
    n = max(1, math.ceil(r - .05)); S = 16; m = []
    for y in range(n):
        q = []
        for x in range(n):
            a = 0
            for i in range(S * S):
                u, v = x + (i % S + .5) / S, y + (i // S + .5) / S; a += u >= r or v >= r or (r - u) ** 2 + (r - v) ** 2 <= r * r
            q.append(15 * (a / S / S >= .5))
        m.append(q)
    while len(m) > 1 and all(v == 15 for v in m[-1]) and all(r[-1] == 15 for r in m): m = [r[:-1] for r in m[:-1]]
    return m

U = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
sizes = []
for name, pitch, rw, rh, vcap, lcap, ccap, rvcap, held, rise, ring in MODES:
    k = pitch / UNIT; sq = pitch - 1; z = {'name': name, 'pitch': pitch, 'sq': sq, 'rw': rw, 'rh': rh, 'held': held, 'rise': rise, 'ring': ring}
    marks, soft = (f.load('marks%d.txt' % int(name.split('x')[0])) for f in (bits, grays))
    def letters(px, w, base, chars, circle=False):
        cap = rnd(px * 1490 / 2048); first = len(table); font, sm = (f.load('letters%d.txt' % cap) for f in (bits, grays))
        for ch in chars: put((soft_letter(sm, ch, px, w, base, circle), drawn(font, ch, w, base, circle)))
        return first
    # the letters are centred above a foot of 3 pixels, as main.css has it; the baseline is .364 em below the middle
    px = PX; z['let'] = letters(px, sq, BASE, U + U.lower())
    # in a circle or on a disc they are .78 as large. The circle is moved up or down by half a pixel, and its width made whole, so that its four sides are sharp
    sp = .78 * px; cx = sq / 2; cy = min(((sq - 3) / 2 + d for d in (-.5, .5)), key=lambda v: abs(rnd(v + rnd(sp * 1490 / 2048) / 2) - (sq - 3) / 2 - .364 * sp)); z['slet'] = letters(sp, sq, rnd(cy + rnd(sp * 1490 / 2048) / 2), U + U.lower(), True)
    z['circle'] = len(table)
    for w in range(1, LINES + 1): put((onto(soft['circle%d' % w].m, cx, cy), onto(ink(marks['circle%d' % w].rows), cx, cy)))
    z['disc'] = put((onto(soft['disc'].m, cx, cy), onto(ink(marks['disc'].rows), cx, cy)))
    z['cstroke'] = max(1, rnd(sp * .075))
    rx = .61 * rh; z['rlet'] = letters(rx, rw, rnd((rh - 3) / 2 + .364 * rx) - 1, U + '?')      # a row higher than the rule, so that Z and X stand free of their numbers
    def values(cap, w, h, right, foot, margin, below):
        """right: free columns right of a smooth number; margin: free columns right of a one-bit number, more than the ring of a held tile takes; below: its rows under the letters' baseline"""
        first = len(table); font, sm = (f.load('values%d.txt' % cap) for f in (bits, grays))
        for v in range(11): a = font[str(v)]; b = sm[str(v)]; put(((b.m, w - right - b.w, h - foot - b.h), (ink(a.rows), w - margin - a.w, max(h - foot - a.h, below))))
        return first
    z['val'] = values(vcap, sq, sq, rnd(2.6 * k), FOOT, 1, BASE); z['rval'] = values(rvcap, rw, rh, rnd(.083 * rh), rnd(.121 * rh), rnd(.083 * rh), rnd((rh - 3) / 2 + .364 * rx) + 1)
    z['lab'] = len(table); font, sm = (f.load('labels%d.txt' % lcap) for f in (bits, grays)); y = rnd((sq - lcap) / 2)
    for t in ('DL', 'TL', 'DW', 'TW'): a, b = word(font, t, 2 if lcap > 8 else 1), soft_word(sm, t, 1); put(((b, soft_middle(b, sq), y), (ink(a), middle(a, sq), y)))
    z['star'] = put([(m, (sq - len(m[0])) // 2, (sq - len(m)) // 2) for m in (soft['star'].m, ink(marks['star'].rows))])
    z['crd'] = len(table); font, sm = (f.load('coords%d.txt' % ccap) for f in (bits, grays)); y = -rnd(5.63 * k) - ccap
    for i in range(15): a, b = font[U[i]].rows, sm[U[i]].m; put(((b, soft_middle(b, sq), y), (ink(a), middle(a, sq), y)))
    y = rnd((sq - ccap) / 2)
    for i in range(15): a, b = word(font, str(i + 1), 2), soft_word(sm, str(i + 1), 2); put(((b, -rnd(4 * k) - len(b[0]), y), (ink(a), -rnd(4 * k) - len(a[0]), y)))
    z['arrow'] = put([(m, (sq - len(m[0])) // 2, (sq - len(m)) // 2) for m in (soft['arrow'].m, ink(marks['arrow'].rows))])
    z['inset'], z['stroke'] = rnd(.09 * sq), max(1, rnd(.08 * px)); z['px'] = px
    R = {'csq': 3 * k, 'ctile': 4 * k, 'csqin': max(.6, 3 * k - 2), 'cin': max(1, 4 * k - 2), 'crack': 5 * rh / 44, 'crackin': 5 * rh / 44 - 2, 'cheld': 5 * rh / 44 + held}; z['radius'] = R['ctile'], R['crack']
    def corner(a, b): levels.append({v for q in a for v in q}); table.append([(store(a, 1), 0, 0, len(a), len(a)), (store(b, 0), 0, 0, len(b), len(b))]); return len(table) - 1
    NAMES = {'csq': 'square', 'ctile': 'tile', 'csqin': 'inner', 'cin': 'tileinner', 'crack': 'rack', 'crackin': 'rackinner', 'cheld': 'held'}
    for n, r in R.items(): z[n] = corner(soft['corner/' + NAMES[n]].m, disc_corner(r))
    z['cframe'] = len(table)                # the corners of a blank's square, for each thickness
    for w in range(1, LINES + 1): corner(soft['frame%d' % w].m, ink(marks['frame%d' % w].rows))
    z['foot'] = [rnd(3 * k), rnd(3 * rh / 44)]
    sizes.append(z)

# ---- colors: the theme's, dark and light ----
def rgb(s): return tuple(int(s[i:i + 2], 16) for i in (1, 3, 5))
def mix(a, b, t): return tuple(x * t + y * (1 - t) for x, y in zip(a, b))
def both(d, l=None): return rgb(d), rgb(l or d)
BLACK, WHITE = (0, 0, 0), (255, 255, 255)
C = {'ground': both('#1c1f26', '#ffffff'), 'muted': both('#a3a9b7', '#5b6270'), 'accent': both('#4f8fea', '#1f5fbf'),
     'sq0': both('#262a34', '#e3e6ec'), 'sq1': both('#213e4b', '#d5e8ef'), 'sq2': both('#22344f', '#d9e4f5'), 'sq3': both('#43283b', '#f2dbe5'), 'sq4': both('#4a2a2f', '#f6d9d9'),   # the engine's order: none, DL, TL, DW, TW
     'lab1': both('#8ad0ea', '#1f5368'), 'lab2': both('#93bbf5', '#1f4a88'), 'lab3': both('#f0a6c6', '#7a2e4c'), 'lab4': both('#ff9e9e', '#8f2424'),
     'face0': both('#efe3c8'), 'face1': both('#f5c96a'), 'ink': both('#14110c'), 'value': both('#4d3f24'), 'mark': both('#b41a1a')}
C['face2'], C['face3'] = [both('#%02x%02x%02x' % tuple(int(v + .5) for v in mix(rgb(o), WHITE, .4))) for o in ('#5b9bd5', '#3fa96b')]      # tiles being placed: each player's tint
C['face5'], C['face6'] = [tuple(mix(C[f][t], C['mark'][t], .74) for t in (0, 1)) for f in ('face0', 'face1')]       # Tinted tile: MAGPIEdx tints none that is being placed
FADED = 4                                    # a tile dragged where it cannot go: half gone
FACES = 7; INKS = range(7); VALUES = range(4); MARKS = range(5); DISCS = range(4)
def solid(n): return lambda th: C[n][th]
def over(under, top, a): return lambda th: mix(top(th) if callable(top) else top, under(th), a)
def faded(c, f): return over(c, solid('ground'), .5) if f == FADED else c

# the sheen of a raised tile: white, .32 at the top to nothing at 55% of the height, then black to .05 at the foot; here in bands, each of one color
BANDS = 10; WHITES = 8
def band_alpha(b): return .32 * (1 - (b + .5) / WHITES) if b < WHITES else -(b - WHITES + .5) * .025
def sheen(t): return .32 * (1 - t / .55) if t < .55 else -.05 * (t - .55) / .45
def bands(h, smooth): return [min(range(BANDS) if smooth else (1, 4, 8), key=lambda b: abs(band_alpha(b) - sheen((y + .5) / h))) for y in range(h)]
def plain_face(f): return solid('face0' if f == FADED else 'face%d' % f)
def lit(f, b):
    """the face with the sheen of band b, None for a flat tile; not yet faded"""
    if b is None: return plain_face(f)
    a = band_alpha(b); return over(plain_face(f), WHITE if a > 0 else BLACK, abs(a))
SHADE = .45                                  # the shadow under a raised tile, 1 lower and blurred by 2, in 15 steps
GAUSS = [(i, j, math.exp(-(i * i + j * j) / 8)) for i in range(-6, 7) for j in range(-6, 7)]; GAUSS = [(i, j, g / sum(q[2] for q in GAUSS)) for i, j, g in GAUSS]     # half pixels, deviation 1
def phi(v): return .5 + .5 * math.erf(v / 2 ** .5)

def dac(c, memo={}):
    """to 6 bits: of the 8 neighbors, the one that looks nearest, hue first (each channel rounded by itself turned pale blue to violet)"""
    if c not in memo: t = lab([v * 63 / 255 for v in c]); memo[c] = min(((min(63, int(c[0] * 63 / 255) + (i & 1)), min(63, int(c[1] * 63 / 255) + (i >> 1 & 1)), min(63, int(c[2] * 63 / 255) + (i >> 2))) for i in range(8)), key=lambda q: sum((n * (a - b)) ** 2 for n, a, b in zip((1, 2, 2), lab(q), t)))
    return memo[c]
def lab(c):
    l = [(lambda v: v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4)(v / 63) for v in c]
    a = [sum(p * q for p, q in zip(r, l)) ** (1 / 3) for r in ((.4122214708, .5363325363, .0514459929), (.2119034982, .6806995451, .1073969566), (.0883024619, .2817188376, .6299787005))]
    return tuple(100 * sum(p * q for p, q in zip(r, a)) for r in ((.2104542553, .793617785, -.0040720468), (1.9779984951, -2.428592205, .4505937099), (.0259040371, .7827717662, -.808675766)))
TH = 0                                       # the theme being made: a palette, ramps and faces for each. One table for both had to serve pairs of colors, and left tinted edges
def color(c): return dac(tuple(round(x, 3) for x in c(TH)))
HUE = 1.6                                    # a wrong tint on the edge of a letter shows more than a wrong depth
def seen_as(p, memo={}):
    if p not in memo: memo[p] = tuple(v * HUE if i else v for i, v in enumerate(lab(p)))
    return memo[p]
dist = math.dist
def of(name, n=1): return {v for z in sizes for i in range(n) for v in levels[z[name] + i]} | {0, 15}
KINDS = 'GSQ GFACE GACC GMUTED LABEL SQACC ACCSQ ACCFACE INK VALUE MARK DISC DISCMARK SHADE'.split()

def style(raised):
    """every color a style needs, the ramps and the raised faces, then the palette that serves them"""
    B = range(BANDS) if raised else [None]; want = {}; ramps = []; at = {}
    def need(c, w): p = color(c); want[p] = max(want.get(p, 0), w); return p
    def ramp(a, b, use, w, w0=0, w15=0): ramps.append([need(over(a, b, i / 15), max(w, w0 * (i == 0), w15 * (i == 15))) if i in use else color(over(a, b, i / 15)) for i in range(16)])
    def begin(k): at[k] = len(ramps)
    ground, accent = solid('ground'), solid('accent'); face = lambda f, b: faded(lit(f, b), f); weight = [6, 6, 5, 4, 3, 3, 3]; NB = len(B)
    mid = 6 if raised else None               # corners against a ring take the middle of the sheen
    begin('GSQ'); [ramp(ground, solid('sq%d' % i), of('csq'), .6) for i in range(5)]
    begin('GFACE'); [ramp(ground, face(f, mid), of('ctile') | of('crack'), .6) for f in range(FACES)]
    begin('GACC'); ramp(ground, accent, of('csq') | of('cheld') | of('ctile'), .7)
    begin('GMUTED'); ramp(ground, solid('muted'), of('crd', 30), .9)
    begin('LABEL'); [ramp(solid('sq%d' % i), solid('lab%d' % i if i else 'muted'), of('lab', 5), 1) for i in range(5)]
    begin('SQACC'); [ramp(solid('sq%d' % i), accent, of('arrow'), .7) for i in range(5)]
    begin('ACCSQ'); [ramp(accent, solid('sq%d' % i), of('csqin'), .4) for i in range(5)]
    begin('ACCFACE'); [ramp(accent, face(f, mid), of('cin') | of('crack') | of('crackin'), .4) for f in range(FACES)]
    ink = lambda n, f: faded(solid(n), f)
    begin('INK'); [ramp(face(f, b), ink('ink', f), of('let', 52), [1.2, 1.1, .9, .9, .5, .7, .7][f], weight[f]) for f in INKS for b in B]
    begin('VALUE'); [ramp(face(f, b), ink('value', f), of('val', 11) | of('rval', 11), .7) for f in VALUES for b in B]
    begin('MARK'); [ramp(face(f, b), ink('mark', f), of('cframe', LINES) | of('circle', LINES) | of('let', 52), [.8, .7, .5, .5, .4][f]) for f in MARKS for b in B]
    disc = lambda f, b: over(lit(f, b), solid('mark'), .22)
    begin('DISC'); [ramp(face(f, b), disc(f, b), of('disc'), .6, 0, [1.8, 1.6, 1.3, 1.3][f]) for f in DISCS for b in B]
    begin('DISCMARK'); [ramp(disc(f, b), solid('mark'), of('slet', 52), .6) for f in DISCS for b in B]
    begin('SHADE'); [ramp(ground, over(ground, BLACK, SHADE), set(range(12)) if raised else {0}, 1)]
    # what lies under the soft shadow of a dragged tile
    for n in ['ground'] + ['sq%d' % i for i in range(5)] + ['face0', 'face1']:
        for i in range(1, 9): need(over(solid(n), BLACK, i / 32), 3 if n == 'ground' else 1.6 if n == 'sq0' else .5)
    # raised faces: for each size, the board's tile then the rack's, each face, smooth then in one bit: h rows of the n pixels at the left (the right is the same) and the color between
    faces = []
    if raised:
        for z in sizes:
            z['face'] = []; z['n'] = []; z['band'] = []
            for r, (h, w, rad, foot, fs) in enumerate(((z['sq'], z['sq'], z['radius'][0], z['foot'][0], range(FACES)), (z['rh'], z['rw'], z['radius'][1], z['foot'][1], range(FADED + 1)))):
                n = max(1, math.ceil(rad - .05)); z['face'].append(len(faces)); z['n'].append(n); z['band'].append(None); S = 8
                def within(x, y):
                    if y < 0 or y >= h: return False
                    v = min(y, h - y); return x >= rad or v >= rad or (rad - x) ** 2 + (rad - v) ** 2 <= rad * rad
                for f in fs:
                    for smooth in (1, 0):
                        bd_ = bands(h, smooth)
                        for y in range(h):
                            for x in range(n + 1):
                                c = lit(f, bd_[y]); edge = feet = ins = 0
                                for i in range(S * S):
                                    u, v = x + (i % S + .5) / S, y + (i // S + .5) / S
                                    if within(u, v): ins += 1; edge += not within(u, v - 1); feet += not within(u, v + foot)
                                sh = SHADE * sum(g * within(x + .5 + i / 2, y - .5 + j / 2) for i, j, g in GAUSS) if ins < S * S else 0; under = over(ground, BLACK, sh)
                                if smooth: full = over(over(c, WHITE, .6 * edge / max(1, ins)), BLACK, .22 * feet / max(1, ins)); col = over(under, faded(full, f), ins / S / S)
                                elif ins * 2 < S * S: col = under
                                else: col = faded(over(c, WHITE, .6) if edge * 2 > ins else over(c, BLACK, .22) if feet * 2 > ins else c, f)
                                faces.append(need(col, weight[f] * .6 if x == n else .5))
    base = []
    for n in ('ground', 'muted', 'accent') + tuple(k for k in C if k[:2] == 'sq' or k[:3] == 'lab') + ('ink', 'value', 'mark'):      # these at the same places in both styles
        p = color(solid(n))
        if p not in base: base.append(p)
    for f in (0, 1, 2, 3, 5, 6):
        p = color(solid('face%d' % f))
        if p not in base: base.append(p); want[p] = 6
    return want, ramps, at, faces, base
def palette(want, base):
    pts = list(want); L = {p: seen_as(p) for p in pts}; pal = list(base); PL = [seen_as(p) for p in pal]
    near = {p: min(dist(L[p], q) for q in PL) * want[p] for p in pts}
    while len(pal) < COUNT:                      # the worst served color becomes an entry ...
        p = max(pts, key=lambda p: near[p])
        if near[p] == 0: break
        pal.append(p); PL.append(L[p])
        for q in pts: near[q] = min(near[q], dist(L[q], L[p]) * want[q])
    best = None
    for k in range(12):                         # ... then each entry moves to the middle of those it serves
        grp = [[] for _ in pal]; worst = 0
        for p in pts:
            i = min(range(len(pal)), key=lambda i: dist(L[p], PL[i])); d = dist(L[p], PL[i]) * want[p]; grp[i].append(p); worst += d * d + d ** 4 / 400
        # many small errors count, large ones more
        if best is None or worst < best[0]: best = worst, list(pal)
        for i in range(len(base), len(pal)):
            if grp[i]: s = sum(want[p] ** 2 for p in grp[i]); pal[i] = tuple(rnd(sum(p[c] * want[p] ** 2 for p in grp[i]) / s) for c in range(3)); PL[i] = seen_as(pal[i])
    pal = best[1]; pal += [pal[-1]] * (COUNT - len(pal)); return pal
def finder(pal):
    PL = [seen_as(p) for p in pal]; memo = {}
    def find(p):
        if p not in memo: l = seen_as(p); memo[p] = min(range(len(pal)), key=lambda i: dist(l, PL[i]))
        return memo[p]
    return find
def report(name, want, pal):
    f = finder(pal); e = [(dist(seen_as(p), seen_as(pal[f(p)])), want[p]) for p in want]; big = [d for d, w in e if w >= 2]
    print('%s: %d colors in %d entries, off by %.2f on average, %.2f at worst; the %d of large areas %.2f, %.2f (Oklab x 100, tint x 1.6)' % (name, len(want), len(set(pal)), sum(d for d, w in e) / len(e), max(d for d, w in e), len(big), sum(big) / max(1, len(big)), max(big or [0])))
pals, ramps, faces = [], [], []
for TH in (0, 1):
    st = [style(0), style(1)]; want = dict(st[0][0])
    for p, v in st[1][0].items(): want[p] = max(want.get(p, 0), v)
    pal = palette(want, st[0][4]); [report(('dark ', 'light ')[TH] + n, s[0], pal) for n, s in zip(('flat', 'raised'), st)]; find = finder(pal)
    if '--apart' in sys.argv: [report('with a palette of its own, ' + n, s[0], palette(s[0], s[4])) for n, s in zip(('flat', 'raised'), st)]     # what would be gained by loading one for each style
    pals.append(pal); ramps.append([[FIRST + find(c) for c in r] for s in st for r in s[1]]); offs = [[s[2][k] + o for k in KINDS] for s, o in zip(st, (0, len(st[0][1])))]
    faces.append([FIRST + find(c) for c in st[1][3]])
if '--apart' in sys.argv: sys.exit()
# for each size, board and rack, smooth and in one bit: the band of each row; and the profiles of the shadows
rows = []
for z in sizes:
    z['band'] = []
    for h in (z['sq'], z['rh']):
        z['band'].append(len(rows)); rows += bands(h, 1) + bands(h, 0)
    k = z['pitch'] / UNIT; sg = 8 * k; z['soft'] = rnd(2 * sg); z['drop'] = rnd(6 * k); z['softat'] = len(rows); rows += [rnd(255 * phi((e + .5) / sg)) for e in range(-z['soft'], z['soft'])]

# ---- out ----
def nums(v, n=40): v = list(map(str, v)); return ',\n'.join(','.join(v[i:i + n]) for i in range(0, len(v), n))
def field(v): return '{%s}' % ', '.join(map(str, v)) if isinstance(v, list) else '%d' % v
FIELDS = 'pitch sq rw rh ring held rise inset stroke cstroke let slet val lab star crd arrow rlet rval circle disc csq ctile csqin cin crack crackin cheld cframe foot n face band soft drop softat'.split()
sz = '\n'.join(' {%s},' % ', '.join(['"%s"' % z['name']] + [field(z[n]) for n in FIELDS]) for z in sizes)
arg = [a for a in sys.argv[1:] if a[0] != '-']; out = open(arg[0] if arg else HERE + '/../dxdata.c', 'w')
def pal_c(ps): return '{\n%s}' % ',\n'.join('{%s}' % nums(v for q in p for v in q) for p in ps)
out.write('''/* Made by tools/mkdx.py: do not edit. The letters and figures are made from Inter, Copyright 2016 The Inter Project Authors, SIL Open Font License 1.1: see Inter-LICENSE.txt. */
#include "dxtiles.h"
#include "dxdata.h"
const DxSize dx_size[1] = {
%s
};
/* each shape smooth, then in one bit: where its bits are, where it goes from the corner of its square, width, height */
const DxShape dx_shape[%d][2] = {
%s
};
/* flat, raised: where each kind of ramp begins */
const unsigned short dx_kind[2][%d] = {
%s
};
/* dark, light, as all that follows but dx_rows and dx_bits */
const unsigned char dx_ramp[2][%d][16] = {
%s
};
const unsigned char dx_dac[2][%d] = %s;
const unsigned char dx_face[2][%d] = {
%s
};
const unsigned char dx_rows[%d] = {
%s
};
const unsigned char dx_bits[%d] = {
%s
};
''' % (sz, len(table), ',\n'.join('{' + ','.join('{%d,%d,%d,%d,%d}' % s for s in e) + '}' for e in table), len(KINDS), ',\n'.join('{' + ','.join(map(str, o)) + '}' for o in offs), len(ramps[0]), ',\n'.join('{\n' + ',\n'.join('{' + ','.join(map(str, r)) + '}' for r in t) + '}' for t in ramps), COUNT * 3, pal_c(pals), len(faces[0]), ',\n'.join('{%s}' % nums(t, 60) for t in faces), len(rows), nums(rows, 60), len(blob), nums(blob, 60)))
out.close()
assert len(blob) < 65536 and len(faces[0]) < 32768
open(os.path.dirname(os.path.abspath(out.name)) + '/dxdata.h', 'w').write('''/* Made by tools/mkdx.py: do not edit. */
#ifndef DXDATA_H
#define DXDATA_H
typedef struct { unsigned short at; signed char x, y; unsigned char w, h; } DxShape;
extern const DxShape dx_shape[%d][2];
extern const unsigned short dx_kind[2][%d];
extern const unsigned char dx_ramp[2][%d][16], dx_dac[2][%d], dx_face[2][%d], dx_rows[], dx_bits[];
#define BANDS %d
/* kinds of ramp, outside to inside; INK to DISCMARK have BANDS of them for each face of a raised tile */
enum { %s };
#endif
''' % (len(table), len(KINDS), len(ramps[0]), COUNT * 3, len(faces[0]), BANDS, ', '.join('R_' + k for k in KINDS)))
print('bits %d, shapes %d, ramps 2 x %d, raised faces 2 x %d, rows %d: %d bytes in all' % (len(blob), len(table), len(ramps[0]), len(faces[0]), len(rows), len(blob) + len(table) * 12 + 2 * len(ramps[0]) * 16 + 2 * len(faces[0]) + len(rows) + 2 * 3 * COUNT + 4 * len(KINDS)))
for z in sizes: print({k: z[k] for k in ('name', 'inset', 'stroke', 'cstroke', 'foot', 'n', 'soft', 'drop', 'radius')})
