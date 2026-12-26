"""tally.py FILE..: the pairs of match.c: games and points for A, with standard errors worked out over the pairs"""
import sys, collections, math
P = collections.defaultdict(list); over = 0; T = [0, 0]; mx = 0
for f in sys.argv[1:]:
    for l in open(f):
        w = l.split()
        if l[:2] == 'G ': P[int(w[1])].append((int(w[3]), int(w[4]))); over += int(w[8]); T[0] += int(w[5]); T[1] += int(w[6]); mx = max(mx, int(w[5]), int(w[6]))
        elif l[0] not in 'Gw' and l.strip() != 'END': print(' ', l.strip())
P = [v for v in P.values() if len(v) == 2]; n = len(P)
w = [sum(1 if a > b else .5 if a == b else 0 for a, b in v) / 2 for v in P]; s = [sum(a - b for a, b in v) / 2 for v in P]
def se(x): m = sum(x) / len(x); return m, math.sqrt(sum((y - m) ** 2 for y in x) / (len(x) - 1) / len(x)) if len(x) > 1 else 0
a, b = se(w); c, d = se(s); print('%d games in pairs: A wins %.1f%% +- %.1f, points a game %+.1f +- %.1f; games lost on time: %d; seconds a game A %.0f B %.0f, most %d' % (2 * n, 100 * a, 100 * b, c, d, over, T[0] / 2 / n, T[1] / 2 / n, mx))
