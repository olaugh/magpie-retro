# mkgfx.py LAYOUT OUT.c1c2 OUT.h: every picture the sprites show, drawn here: LAYOUT 1 squares of 14 pixels and the rack in the panel, 2 squares of 13 and a large rack under the board.
# Text: a tile for every three letters, for every three figures, and for any two characters, at 5 pixels each; and for any two in narrow and in thin letters. Fonts: common/'s
import sys, re
lay = int(sys.argv[1]); C = 'snap/common/'
def arr(f, n):
    s = open(C + f).read(); i = s.index(n + '['); i = s.index('{', i); return [int(x) for x in re.findall(r'\d+', s[i:s.index('}', i)])]
F58, F46, FT, FP, FR = arr('font.c', 'font58'), arr('font.c', 'font46'), arr('tilefont.c', 'fonttile'), arr('tilefont.c', 'fontpts'), arr('rackfont.c', 'fontrack')
tiles = []; seen = {}; H = []
class Pic:
    def __init__(s, w, h): s.w, s.h, s.p = w, h, [[0] * w for _ in range(h)]
    def fill(s, x, y, w, h, c):
        for j in range(max(y, 0), min(y + h, s.h)):
            for i in range(max(x, 0), min(x + w, s.w)): s.p[j][i] = c
    def bits(s, x, y, rows, c, w=8):
        for j, r in enumerate(rows):
            for i in range(w):
                if r >> (w - 1 - i) & 1 and 0 <= x + i < s.w and 0 <= y + j < s.h: s.p[y + j][x + i] = c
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
g58 = lambda c: F58[(c - 32) * 8:(c - 32) * 8 + 8]
def glyphs(l, x0=0):
    p = Pic(16, 16)
    for i, c in enumerate(l): p.bits(x0 + 5 * i, 0, g58(c), 1)
    return p
d('TB_ABC', len(tiles)); U = [32] + list(range(65, 91))
for a in U:
    for b in U:
        for c in U: add(glyphs((a, b, c)))
d('TB_NUM', len(tiles)); N = [ord(c) for c in ' 0123456789.-+%:']
for a in N:
    for b in N:
        for c in N: add(glyphs((a, b, c)))
d('TB_PAIR', len(tiles))
for a in range(32, 128):
    for b in range(32, 128): add(glyphs((a, b)))
THIN = dict(zip('1CEFIJLT', [[0x80,0x80,0x80,0x80,0x80,0],[0xC0,0x80,0x80,0x80,0xC0,0],[0xC0,0x80,0xC0,0x80,0xC0,0],[0xC0,0x80,0xC0,0x80,0x80,0],[0x80,0x80,0x80,0x80,0x80,0],[0x40,0x40,0x40,0x40,0x80,0],[0x80,0x80,0x80,0x80,0xC0,0],[0xE0,0x40,0x40,0x40,0x40,0]]))
W = []
for lv in (1, 2):           # as panel.c's glyph(): trimmed, a pixel between
    gl = []
    for c in range(32, 128):
        f = g58(c) if lv == 1 else THIN.get(chr(c), F46[(c - 32) * 6:(c - 32) * 6 + 6]); m = 0
        for r in f: m |= r
        if c == 32: gl.append((f, 2 if lv == 1 else 1)); continue
        while m and not m & 0x80: m <<= 1; f = [r << 1 for r in f]
        w = 0
        while m & 0xFF: m = m << 1 & 0xFF; w += 1
        gl.append(([r & 255 for r in f], w))
    d('TB_P%d' % lv, len(tiles)); W.append([g[1] for g in gl])
    for a in gl:
        for b in gl: p = Pic(16, 16); p.bits(0, 0, a[0], 1); p.bits(a[1] + 1, 0, b[0], 1); add(p)
# ---- the board's letters for a tile of 13: common/'s of 6 x 8 drawn one wider and one higher, without a stroke getting thicker
def grow(rows, w):
    g = [[r >> (7 - i) & 1 for i in range(w)] for r in rows]
    cost = lambda g, i: sum(g[j][i] for j in range(len(g))) * 10 + abs(i - (len(g[0]) - 1) / 2)
    i = min(range(1, w - 1), key=lambda i: cost(g, i)); g = [r[:i + 1] + r[i:] for r in g]; t = [list(c) for c in zip(*g)]
    h = len(rows); j = min(range(1, h - 1), key=lambda j: cost(t, j)); g = g[:j + 1] + g[j:]; return [sum(b << (7 - i) for i, b in enumerate(r)) for r in g]
pts = [1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10]
def digits(p, x, y, n, c):
    if n >= 10: p.bits(x - 4, y, FP[5:10], c); n -= 10
    p.bits(x, y, FP[n * 5:n * 5 + 5], c)
SQ, T, BX, BY = (14, 13, 16, 9) if lay == 1 else (13, 12, 16, 8)
# board tiles: 1 the tile, 2 the letter, 3 the points, 4 the edge; the palette says ivory or amber, black or red, edge or none
d('TB_TILE', len(tiles))
for nopts in (0, 1):
    for bl in (0, 1):
        for l in range(26):
            p = Pic(16, 16); p.fill(0, 0, T, T, 4); p.fill(1, 1, T - 2, T - 2, 1); f = FT[(l + 1) * 8:(l + 1) * 8 + 8]; w, h = 6, 8
            if lay == 1: f = grow(f, 6); w, h = 7, 9
            x, y = ((T - w) // 2, (T - h + 1) // 2) if nopts else (1, 1); p.bits(x, y, f, 2); p.fill(x + 3, y + h, 1, l == 16, 2)    # Q's tail hangs below the line
            if not nopts: digits(p, T - 4, T - 6, 0 if bl else pts[l], 3)
            add(p)
# the cursor: on a tile (its edge), and on an empty square with an arrow across and down; 1 the edge, 2 the square
d('TB_CUR', len(tiles)); ra, da = [0x20,0x30,0xF8,0xFC,0xF8,0x30,0x20], [0x38,0x38,0x38,0xFE,0x7C,0x38,0x10]
for k in range(3):
    p = Pic(16, 16); p.fill(0, 0, T, T, 1); p.fill(1, 1, T - 2, T - 2, 2 if k else 0); o = (T - 12)
    if k: p.bits((2 if k == 2 else 3) + o // 2 * 0 + (o and k == 1) * 1 * 0 + (T - 12) // 2 , (3 if k == 2 else 2) + (T - 11) // 2 - (k == 2) * (1 - o), ra if k == 1 else da, 1)
    add(p)
# the rack: 0 a gap, 1 to 27 the letters and the blank; plain, and picked: raised, with a line under it
RW, RH = (12, 19) if lay == 1 else (20, 18); RC = (RW + 15) // 16; d('TB_RACK', len(tiles)); d('RACKC', RC)
for nopts in (0, 1):
    for up in (0, 1):
        for t in range(28):
            p = Pic(16 * RC, 32)
            if up: p.fill(0, RH + (lay == 2), RW - (lay == 1), 2, 5)
            y = 0 if up else 2
            if t: p.fill(0, y, RW - (lay == 1), RH - (1 if lay == 1 else 1), 1)
            else: p.fill(0, 2, RW - (lay == 1), RH - 2, 6)
            if 0 < t < 27:
                if lay == 1: f = FT[t * 8:t * 8 + 8]; o = y + (5 if nopts else 1); p.bits(2, o, f, 2); p.fill(5, o + 8, 1, t == 17, 2)
                else:
                    f = FR[t * 28:t * 28 + 28]; x = 4 if nopts else 1; p.bits(x, y + 1 + nopts, f[:14], 2); p.bits(x + 8, y + 1 + nopts, f[14:], 2)
            if t and not nopts: digits(p, RW - 4 - (lay == 1), y + RH - 7, 0 if t == 27 else pts[t - 1], 3)
            add(p)
# the board itself with its coordinates, and the panel: 20 columns of 14 tiles; with the premium squares' letters, and without
prem = ['4..1...4...1..4', '.3...2...2...3.', '..3...1.1...3..', '1..3...1...3..1', '....3.....3....', '.2...2...2...2.', '..1...1.1...1..', '4..1...3...1..4']
PX, PH = (227, 144) if lay == 1 else (212, 186)
d('TB_BG', len(tiles))
for nolab in (0, 1):
    p = Pic(320, 224); p.fill(PX, 0, 320 - PX, PH, 11)
    for i in range(15):
        c = ord('A') + i - 32; p.bits(BX + i * SQ + (T - 4) // 2, 1 if lay == 2 else 1, F46[c * 6:c * 6 + 6], 10); n = i + 1; y = BY + i * SQ + (T - 5) // 2
        if n >= 10: p.fill(BX - 7, y, 1, 5, 10); p.bits(BX - 5, y, FP[(n - 10) * 5:(n - 10) * 5 + 5], 10)
        else: p.bits(BX - 5, y, FP[n * 5:n * 5 + 5], 10)
    for r in range(15):
        for c in range(15):
            q = prem[14 - r if r > 7 else r][c]; q = 0 if q == '.' else int(q); x, y = BX + c * SQ, BY + r * SQ; p.fill(x, y, T, T, 1 + (0, 4, 3, 2, 1)[q] if q else 1)
            if q and not nolab:
                for k, ch in enumerate(('DL', 'TL', 'DW', 'TW')[q - 1]): p.bits(x + 2 + k * 5 + (T - 12) // 2 * 0, y + (T - 7) // 2, g58(ord(ch)), (9, 8, 7, 6)[q - 1])
    add(p)
d('SQ', SQ); d('BX', BX); d('BY', BY); d('RW', RW); d('RH', RH)
# ---- palettes, light after dark. A color: 5 bits each, and one more that all three share, upside down
s = open(C + 'big.c').read(); s = s[s.index('colors[4][16] = {') + 17:]; col = [int(x, 16) for x in re.findall(r'0x([0-9a-f]+)|\b0\b', s[:s.index('};')])[:64] or []] if 0 else [int(x, 0) for x in re.findall(r'0x[0-9a-f]+|\b0\b', s[:s.index('};')])]
assert len(col) == 64
def neo(c):
    v = [round((c >> k & 255) * 63 / 255) for k in (16, 8, 0)]; best = None
    for dark in (0, 1):
        q = [min(31, max(0, round((x - (1 - dark)) / 2))) for x in v]; e = sum((2 * a + 1 - dark - x) ** 2 for a, x in zip(q, v))
        if best is None or e < best[0]: best = (e, dark, q)
    e, k, (r, g, b) = best; return k << 15 | (r & 1) << 14 | (g & 1) << 13 | (b & 1) << 12 | (r >> 1) << 8 | (g >> 1) << 4 | b >> 1
out = []
for light in (0, 1):
    b, t = col[light * 32:light * 32 + 16], col[light * 32 + 16:light * 32 + 32]; P = [[0] * 16 for _ in range(48)]
    P[1][1:13] = [b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[15], t[1], t[0]]
    iv, ink, am, red, blue, gray = b[10], b[11], b[12], b[13], b[14], b[15]
    for k, (face, edge) in enumerate(((iv, iv), (am, am), (iv, blue))):
        for bl in (0, 1): P[2 + k * 2 + bl][1:7] = [face, red if bl else ink, gray, edge, blue, b[1]]
    for f in (0, 1):
        for k in range(5): P[8 + f * 5 + k][1:3] = [am if f else blue, b[(1, 5, 4, 3, 2)[k]]]
    for c in range(16): P[18 + c][1] = t[4 if c == 14 else c]
    out.append((P, b[0]))
H += ['#define NPAL 48', '#ifdef GFX_PALS', 'static const u16 pals[2][NPAL][16] = {' + ','.join('{' + ','.join('{' + ','.join('%d' % neo(c) for c in q) + '}' for q in P) + '}' for P, _ in out) + '};', 'static const u16 backs[2] = {%d,%d};' % tuple(neo(x[1]) for x in out), 'static const u8 wids[2][96] = {' + ','.join('{' + ','.join(map(str, w)) + '}' for w in W) + '};', '#endif']
def sheet(f):          # every tile of the board and the rack, 6 times as large, to look at
    import zlib, struct
    k = 6; rows = [[(20, 22, 27)] * 420 for _ in range(100)]; P = out[0][0]
    rgb = lambda c: tuple(col[c].to_bytes(3, 'big'))
    base = {1: (0xef, 0xe3, 0xc8), 2: (0x14, 0x11, 0x0c), 3: (0x6c, 0x6f, 0x7c), 4: (0xef, 0xe3, 0xc8), 5: (0x4f, 0x8f, 0xea), 6: (0x26, 0x2a, 0x34)}
    def blit(t, x, y):
        b = tiles[t]
        for q, half in enumerate((8, 0)):
            for j in range(16):
                r = b[(q * 16 + j) * 4:(q * 16 + j) * 4 + 4]
                for i in range(8):
                    c = (r[0] >> i & 1) | (r[2] >> i & 1) << 1 | (r[1] >> i & 1) << 2 | (r[3] >> i & 1) << 3
                    if c and y + j < 100 and x + half + i < 420: rows[y + j][x + half + i] = base[c]
    at = {l.split()[1]: int(l.split()[2]) for l in H if l.startswith('#define')}
    for i in range(26): blit(at['TB_TILE'] + i, 2 + i * (T + 2), 2); blit(at['TB_TILE'] + 26 + i, 2 + i * (T + 2), 18)
    for i in range(1, 28):
        a = at['TB_RACK'] + ((28 if i % 5 == 0 else 0) + i) * 2 * RC
        for m in range(RC):
            for n in (0, 1): blit(a + n * RC + m, 2 + (i - 1) % 20 * (RW + 1) + 16 * m, 36 + (i - 1) // 20 * 24 + 16 * n)
    raw = b''.join((b'\0' + b''.join(bytes(c) * k for c in r)) * k for r in rows); ch = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(f, 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', 420 * k, 100 * k, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(raw)) + ch(b'IEND', b''))
sheet(sys.argv[2] + '.png')
open(sys.argv[2], 'wb').write(b''.join(tiles)); open(sys.argv[3], 'w').write('/* made by tools/mkgfx.py */\n' + '\n'.join(H) + '\n'); print('layout %d: %d tiles, %d KB' % (lay, len(tiles), len(tiles) // 8))
