# mkgfx.py OUT.c1c2 OUT.h: every picture the sprites show, drawn here from the other ports' fonts (screen/fonts.c, common/rackfont.c). Two boards: 0 squares of 13 pixels and a large rack under it, 1 squares of 14 and the rack in the panel.
# Text: a tile for every three capitals, for every three figures, and for any two characters, as they stand in their cells; for any two characters each as wide as it is, in the usual, the thin and the small letters; for two bold ones
import sys, re, zlib, struct
FS = open('screen/fonts.c').read()
def font(n):            # {char: rows of bits, the highest of 16 on the left}
    i = FS.index('const Font VDATA %s = {' % n); j = FS.index('{', i); a = FS[j + 1:FS.index('}', j)].split(','); w, h, st, f, k, sz = [int(x) for x in a[:6]]
    i = FS.index(a[7].strip() + '['); i = FS.index('{', i); v = [int(x) for x in FS[i + 1:FS.index('}', i)].split(',') if x.strip()]; assert len(v) == k * sz, n
    return {f + g: [v[g * sz + r * st] << 8 | (v[g * sz + r * st + 1] if st > 1 else 0) for r in range(h)] for g in range(k)}
TEXT, BOLD, THIN, PAIR, TILE, PTS, CRD, WIDE = (font(n) for n in ('f_text320', 'f_bold320', 'f_thin320', 'f_pair320', 'f_tile320', 'f_pts320', 'f_crd320', 'f_wide320'))
SMALL = {65 + i // 5: [x << 8 for x in v[i:i + 5]] for v in ([96, 144, 240, 144, 144, 224, 144, 224, 144, 224, 112, 128, 128, 128, 112, 224, 144, 144, 144, 224, 240, 128, 224, 128, 240, 240, 128, 224, 128, 128, 112, 128, 176, 144, 112, 144, 144, 240, 144, 144, 224, 64, 64, 64, 224, 48, 16, 16, 144, 96, 144, 160, 192, 160, 144, 128, 128, 128, 128, 240, 136, 216, 168, 136, 136, 144, 208, 176, 144, 144, 96, 144, 144, 144, 96, 224, 144, 224, 128, 128, 96, 144, 144, 160, 80, 224, 144, 224, 160, 144, 112, 128, 96, 16, 224, 224, 64, 64, 64, 64, 144, 144, 144, 144, 96, 160, 160, 160, 160, 64, 136, 136, 168, 216, 136, 144, 144, 96, 144, 144, 160, 160, 64, 64, 64, 240, 16, 96, 128, 240],) for i in range(0, 130, 5)}       # capitals five high, four wide where the thin ones are three: N, H, M, U and W are told apart (magpie-jaguar/shared/panel.c)
s = open('common/rackfont.c').read(); v = [int(x) for x in re.findall(r'\d+', s[s.index('{') + 1:s.index('}')])]; RACK = {64 + g: [v[g * 28 + r] << 8 | v[g * 28 + 14 + r] for r in range(14)] for g in range(27)}
THIN[48] = THIN[79]                     # the thin 0 has a bar across it and reads as an 8
def own(c, *rows): TILE[90 + ord(c) - 96] = [int(r.ljust(16, '.').replace('#', '1').replace('.', '0'), 2) for r in rows]
own('x', '', '', '.#...#', '..#.#.', '...#..', '..#.#.', '.#...#', '')          # two small letters whose diagonals were not drawn
own('z', '', '', '.#####', '....#.', '...#..', '..#...', '.#####', '')
for d in (TEXT, THIN):
    for c in range(91, 97): d[c] = PAIR[c]
def ink(rows):
    m = 0
    for r in rows: m |= r
    x = [i for i in range(16) if m >> (15 - i) & 1]; return (x[0], x[-1] + 1) if x else (0, 0)
def trim(rows): a = ink(rows)[0]; return [r << a & 0xFFFF for r in rows], ink(rows)[1] - a
tiles = []; H = []
class Pic:
    def __init__(s, w, h): s.w, s.h, s.p = w, h, [[0] * w for _ in range(h)]
    def fill(s, x, y, w, h, c):
        for j in range(max(y, 0), min(y + h, s.h)):
            for i in range(max(x, 0), min(x + w, s.w)): s.p[j][i] = c
    def bits(s, x, y, rows, c):
        for j, r in enumerate(rows):
            for i in range(16):
                if r >> (15 - i) & 1: assert 0 <= x + i < s.w and 0 <= y + j < s.h, (x + i, y + j); s.p[y + j][x + i] = c
def enc(p, tx, ty):         # 128 bytes, C1 and C2 bytes in turn: the right half, then the left; a line is planes 0, 2, 1, 3
    o = bytearray()
    for half in (8, 0):
        for y in range(16):
            r = p.p[ty + y][tx + half:tx + half + 8]; b = [0] * 4
            for i, c in enumerate(r):
                for k in range(4): b[k] |= (c >> k & 1) << i
            o += bytes((b[0], b[2], b[1], b[3]))
    return bytes(o)
def add(p):                 # row by row; the number of its first tile
    a = len(tiles)
    for ty in range(0, p.h, 16):
        for tx in range(0, p.w, 16): tiles.append(enc(p, tx, ty))
    return a
def d(n, v): H.append('#define %s %d' % (n, v))
add(Pic(16, 16)); d('TB_FILL', len(tiles))
for h in range(1, 17):
    for w in range(1, 17): p = Pic(16, 16); p.fill(0, 0, w, h, 1); add(p)
# ---- text in cells: 5 pixels, a letter as wide as that 6, a point 3, 10 to 15 8 (panel.c, put)
def adv(c): return 8 if 91 <= c < 97 else 5 + (ink(TEXT[c])[1] >= 5) - 2 * (c == 46)
def cells(l, f=TEXT, a=adv):
    p = Pic(24, 16); x = 0
    for c in l: p.bits(x, 0, f[c], 1); x += a(c)
    if any(p.p[y][i] for y in range(16) for i in range(16, 24)): return Pic(16, 16)     # too wide: neo.c takes two
    q = Pic(16, 16); q.p = [r[:16] for r in p.p]; return q
d('TB_ABC', len(tiles)); U = [32] + list(range(65, 91))
for a in U:
    for b in U:
        for c in U: add(cells((a, b, c)))
d('TB_NUM', len(tiles)); N = [ord(c) for c in ' 0123456789.-+%:']
for a in N:
    for b in N:
        for c in N: add(cells((a, b, c)))
AL = [ord(c) for c in " !%'()+,-./0123456789:?"] + list(range(65, 97)) + list(range(97, 123)); NA = len(AL); d('NAL', NA); d('TB_PAIR', len(tiles))
for a in AL:
    for b in AL: add(cells((a, b)))
# ---- text closed up: each letter as wide as it is, a pixel between
CL = [dict(TEXT), dict(THIN), dict(THIN)]; CL[2].update(SMALL)
for k in range(3):
    d('TB_P%d' % (k + 1), len(tiles)); g = [trim(CL[k][c]) if c != 32 else ([], 0) for c in AL]
    for a in g:
        for b in g: p = Pic(20, 16); p.bits(0, 0, a[0], 1); p.bits(a[1] + 1, 0, b[0], 1); assert not any(r[16] for r in p.p) or 1; q = Pic(16, 16); q.p = [r[:16] for r in p.p]; add(q)
# exch before the tiles of an exchange, as narrow as a coordinate: ex and ch, for the usual lines and for the small ones
d('TB_EXCH', len(tiles))
for q in (('', '', '.#..#.#', '#.#.#.#', '###..#', '#...#.#', '.##.#.#'), ('...#', '...#', '##.##', '#..#.#', '#..#.#', '#..#.#', '##.#.#'), ('', '.#..#.#', '#.#..#', '##...#', '.##.#.#'), ('...#', '##.##', '#..#.#', '#..#.#', '##.#.#')):
    p = Pic(16, 16); p.bits(0, 0, [int(r.ljust(16, '.').replace('#', '1').replace('.', '0'), 2) for r in q], 1); add(p)
C1 = list(range(65, 91)); badv = lambda c: max(5, ink(BOLD[c])[1] + 1) if c != 32 else 0
BOLD[32] = [0]; d('TB_B0', len(tiles))
for a in C1:
    for b in [32] + C1: add(cells((a, b), BOLD, badv))
d('TB_B1', len(tiles))
for a in C1:
    for b in [32] + C1: add(cells((a, b), {c: trim(BOLD[c])[0] for c in BOLD}, lambda c: ink(BOLD[c])[1] - ink(BOLD[c])[0] + 1 if c != 32 else 0))
# ---- the buttons as they are on a home console's pad: red, yellow, green, blue; START and the pad's two directions on a grey key. 1 to 5 the plates, 6 a light sign, 7 a dark one
ROUND = [0x3E00, 0x7F00, 0xFF80, 0xFF80, 0xFF80, 0xFF80, 0xFF80, 0x7F00, 0x3E00]; KEY = [0x7F00] + [0xFF80] * 7 + [0x7F00]
SIGN = [(1, 6, [0x0800, 0x1400, 0x1C00, 0x1400, 0x1400]), (2, 7, [0x1800, 0x1400, 0x1800, 0x1400, 0x1800]), (3, 6, [0x0C00, 0x1000, 0x1000, 0x1000, 0x0C00]), (4, 6, [0x1800, 0x1400, 0x1400, 0x1400, 0x1800]), (5, 6, [0, 0x2200, 0x6300, 0x2200, 0]), (5, 6, [0x0800, 0x1C00, 0, 0x1C00, 0x0800])]
d('TB_SIGN', len(tiles))
for pl, ink_, r in SIGN: p = Pic(16, 16); p.bits(0, 0, KEY if pl == 5 else ROUND, pl); p.bits(0, 2, r, ink_); add(p)
# ---- the heat's scale, 11 colors from cool to hot, 12 to 96 wide and 4 high, six tiles each
d('TB_SCALE', len(tiles))
for w in range(12, 97):
    p = Pic(96, 16)
    for i in range(11): p.fill(w * i // 11, 0, w * (i + 1) // 11 - w * i // 11, 4, i + 1)
    add(p)
# ---- the board's letters for a tile of 13: those of 6 x 8 drawn one wider and one higher, without a stroke getting thicker
def grow(rows):
    a, b = ink(rows); w = b; g = [[r >> (15 - i) & 1 for i in range(w)] for r in rows]
    cost = lambda g, i: sum(g[j][i] for j in range(len(g))) * 10 + abs(i - (len(g[0]) - 1) / 2)
    mid = [j for j in range(len(rows)) if rows[j]]
    if w - a > 3 and not any(sum(r[i] for r in g) > len(mid) // 2 for i in range(a + 1, w - 1)): i = min(range(a + 1, w - 1), key=lambda i: cost(g, i)); g = [r[:i + 1] + r[i:] for r in g]       # not one with a stroke down its middle
    t = [list(c) for c in zip(*g)]; ys = [j for j in range(len(rows)) if rows[j]]; j = min(range(ys[0] + 1, ys[-1]), key=lambda j: cost(t, j)); g = g[:j + 1] + g[j:]; return [sum(b << (15 - i) for i, b in enumerate(r)) for r in g]
pts = [0, 1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10]
UP = {22: [0xA000, 0xA000, 0xA000, 0xA000, 0xA000, 0x4000, 0x4000], 13: [0xA000, 0xE000, 0xE000, 0xA000, 0xA000, 0xA000, 0xA000], 23: [0xA000, 0xA000, 0xA000, 0xA000, 0xE000, 0xE000, 0xA000], 24: [0xA000, 0xA000, 0xA000, 0x4000, 0xA000, 0xA000, 0xA000]}
def digits(p, x, y, n, c):
    if n >= 10: p.fill(x - 2, y, 1, 5, c); n -= 10
    p.bits(x, y, PTS[48 + n], c)
bad = []
def check(p, w, h, what):       # a pixel of the tile's color between a figure and a letter, and between either and the edge
    for y in range(h):
        for x in range(w):
            if p.p[y][x] == 3 and (x in (0, w - 1) or y in (0, h - 1) or any(p.p[y + j][x + i] == 4 and p.p[0][5] == 4 and what.endswith('1') or p.p[y + j][x + i] == 2 for i in (-1, 0, 1) for j in (-1, 0, 1))): bad.append((what, x, y)); return
            if p.p[y][x] == 2 and (x in (0, w - 1) or y in (0, h - 1)): bad.append((what + ' edge', x, y)); return
def face(p, x, y, w, h, edge): p.fill(x, y, w, h, edge); p.fill(x + 1, y + 1, w - 2, h - 2, 1); [p.fill(x + i, y + j, 1, 1, 0) for i in (0, w - 1) for j in (0, h - 1)]
prem = ['4..1...4...1..4', '.3...2...2...3.', '..3...1.1...3..', '1..3...1...3..1', '....3.....3....', '.2...2...2...2.', '..1...1.1...1..', '4..1...3...1..4']
tb = {k: [] for k in ('TILE', 'CUR', 'HEAT', 'RACK', 'BG')}
def label(p, x, y, T, q, c):    # DL TL DW TW; the W of its own
    a, b = ('DL', 'TL', 'DW', 'TW')[q - 1]; f = WIDE if q > 2 and T > 12 else TEXT; w = 9 + (T - 11 if q > 2 else 0) + (q > 2 and T > 12); x += (T - w) // 2; y += (T - 7) // 2; p.bits(x, y, TEXT[ord(a)], c); p.bits(x + 5, y, f[ord(b)], c)
for lay, (SQ, T, BX, BY, PX, PH) in enumerate(((13, 12, 16, 8, 212, 185), (14, 13, 16, 9, 227, 163))):
    # board tiles: 1 the tile, 2 the letter, 3 the points, 4 the edge, 5 the edge of a blank in lower case; the palette says the rest
    tb['TILE'].append(len(tiles))
    for nopts in (0, 1):
        for bl in (0, 1, 2):
            for l in range(1, 27):
                f = TILE[(90 if bl == 2 else 64) + l]
                if bl == 1 and not nopts: f = UP[l] if l in UP and not lay else TILE[64 + l] if lay and ink(TILE[64 + l])[1] <= 5 else TEXT[64 + l]           # the red edge takes a pixel all round, and one of the tile's color must stand inside it: the panel's letters, and four narrower ones; on the larger tile the board's own where they are narrow enough
                f = grow(f) if lay and not (bl == 1 and not nopts and f is TILE[64 + l]) else f; a, b = ink(f); y0 = min(j for j in range(len(f)) if f[j]); y1 = max(j for j in range(len(f)) if f[j]) + 1
                p = Pic(16, 16); face(p, 0, 0, T, T, 5 if bl == 2 else 4); [p.fill(i, j, 1, 1, 7) for i in (0, T - 1) for j in (0, T - 1)]         # the corners in the gaps' color, or the square's own would show there
                x, y = ((T - (b - a)) // 2 - a, (T - (y1 - y0)) // 2 - y0) if nopts else (2, 2) if bl == 1 else (1, 1)
                p.bits(x, y, f, 2)
                if not nopts: digits(p, T - 4 - (bl == 1), T - 6 - (bl == 1), 0 if bl else pts[l], 3)
                check(p, T, T, 'tile %d %s %d' % (lay, chr(64 + l), bl)); add(p)
    # the cursor: on a tile (its edge), and on an empty square with an arrow across and down; 1 the edge, 2 the square
    tb['CUR'].append(len(tiles)); ra, da = [0x0400, 0x0600, 0xFF00, 0xFF80, 0xFF00, 0x0600, 0x0400], [0x1C00, 0x1C00, 0x1C00, 0x1C00, 0xFF80, 0x7F00, 0x3E00, 0x1C00, 0x0800]
    if not lay: ra, da = [0x0800, 0x0C00, 0xFE00, 0xFF00, 0xFE00, 0x0C00, 0x0800], [0x1800, 0x1800, 0x1800, 0xFF00, 0x7E00, 0x3C00, 0x1800]
    for k in range(3):
        p = Pic(16, 16); p.fill(0, 0, T, T, 1); p.fill(1, 1, T - 2, T - 2, 2 if k else 0); r = ra if k == 1 else da
        if k: p.bits((T - ink(r)[1]) // 2, (T - len(r)) // 2 + (k == 1 and not lay), r, 1)
        add(p)
    # a square with heat: 1 its color, 2 the label
    tb['HEAT'].append(len(tiles))
    for q in range(5):
        p = Pic(16, 16); p.fill(0, 0, T, T, 1)
        if q: label(p, 0, 0, T, q, 2)
        add(p)
    # the rack: 0 a gap, 1 to 27 the letters and the blank; plain, and picked: raised, with a line under it. Two columns of two tiles
    RW, RH = (11, 18) if lay else (20, 17); tb['RACK'].append(len(tiles))
    for nopts in (0, 1):
        for up in (0, 1):
            for t in range(28):
                p = Pic(32, 32); y = 0 if up else 2
                if up: p.fill(1, RH + 2, RW - 2, 2, 5)
                if not t: p.fill(0, 2, RW, RH, 6); add(p); continue
                face(p, 0, y, RW, RH, 1)
                if t < 27:
                    f = TILE[64 + t] if lay else RACK[64 + t]; a, b = ink(f); ys = [j for j in range(len(f)) if f[j]]; h = ys[-1] - ys[0] + 1
                    x, o = ((RW - (b - a)) // 2 - a, (RH - h) // 2 - ys[0]) if nopts else ((RW - (b - a)) // 2 - a, 1) if lay else (1, 1); p.bits(x, y + o, f, 2)
                if not nopts: digits(p, RW - 4, y + RH - 6, 0 if t == 27 else pts[t], 3)
                q = Pic(32, 32); q.p = p.p[y:] + [[0] * 32] * y; check(q, RW, RH, 'rack %d %s' % (lay, chr(64 + t))); add(p)
    # the board itself with its coordinates, and the panel: 20 columns of 14 tiles; with the premium squares' letters, and without
    tb['BG'].append(len(tiles))
    for nolab in (0, 1):
        p = Pic(320, 224); p.fill(PX, 0, 320 - PX, PH, 11)
        for i in range(15):
            f = CRD[65 + i]; p.bits(BX + i * SQ + (T - ink(f)[1] + 1) // 2, 2, f, 10); y = BY + i * SQ + (T - 5) // 2; n = i + 1
            if n >= 10: p.fill(BX - 8, y, 1, 5, 10); p.bits(BX - 6, y, PTS[48 + n - 10], 10)
            else: p.bits(BX - 6, y, PTS[48 + n], 10)
        for r in range(15):
            for c in range(15):
                q = prem[14 - r if r > 7 else r][c]; q = 0 if q == '.' else int(q); x, y = BX + c * SQ, BY + r * SQ; p.fill(x, y, T, T, 1 + (0, 4, 3, 2, 1)[q] if q else 1)
                if q and not nolab: label(p, x, y, T, q, (9, 8, 7, 6)[q - 1])
        add(p)
for k, v in tb.items(): H.append('#define TB_%s(m) ((m) ? %d : %d)' % (k, v[1], v[0]))
# ---- palettes, light after dark. A color: 5 bits each, and one more that all three share, upside down. The colors are those of the other ports (magpie-jaguar/jag/video.c)
full = [
 [0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e],
 [0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038]]
heat = [[(0x3a, 0x34, 0x34), (0xd8, 0x92, 0x2c), (0xe0, 0x2a, 0x20)], [(0xee, 0xdc, 0xbc), (0xf0, 0xa0, 0x3c), (0xc4, 0x1c, 0x1c)]]
def hot(light, n): k = n > 6; f = n - 6 if k else n - 1; a, b = heat[light][k], heat[light][k + 1]; r = [(a[i] * (5 - f) + b[i] * f) // 5 for i in range(3)]; return r[0] << 16 | r[1] << 8 | r[2]
def neo(c):             # the nearest; a wrong tint counts more than a wrong brightness: the dark greys are close to one another
    v = [(c >> k & 255) * 63 / 255 for k in (16, 8, 0)]; best = None
    for dark in (0, 1):
        z = [(round((x - 1 + dark) / 2) + i) for x in v for i in (-1, 0, 1)]
        for r in z[0:3]:
            for g in z[3:6]:
                for b in z[6:9]:
                    if min(r, g, b) < 0 or max(r, g, b) > 31: continue
                    e = [2 * q + 1 - dark - x for q, x in zip((r, g, b), v)]; t = sum(x * x for x in e) + 2 * ((e[0] - e[1]) ** 2 + (e[1] - e[2]) ** 2 + (e[0] - e[2]) ** 2)
                    if best is None or t < best[0]: best = (t, dark, r, g, b)
    _, k, r, g, b = best; return k << 15 | (r & 1) << 14 | (g & 1) << 13 | (b & 1) << 12 | (r >> 1) << 8 | (g >> 1) << 4 | b >> 1
P_TILE, P_RACK, P_HEAT, P_CUR, P_TEXT, P_SIGN, P_SCALE, NPAL = 2, 10, 12, 23, 28, 45, 46, 47
for n in ('P_TILE', 'P_RACK', 'P_HEAT', 'P_CUR', 'P_TEXT', 'P_SIGN', 'P_SCALE', 'NPAL'): d(n, globals()[n])
out = []
for light in (0, 1):
    b, t = full[light][:16], full[light][16:]; P = [[0] * 16 for _ in range(NPAL)]
    P[1][1:13] = [b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[15], t[1], t[0]]
    iv, inkc, am, red, blue, gray = b[10], b[11], b[12], b[13], b[14], b[15]
    # by kind, app.h's Q_: a tile, the last play, laid, of a simulation; then for a blank
    for k, (fc, edge) in enumerate(((iv, None), (am, None), (iv, blue), (blue, None))):
        for bl in (0, 1):
            letter = (red if k != 3 else am) if bl else (iv if k == 3 and light else inkc)
            P[P_TILE + k * 2 + bl][1:8] = [fc, letter, letter if k == 3 else red if bl else gray, edge or (letter if bl else fc), edge or fc, 0, b[0]]
    for k, fc in enumerate((iv, am)): P[P_RACK + k][1:7] = [fc, inkc, gray, fc, blue, b[1]]
    for k in range(11): P[P_HEAT + k][1:3] = [hot(light, k + 1), inkc if light and k < 6 else iv]
    for k in range(5): P[P_CUR + k][1:3] = [blue, b[(1, 5, 4, 3, 2)[k]]]
    for c in range(16): P[P_TEXT + c][1] = t[c]
    P[P_TEXT + 16][1] = t[4]
    P[P_SIGN][1:8] = [0xd23232, 0xe8b820, 0x2f9a4a, 0x2f62c8, 0x4a5060, 0xffffff, 0x14110c]
    P[P_SCALE][1:12] = [hot(light, k + 1) for k in range(11)]
    out.append((P, b[0]))
ix = [255] * 128
for i, c in enumerate(AL): ix[c] = i
wid = lambda f: ','.join(str(trim(f[c])[1]) if c in f and c in AL else '0' for c in range(128))
H += ['#ifdef GFX_PALS', 'static const u16 pals[2][NPAL][16] = {' + ','.join('{' + ','.join('{' + ','.join('%d' % neo(c) for c in q) + '}' for q in P) + '}' for P, _ in out) + '};', 'static const u16 backs[2] = {%d,%d};' % tuple(neo(x[1]) for x in out),
      'static const u8 al[128] = {' + ','.join(map(str, ix)) + '};',
      '/* how wide: the ink of a character closed up, by font (usual, thin, small, bold); where it ends in its cell, usual and bold; how far the next cell is */', 'const u8 wids[4][128] = {{%s},{%s},{%s},{%s}};' % (wid(CL[0]), wid(CL[1]), wid(CL[2]), ','.join(str(trim(BOLD[c])[1]) if 65 <= c < 91 else '0' for c in range(128))),
      'const u8 lends[2][128] = {{%s},{%s}};' % (','.join(str(ink(TEXT[c])[1]) if c in AL else '0' for c in range(128)), ','.join(str(ink(BOLD[c])[1]) if 65 <= c < 91 else '0' for c in range(128))),
      'const u8 advs[2][128] = {{%s},{%s}};' % (','.join(str(adv(c)) if c in AL else '5' for c in range(128)), ','.join(str(badv(c)) if 65 <= c < 91 else '5' for c in range(128))), '#endif']
def sheet(f):          # every tile of the board and the rack, 5 times as large, to look at
    k = 5; W_, H_ = 430, 330; rows = [[(20, 22, 27)] * W_ for _ in range(H_)]
    def blit(t, x, y, pal):
        b = tiles[t]
        for q, half in enumerate((8, 0)):
            for j in range(16):
                r = b[(q * 16 + j) * 4:(q * 16 + j) * 4 + 4]
                for i in range(8):
                    c = (r[0] >> i & 1) | (r[2] >> i & 1) << 1 | (r[1] >> i & 1) << 2 | (r[3] >> i & 1) << 3
                    if c and y + j < H_ and x + half + i < W_: rows[y + j][x + half + i] = tuple(out[0][0][pal][c].to_bytes(3, 'big'))
    y = 2
    for m in (0, 1):
        for q in range(6):
            for i in range(26): blit(tb['TILE'][m] + q * 26 + i, 2 + i * 16, y, 2 if q % 3 == 0 else 3)
            y += 16
        for i in range(5): blit(tb['HEAT'][m] + i, 2 + i * 16, y, 12 + 2 * i)
        for i in range(3): blit(tb['CUR'][m] + i, 98 + i * 16, y, 23 + i)
        for i in range(6): blit(TBS + i, 160 + i * 12, y, 45)
        y += 16
        for i in range(1, 28):
            a = tb['RACK'][m] + ((28 if i % 5 == 0 else 0) + i) * 4
            for z in range(4): blit(a + z, 2 + (i - 1) % (20 if not m else 27) * (12 if m else 21) + 16 * (z & 1), y + (i - 1) // (20 if not m else 27) * 23 + 16 * (z >> 1), 10)
        y += 24 if m else 46
    raw = b''.join((b'\0' + b''.join(bytes(c) * k for c in r)) * k for r in rows); ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(f, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', W_ * k, H_ * k, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))
TBS = int([l for l in H if 'TB_SIGN' in l][0].split()[2]); sheet(sys.argv[1] + '.png')
for x in bad: print('too close:', *x)
assert len(tiles) <= 65536, len(tiles)
open(sys.argv[1], 'wb').write(b''.join(tiles)); open(sys.argv[2], 'w').write('/* made by tools/mkgfx.py */\n' + '\n'.join(H) + '\n'); print('%d tiles of 65536, %d pictures too close' % (len(tiles), len(bad)))
