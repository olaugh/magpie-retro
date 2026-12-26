#!/usr/bin/env python3
"""checkgame.py LOG..: every play of the robot's games: is it possible from that rack, are all its words in the plain word list (native MAGPIE's, not the console's graph), is the score right, do the totals and the bag come out;
no clock below 0 for MAGPIE; and build/bestplay, the engine on the Mac, must have the same best play where the console took its best one (who = 1)"""
import sys, re, os, subprocess
from collections import Counter
H = os.path.dirname(os.path.abspath(__file__)) + '/../'; V = dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ?', [1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10,0])); N = Counter(dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ?', [9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1,2])))
P = ['4..1...4...1..4', '.3...2...2...3.', '..3...1.1...3..', '1..3...1...3..1', '....3.....3....', '.2...2...2...2.', '..1...1.1...1..', '4..1...3...1..4']
prem = lambda r, c: int(P[min(r, 14 - r)][c].replace('.', '0')); val = lambda ch: 0 if ch.islower() else V[ch]
words = {}; bad = plays = games = best = late = 0; ask = []
def lex(n):
    if n not in words: words[n] = {l.split()[0].upper() for l in open(H + '../tools-dl/magpie-main/MAGPIE/data/lexica/' + n + '.txt') if l.strip()}
    return words[n]
def BAD(*a):
    global bad; bad += 1; print('BAD', *a)
def line(b, r, c, dr, dc, new):
    while r - dr >= 0 and c - dc >= 0 and b[r - dr][c - dc] != '.': r -= dr; c -= dc
    w = ''; s = 0; m = 1
    while r < 15 and c < 15 and b[r][c] != '.':
        q = prem(r, c) if (r, c) in new else 0; w += b[r][c]; s += val(b[r][c]) * {1: 2, 2: 3}.get(q, 1); m *= {3: 2, 4: 3}.get(q, 1); r += dr; c += dc
    return w, s * m
def cgp(b, rack, a, z): return '/'.join(re.sub(r'\.+', lambda m: str(len(m[0])), ''.join(r)) for r in b) + ' %s/ %d/%d 0' % (rack, a, z)
for f in sys.argv[1:]:
    b = None
    for l in open(f, errors='replace'):
        w = l.split()
        if l.startswith('GAME'): b = [['.'] * 15 for _ in range(15)]; L = lex(w[1]); lx = w[1]; tot = [0, 0]; n = 0; games += 1; clocks = []
        elif l.startswith('T ') and b:
            i, who, rack, sq, d, t, sc, own, l0, l1, bag = int(w[1]), int(w[2]), w[3], int(w[4], 16), int(w[5]), w[6], int(w[7]), int(w[8]), int(w[9]), int(w[10]), int(w[11]); plays += 1
            if i != n: BAD(f, l.strip(), 'turn', n)
            n = i + 1; on = Counter('?' if x.islower() else x for r in b for x in r if x != '.'); un = N - on - Counter(rack)
            if sum(on.values()) + len(rack) + sum(un.values()) != 100 or max(sum(un.values()) - 7, 0) != bag: BAD(f, l.strip(), 'tiles')
            if own == 1: ask.append((lx, cgp(b, rack, tot[who], tot[1 - who]), w[4], d, t, sc, f + ':' + str(i)))
            if d == 2:
                if Counter(t) - Counter(rack) or bag < 7 or sc: BAD(f, l.strip(), 'exchange')
                continue
            if d == 3:
                if sc: BAD(f, l.strip(), 'pass')
                continue
            r, c = sq >> 4, sq & 15; dr, dc = (1, 0) if d == 1 else (0, 1); new = {}; first = b[7][7] == '.'; touch = False
            for k, ch in enumerate(t):
                y, x = r + dr * k, c + dc * k
                if y > 14 or x > 14 or (ch == '.') != (b[y][x] != '.'): BAD(f, l.strip(), 'square'); break
                if ch == '.': touch = True
                else: new[y, x] = ch; touch |= any(0 <= y + p < 15 and 0 <= x + q < 15 and b[y + p][x + q] != '.' for p, q in ((0, 1), (1, 0), (0, -1), (-1, 0)))
            if Counter('?' if x.islower() else x for x in new.values()) - Counter(rack): BAD(f, l.strip(), 'rack')
            for (y, x), ch in new.items(): b[y][x] = ch
            if not (touch or first and b[7][7] != '.'): BAD(f, l.strip(), 'touches nothing')
            q = [line(b, r, c, dr, dc, new)] + [g for g in (line(b, y, x, dc, dr, new) for y, x in new) if len(g[0]) > 1]; s = sum(g[1] for g in q) + (50 if len(new) == 7 else 0)
            for g in q:
                if g[0].upper() not in L: BAD(f, l.strip(), 'no word', g[0])
            if s != sc: BAD(f, l.strip(), 'score', s)
            tot[who] += sc
        elif l.startswith('OVER') and b:
            a = [int(w[1]), int(w[2])]; e = [int(w[4]), int(w[5])]; t = int(w[7]); left = [int(w[9]), int(w[10])]
            pen = [-10 * ((59 - x) // 60) if t and x < 0 else 0 for x in left]
            if sorted((tot[0] + e[0], tot[1] + e[1])) != sorted(a) and sorted((tot[0] + e[1], tot[1] + e[0])) != sorted(a): BAD(f, l.strip(), 'totals', tot)
            if t and min(left) < 0: late += 1; print('late', f, l.strip())
            b = None
        elif l.startswith('BAD') or 'Invalid' in l: BAD(f, l.strip())
for lx in {a[0] for a in ask}:
    A = [a for a in ask if a[0] == lx]; o = subprocess.run([H + 'build/bestplay', lx], input=''.join(a[1] + '\n' for a in A), capture_output=True, text=True, env=dict(os.environ, DATA=H + 'words/')).stdout.split('\n')
    for a, r in zip(A, o):
        r = r.split(); best += 1
        if [int(r[0], 16), int(r[1]), r[2], int(r[3])] != [int(a[2], 16), a[3], a[4], a[5]] and a[3] < 2 or not r: 
            if a[3] < 2: BAD('the Mac finds', r, 'not', a[2:])
print('checked: %d games, %d plays, %d of them against the Mac build\'s best, %d games late, %d BAD' % (games, plays, best, late, bad)); sys.exit(bad > 0)
