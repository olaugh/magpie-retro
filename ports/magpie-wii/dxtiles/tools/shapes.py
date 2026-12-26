"""Outlines to pixels: a small hinter (stems and bars to whole pixels, heights to whole rows), and exact coverage. For the smooth shapes only; the one-bit ones are drawn, see bits.py."""
import math
EM = 2048

def load(path):
    g, cur = {}, None
    for line in open(path, encoding='utf-8'):
        f = line.split()
        if not f or f[0] == '#': continue
        if f[0] == 'G': cur = g[f[1], f[2]] = (float(f[3]), [])
        else:
            c, i = [], 0
            while i < len(f):
                n = 4 if f[i] == 'Q' else 2
                c.append((f[i],) + tuple(float(v) for v in f[i + 1:i + 1 + n])); i += n + 1
            if c[-1][-2:] != c[0][-2:]: c.append(('L',) + c[0][-2:])
            cur[1].append(c)
    return g

def flat(contours, n=10):
    """Closed lists of points, each with a mark: does a straight line lead to it?"""
    out = []
    for c in contours:
        p, x, y = [], *c[0][1:]
        for s in c[1:]:
            if s[0] == 'L': p.append((s[1], s[2], 1))
            else:
                for i in range(1, n + 1):
                    t = i / n; u = 1 - t; p.append((u * u * x + 2 * u * t * s[1] + t * t * s[3], u * u * y + 2 * u * t * s[2] + t * t * s[4], 0))
            x, y = s[-2:]
        q = [p[-1]]                         # start at the last point, drop doubles
        for a in p[:-1]:
            if abs(a[0] - q[-1][0]) + abs(a[1] - q[-1][1]) > .01: q.append(a)
        out.append(q)
    return out

def edges(polys, ax):
    """Straight or nearly straight pieces across axis ax: [position, 1 if ink begins there, length, from, to]"""
    raw = []
    for p in polys:
        for i in range(len(p)):
            a, b = p[i - 1], p[i]; d, e = b[ax] - a[ax], b[1 - ax] - a[1 - ax]
            if abs(e) < 1 or abs(d) > (.05 if b[2] else .36) * abs(e): continue
            begin = (e > 0) if ax == 0 else (e < 0)      # TrueType: ink is right of the way along the outline
            raw.append(((a[ax] + b[ax]) / 2, begin, abs(e), min(a[1 - ax], b[1 - ax]), max(a[1 - ax], b[1 - ax]), abs(d / e)))
    out = []
    for begin in (True, False):
        grp = []
        for r in sorted(r for r in raw if r[1] == begin):
            if grp and r[0] - grp[-1][0] < 45: grp.append(r)
            else:
                if grp: out.append(grp)
                grp = [r]
        if grp: out.append(grp)
    res = []
    for grp in out:
        best = min(grp, key=lambda r: (round(r[5], 3), -r[2])); ln = sum(r[2] for r in grp)
        if ln >= 150: res.append([best[0], best[1], ln, min(r[3] for r in grp), max(r[4] for r in grp)])
    return sorted(res)

def stems(ed, most):
    """pairs of edges with ink between them, the narrowest first; and the edges left over"""
    c = sorted((b[0] - a[0], i, j) for i, a in enumerate(ed) for j, b in enumerate(ed) if a[1] and not b[1] and 60 < b[0] - a[0] <= most and min(a[4], b[4]) - max(a[3], b[3]) > 60)
    s, used = [], set()
    for w, i, j in c:
        if i not in used and j not in used and not any(ed[i][0] < q and ed[j][0] > p for p, q in s): s.append((ed[i][0], ed[j][0])); used |= {i, j}
    return sorted(s), [e for i, e in enumerate(ed) if i not in used]

def rnd(v): return math.floor(v + .5 - 1e-6)

def warp(anch, s):
    a = sorted(anch.items())
    def f(v):
        if not a: return v * s
        if v <= a[0][0]: return a[0][1] + (v - a[0][0]) * s
        for (p, q), (r, t) in zip(a, a[1:]):
            if v <= r: return q + (v - p) * (t - q) / (r - p)
        return a[-1][1] + (v - a[-1][0]) * s
    return f

SYM = set('AHIMOTUVWXYovwxil')              # the left half mirrored is the right
CENTER = set('TIYil1')                       # one stem in the middle

class Hinter:
    """size: pixels an em; cap, xh: rows of a capital and of a small letter; vs, hs: the usual stem and bar in font units; vw, hw: in pixels"""
    def __init__(s, size, cap, xh, vs, hs, vw=None, hw=None, loose=0):
        s.s = size / EM; s.cap = cap; s.xh = xh; s.vs = vs; s.hs = hs; s.vw = vw or max(1, rnd(vs * s.s)); s.hw = hw or max(1, rnd(hs * s.s)); s.loose = loose
    def width(s, w, usual, px):
        return px if .8 < w / usual < 1.22 else max(1, rnd(w * s.s))
    def fit(s, ch, contours):
        """polygons in pixels, y up, ink starting at x = 0; and the width"""
        P = flat(contours); xs = [p[0] for c in P for p in c]; ys = [p[1] for c in P for p in c]; x0, x1 = min(xs), max(xs)
        # across
        st, one = stems(edges(P, 0), 560); W = max(1, rnd((x1 - x0) * s.s)); A = {}
        ws = [s.width(b - a, s.vs, s.vw) for a, b in st]
        if ch in CENTER and st:
            mid = [i for i, (a, b) in enumerate(st) if abs((a + b) / 2 - (x0 + x1) / 2) < 60 or ch == '1'][:1]
            if mid and ch != '1' and (W - rnd(ws[mid[0]])) % 2: w = (x1 - x0) * s.s; W += 1 if w > W else -1
            if ch in 'Iil': c = math.ceil(ws[mid[0]] - .01); W = c if ch != 'i' else max(W, c)
        if ch == 'm' and len(st) == 3 and (W - rnd(sum(ws))) % 2: W += 1 if (x1 - x0) * s.s > W else -1
        A[x0], A[x1] = 0, W
        for (a, b), w in zip(st, ws):
            if a - x0 < 30: l = 0
            elif x1 - b < 30: l = W - w
            else: l = rnd(((a + b) / 2 - x0) / (x1 - x0) * W - w / 2)
            A[a], A[b] = l, l + w
        for e in one:
            if x0 + 60 < e[0] < x1 - 60 and all(abs(e[0] - k) > 150 for k in A) and s.loose == 0: A[e[0]] = rnd(warp(A, s.s)(e[0]))
        fx = warp(s.tidy(A), s.s)
        # up
        def zone(y):
            if -45 <= y <= 20: return 0
            if 1480 <= y <= 1530: return s.cap
            if ch.islower() and 1105 <= y <= 1165: return s.xh
        st, one = stems(edges(P, 1), 480); B = {}
        for y in (min(ys), max(ys)):
            z = zone(y); B[y] = z if z is not None else rnd(y * s.s) if s.loose == 0 or y < 0 else y * s.s
        for e in one:
            if zone(e[0]) is not None: B[e[0]] = zone(e[0])
        rest = []
        for a, b in st:
            w = s.width(b - a, s.hs, s.hw)
            if zone(a) is not None: B[a], B[b] = zone(a), zone(a) + w
            elif zone(b) is not None: B[a], B[b] = zone(b) - w, zone(b)
            else: rest.append((a, b, w))
        for a, b, w in rest:
            f = warp(s.tidy(B), s.s); lo = rnd(f((a + b) / 2) - w / 2); B[a], B[b] = lo, lo + w
        fy = warp(s.tidy(B), s.s)
        return [[(fx(p[0]), fy(p[1]), p[2]) for p in c] for c in P], W, x0 * s.s, (x1 - x0) * s.s
    @staticmethod
    def tidy(A):
        """anchors that went past each other are dropped, the ends kept"""
        k = sorted(A); out = {k[0]: A[k[0]]}; last = A[k[-1]]
        for v in k[1:-1]:
            if A[v] >= max(out.values()) and A[v] <= last: out[v] = A[v]
        out[k[-1]] = last
        return out

def even(P, grow):
    """moves the two sides of each slanted stroke, by the factor that the stems grew"""
    segs = []
    for c, p in enumerate(P):
        for i in range(len(p)):
            a, b = p[i - 1], p[i]; dy = b[1] - a[1]
            if b[2] and abs(dy) > 2.2 and .06 * abs(dy) < abs(b[0] - a[0]) < 2.2 * abs(dy): segs.append((c, i, a, b, (b[0] - a[0]) / dy, dy > 0))
    move, used = {}, set()
    pairs = []
    for m, u in enumerate(segs):
        if not u[5]: continue                # ink begins at u ...
        for n, v in enumerate(segs):
            if v[5] or abs(math.atan(u[4]) - math.atan(v[4])) > .13: continue
            lo, hi = max(min(u[2][1], u[3][1]), min(v[2][1], v[3][1])), min(max(u[2][1], u[3][1]), max(v[2][1], v[3][1]))
            if hi - lo < 1.2: continue
            y = (lo + hi) / 2; w = v[2][0] + (y - v[2][1]) * v[4] - u[2][0] - (y - u[2][1]) * u[4]
            if w > .4: pairs.append((w, m, n, y))
    for w, m, n, y in sorted(pairs):         # ... and ends at v
        if m in used or n in used: continue
        used |= {m, n}; d = (w * grow - w) / 2; k = (segs[m][4] + segs[n][4]) / 2
        for q, sg in ((m, -d), (n, d)):
            c, i, a, b, _, _ = segs[q]; x = a[0] + (y - a[1]) * segs[q][4] + sg; move[c, i] = (x, y, k)
    out = []
    for c, p in enumerate(P):
        n = len(p); q = []
        def line(i):                         # x = X + (y - Y) K, or None for a level one
            if (c, i) in move: return move[c, i]
            a, b = p[i - 1], p[i]
            return None if abs(b[1] - a[1]) < 1e-6 else (a[0], a[1], (b[0] - a[0]) / (b[1] - a[1]))
        for i in range(n):
            j = (i + 1) % n; x, y, t = p[i]
            if (c, i) in move or (c, j) in move:
                a, b = line(i), line(j)
                if a and b and abs(a[2] - b[2]) > .12: yy = (b[0] - a[0] + a[1] * a[2] - b[1] * b[2]) / (a[2] - b[2]); nx, ny = a[0] + (yy - a[1]) * a[2], yy
                else: g = a or b; g = move.get((c, i)) or move.get((c, j)); nx, ny = g[0] + (y - g[1]) * g[2], y
                if abs(nx - x) < 2.5 and abs(ny - y) < 2.5: x, y = nx, ny
            q.append((x, y, t))
        out.append(q)
    return out

SUB = 32
def cover(P, x0, w, ytop, h):
    """ink in each pixel, 0 to 1: rows down from height ytop, columns from x0"""
    m = [[0.0] * w for _ in range(h)]
    E = [(p[i - 1], p[i]) for p in P for i in range(len(p)) if p[i - 1][1] != p[i][1]]
    for r in range(h):
        for k in range(SUB):
            y = ytop - r - (k + .5) / SUB; hit = []
            for a, b in E:
                if (a[1] <= y) != (b[1] <= y): hit.append((a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]), 1 if b[1] > a[1] else -1))
            hit.sort(); n = 0
            for i, (x, d) in enumerate(hit):
                if n == 0: beg = x
                n += d
                if n == 0:
                    a, b = max(0, beg - x0), min(w, x - x0)
                    if b > a:
                        i, j = int(a), min(w - 1, int(b))
                        if i >= j: m[r][i] += b - a
                        else:
                            m[r][i] += i + 1 - a; m[r][j] += b - j
                            for q in range(i + 1, j): m[r][q] += 1
        m[r] = [v / SUB for v in m[r]]
    return m

def mirror(m, ch):
    if ch in SYM: m = [[(r[i] + r[-1 - i]) / 2 for i in range(len(r))] for r in m]
    return m

def glyph(h, ch, contours):
    """levels 0 to 15; (rows, row of the top above the baseline, width, ink's own start and width in pixels)"""
    P, W, lsb, w0 = h.fit(ch, contours); P = even(P, h.vw / (h.vs * h.s))
    ys = [p[1] for c in P for p in c]; top = math.ceil(max(ys) - .02); bot = math.floor(min(ys) + .02)
    m = [[int(v * 15 + .5) for v in r] for r in mirror(cover(P, 0, W, top, top - bot), ch)]
    while len(m) > 1 and not any(m[-1]): m.pop()
    while len(m) > 1 and not any(m[0]): m.pop(0); top -= 1
    return m, top, W, lsb, w0
