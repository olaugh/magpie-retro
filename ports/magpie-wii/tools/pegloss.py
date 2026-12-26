#!/usr/bin/env python3
"""pegloss.py LEXICON POSITIONS NATIVE OURS..: what our pre-endgame plays give away in winning chances by native MAGPIE's own count (tools/native.py .. peg). A play that native does not list with its deepest search is given to it alone, 60 s; kept in NATIVE.more"""
import sys, re, os, subprocess, math
from concurrent.futures import ThreadPoolExecutor
here = os.path.dirname(os.path.abspath(__file__)); D = os.path.join(here, '../../tools-dl/magpie-main/MAGPIE'); lex, pos, nat = sys.argv[1:4]
P = {int(l.split()[0]): l.split(None, 2)[2].strip() for l in open(pos)}; plain = lambda s: re.sub(r'[()]', '', s)
row = re.compile(r'\s*(?:(\d+)-ply\s+)?\d+\s+(pass|\S+ \S+)\s+(\d+)\s+(\d+)\s+(\d+)\s+([\d.]+)\s+(\S+)\s')
def table(t):
    r = {}
    for l in t.split('\n'):
        m = row.match(l)
        if m and plain(m[2]) not in r: r[plain(m[2])] = (int(m[1] or 9), float(m[6]), float(m[7]) if re.fullmatch(r'[-+]?[\d.]+', m[7]) else 0, int(m[3]) + int(m[4]) + int(m[5]))
    return r
N = {}
for part in open(nat).read().split('## ')[1:]: n, t = part.split('\n', 1); N[int(n)] = (table(t), 'finished)' in t.split('Status')[1].split('\n')[0] if 'Status' in t else False)
more = {}; mf = nat + '.more'
if os.path.exists(mf):
    for l in open(mf): a = l.rstrip('\n').split('\t'); more[int(a[0]), a[1]] = (int(a[2]), float(a[3]), float(a[4]), int(a[5]), float(a[6]), float(a[7]))
def first(n): t = N[n][0]; top = max(x[0] for x in t.values()); return max((v[1], v[2], q) for q, v in t.items() if v[0] == top)[2]
# a play alone would only get native's greedy count, so its best one goes with it, and both are solved as deep
def ask(k):
    n, play = k; both = ','.join(x.replace(' ', '.', 1) for x in (first(n), play)); c = 'set -lex %s -threads 1 -savesettings false -autosavegcg false\ncgp %s\npeg only %s -pegtlim 60\nquit\n' % (lex, P[n], both)
    t = table(subprocess.run(['nice', './bin/magpie'], input=c, capture_output=True, text=True, cwd=D).stdout); v = t.get(play); f = t.get(first(n)); return k, v and f and v + (f[1], f[2])
O = {f: {int(l.split()[0]): l.split(None, 7) for l in open(f) if re.match(r'\d+ \d+ \d+ ', l)} for f in sys.argv[4:]}; want = set()
for o in O.values():
    for n, w in o.items():
        play = w[7].strip(); v = N[n][0].get(play); top = max(x[0] for x in N[n][0].values())
        if (v is None or v[0] < top or not N[n][1]) and play != first(n) and (n, play) not in more: want.add((n, play))
with ThreadPoolExecutor(4) as ex:
    for k, v in ex.map(ask, sorted(want)):
        if v: more[k] = v
        else: print('no answer for', k)
open(mf, 'w').write(''.join('%d\t%s\t%d\t%g\t%g\t%d\t%g\t%g\n' % (k + v) for k, v in sorted(more.items())))
for f, o in O.items():
    L = []; S = []; same = unk = 0; T = []; pr = 0
    for n, w in sorted(o.items()):
        play = w[7].strip(); t = N[n][0]; top = max(x[0] for x in t.values()); best = max((v[1], v[2]) for v in t.values() if v[0] == top); v = t.get(play); m = more.get((n, play)); T.append(int(w[6]) / 1000); pr += w[3] == '1'
        B = best
        if m: v = m; B = m[4:]
        if not v: unk += 1; continue
        d = B[0] - v[1]; L.append(d); same += d <= 0; S.append(B[1] - v[2] if d == 0 else 0)
    k = len(L); m = sum(L) / k; se = math.sqrt(sum((x - m) ** 2 for x in L) / (k - 1) / k)
    print('%s: %d positions, as many wins as native best %.0f%%, win%% lost %.2f +- %.2f, most %.1f, over 10%% lost %d, points lost where the wins are equal %.1f, not valued %d, proven %d, seconds mean %.1f' % (os.path.basename(f), k, 100 * same / k, m, se, max(L), sum(x > 10 for x in L), sum(S) / k, unk, pr, sum(T) / len(T)))
    print('  ', ' '.join('%d:%.0f' % (n, x) for (n, w), x in zip(sorted(o.items()), L) if x > 0) if not unk else '')
