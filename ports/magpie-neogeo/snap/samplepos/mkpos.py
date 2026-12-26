#!/usr/bin/env python3
"""The board pictures' positions, from a real game: game.gcg, which is MAGPIE's own wasmentry/tests/fixtures/review-candidates.gcg (CSW24, 26 turns).
   mkpos.py writes samplepos.h beside it. It replays the game and stops if a rack, a score, a total or the number of tiles does not come out right.
   The plays' percentages are MAGPIE's own, run on 24 December 2026: 4 plies, about 250,000 iterations; turn 23 solved. The clocks are the only invented numbers."""
import os, re
from collections import Counter
D = os.path.dirname(os.path.abspath(__file__)); PTS = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ', [1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10])); N = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ?', [9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2]))
PREM = ['4..1...4...1..4', '.3...2...2...3.', '..3...1.1...3..', '1..3...1...3..1', '....3.....3....', '.2...2...2...2.', '..1...1.1...1..', '4..1...3...1..4']
prem = lambda r, c: int(PREM[min(r, 14 - r)][c].replace('.', '0')); val = lambda ch: PTS.get(ch, 0)
def place(b, where, word):
    """the squares a play covers, (row, column, letter, put down now), and whether it runs down; checked against the board"""
    m = re.fullmatch(r'(?:(\d+)([A-O])|([A-O])(\d+))', where); down = m[1] is None; r, c = int(m[1] or m[4]) - 1, ord(m[2] or m[3]) - 65; q = []
    for i, ch in enumerate(word):
        y, x = (r + i, c) if down else (r, c + i); old = b[y][x]; assert (ch == '.') == (old != '.'), (where, word, i); q.append((y, x, old if ch == '.' else ch, ch != '.'))
    return q, down
def score(b, q, down):
    def total(sq):
        s, w = 0, 1
        for y, x, ch, new in sq:
            p = prem(y, x) if new else 0; s += val(ch) * {1: 2, 2: 3}.get(p, 1); w *= {3: 2, 4: 3}.get(p, 1)
        return s * w
    t = total(q); dy, dx = (0, 1) if down else (1, 0)
    for y, x, ch, new in q:
        if not new: continue
        a, z = 0, 0
        while 0 <= y - dy * (a + 1) and 0 <= x - dx * (a + 1) and b[y - dy * (a + 1)][x - dx * (a + 1)] != '.': a += 1
        while y + dy * (z + 1) < 15 and x + dx * (z + 1) < 15 and b[y + dy * (z + 1)][x + dx * (z + 1)] != '.': z += 1
        if a + z: t += total([(y + dy * i, x + dx * i, ch if not i else b[y + dy * i][x + dx * i], not i) for i in range(-a, z + 1)])
    return t + (50 if sum(n for *_, n in q) == 7 else 0)
def shown(where, q):
    s = ''.join(ch if new else '(' + ch + ')' for _, _, ch, new in q).replace(')(', ''); return where + ' ' + s
# the game: before each turn the board, the totals and the last play
b = [['.'] * 15 for _ in range(15)]; tot = [0, 0]; T = []; last = []
for l in open(D + '/game.gcg'):
    t = l.split()
    if l[0] != '>' or t[1][0] == '(': continue
    who = int(t[0][2]) - 1; rack, sc, cum = t[1], int(t[-2]), int(t[-1]); assert who == len(T) % 2
    T.append(dict(who=who, rack=rack, board=[r[:] for r in b], tot=tot[:], last=last)); left = Counter(rack)
    if t[2][0] == '-': used = t[2][1:]; last = []; T[-1].update(text='ex ' + used, hidden='ex %d' % len(used), score=0); assert sc == 0
    else:
        q, down = place(b, t[2], t[3]); s = score(b, q, down); assert s == sc, (t, s); used = ['?' if ch.islower() else ch for _, _, ch, n in q if n]; last = [(y, x) for y, x, _, n in q if n]
        for y, x, ch, n in q: b[y][x] = ch
        T[-1].update(text=shown(t[2], q)); T[-1].update(hidden=T[-1]['text'], score=sc)
    left.subtract(used); assert min(left.values()) >= 0, t; tot[who] += sc; assert tot[who] == cum, t
bag = lambda i: sorted((Counter(N) - Counter('?' if ch.islower() else ch for r in T[i]['board'] for ch in r if ch != '.') - Counter(T[i]['rack'])).elements(), key=lambda c: (c == '?', c))
def scene(turn, note, put, cur, head, msg, sims, marks='', first=None, at=None):
    """turn: the one to move, from 1. put: (place, word), the tiles put down so far, and cur: the arrow (row, column, down)"""
    g = T[turn - 1]; bd = g['board']; me = g['who']; over = at is not None; un = bag(turn - 1); assert sum(ch != '.' for r in bd for ch in r) + len(un) + len(g['rack']) == 100
    rows = [''.join(r) for r in bd]; pend = []; left = list(g['rack'])
    if put:
        for y, x, ch, n in place(bd, *put)[0]:
            if n: pend.append((y, x, ch)); left[left.index('?' if ch.islower() else ch)] = '.'
    if cur: assert bd[cur[0]][cur[1]] == '.' and (cur[0], cur[1]) not in [p[:2] for p in pend]
    code = lambda ch: ord(ch) - 64 if ch.isupper() else (ord(ch) - 96) | 128
    rk = [255 if ch == '.' else 0 if ch == '?' else ord(ch) - 64 for ch in left] + [255] * (7 - len(left)); mk, ml = 0, list(marks)
    for i, ch in enumerate(left):
        if ch in ml: mk |= 1 << i; ml.remove(ch)
    assert not ml
    f = first or turn - 7; hist = [(T[i]['text'] if over or T[i]['who'] == me else T[i]['hidden'], str(T[i]['score']), T[i]['who'] != me) for i in range(f - 1, f + 6)]; sel = (at or turn - 1) - f; assert 0 <= sel < 7
    for s in hist: assert len(s[0]) + len(s[1]) < 19, s
    inbag = max(0, len(un) - 7); unseen = ''.join(un); c = lambda s: '"' + s + '"'; o = ' { /* turn %d: %s */\n  {%s},\n' % (turn, note, ', '.join(map(c, rows)))
    o += '  %d, {%s}, %d, {%s},\n' % (len(g['last']), ', '.join('{%d, %d}' % p for p in g['last']) or '{0, 0}', len(pend), ', '.join('{%d, %d, %d}' % (y, x, code(ch)) for y, x, ch in pend) or '{0, 0, 0}')
    o += '  %d, %d, %d, {%s}, %d,\n' % (*(cur or (15, 0, 0)), ', '.join(map(str, rk)), mk)
    o += '  "%d", "%d", "%d IN BAG", "%s",\n' % (g['tot'][me], g['tot'][1 - me], inbag, unseen)
    o += '  {%s}, {%s}, %d, %d,\n' % (', '.join(c(h[0]) for h in hist), ', '.join(c(h[1]) for h in hist), sum(h[2] << i for i, h in enumerate(hist)), sel)
    return o + '  "%s", {%s}, {%s}, {%s}, "%s"}' % (head, ', '.join(c(s[0]) for s in sims), ', '.join(c(s[1]) for s in sims), ', '.join(str(s[2]) for s in sims), msg)
# the grades are common/review.c's: a simmed play by the winning chances it gives up, a solved one by its points, as every play here still wins
sg = lambda best, w: (lambda t: 0 if t < 3 else 1 if t < 10 else 2 if t <= 30 else 3 if t <= 70 else 4)(round((best - w) * 10))
pg = lambda d: 0 if not d else 1 if d < 2 else 2 if d <= 7 else 3 if d <= 15 else 4
s16 = [('6K W(EL)K', 4.88), ('B2 TWP', 3.98), ('12D (A)WK', 3.77), ('B2 TUP', 3.52), ('B2 DUP', 3.47)]; s5 = [('M5 HEX', 50.92), ('M5 MAX', 46.30), ('M6 EX', 46.17), ('9E HEME', 44.03), ('9E HAME', 43.37)]; s23 = [('N10 JI(A)Os', 161), ('O12 sIJO', 151), ('O12 sOJA', 146), ('O12 sJOE', 144), ('O11 dEMOI', 143)]
pc = lambda l: [(p, '%.1f%%' % w, sg(l[0][1], w)) for p, w in l]
S = [scene(16, 'a blank in the last play, W and K on the rack, the arrow gone over two tiles', ('6K', 'W'), (5, 13, 0), '250000 ITERS', 'SIMMING.', pc(s16)),
     scene(23, 'a crowded board, a blank just put down, the arrow at the edge', ('N10', 'JI.Os'), (14, 13, 1), 'SPREAD', 'SOLVED.', [(p, '+%d' % w, pg(161 - w)) for p, w in s23]),
     scene(5, 'the review of an exchange, its tiles marked', None, None, '250008 ITERS', 'TURN 5 OF 26', pc(s5), 'AEE', first=2, at=5)]
open(D + '/samplepos.h', 'w').write('/* made by mkpos.py from game.gcg, a real game: not to be edited */\ntypedef struct { const char *bd[15]; u8 nlast, last[7][2], npend, pend[7][3], crow, ccol, cdown, rack[7], marks; const char *mine, *theirs, *bag, *unseen, *play[7], *sc[7]; u8 second, sel; const char *head, *sim[5], *val[5]; u8 grade[5]; const char *msg; } SamplePos;\n#define SAMPLES %d\nstatic const SamplePos samplepos[SAMPLES] = {\n%s};\n' % (len(S), ',\n'.join(S)))
print('%d turns replayed, every score and total right; %d positions' % (len(T), len(S)))
