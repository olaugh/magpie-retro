"""egloss.py LEXICON POSITIONS NATIVE CONSOLE: share solved and points lost at each time mark. What a chosen play is worth is worked out by the Mac build without a limit on time (up to NODES nodes); native's value is the best there is.
Values are kept in work/values_LEXICON.txt, so that the next run asks only for new plays"""
import sys, os, subprocess, collections
lex, pos, nat, con = sys.argv[1:5]; NODES = os.environ.get('NODES', '6000000')
best = {int(l.split()[0]): int(l.split()[1]) for l in open(nat)}; M = collections.defaultdict(dict); E = {}
for l in open(con):
    w = l.rstrip('\n').split(' ')
    if w[0] == 'M': M[int(w[2])][int(w[1])] = ' '.join(w[3:-2])
    if w[0] == 'E': E[int(w[1])] = (int(w[4]), int(w[11]) / 1000., int(w[2]))
vf = 'work/values_%s.txt' % lex; V = {}
if os.path.exists(vf):
    for l in open(vf):
        w = l.split(); V[(int(w[0]), ' '.join(w[1:-2]))] = (int(w[-2]), int(w[-1]))
need = sorted({(n, p) for m in M.values() for n, p in m.items()} - set(V)); P = []
for i in range(4): f = 'work/run/need%d' % i; open(f, 'w').write(''.join('%d %s\n' % x for x in need[i::4])); P.append(subprocess.Popen(['nice', 'build/egtest', lex, pos, NODES, f], stdout=subprocess.PIPE, text=True, env=dict(os.environ, DATA='words/')))
o = open(vf, 'a')
for p in P:
    t = p.communicate()[0]; o.write(t)
    for l in t.splitlines(): w = l.split(); V[(int(w[0]), ' '.join(w[1:-2]))] = (int(w[-2]), int(w[-1]))
o.close()
wrong = [(n, E[n][2], best[n]) for n in E if E[n][0] and E[n][2] != best[n]]; print('%s: %d positions; solved but not native\'s value: %s' % (lex, len(E), wrong or 'none'))
for t in sorted(M):
    los = []; open_ = 0
    for n, p in M[t].items():
        v, s = V[(n, p)]
        if s: los.append(max(0, best[n] - v))
        else: open_ += 1; los.append(max(0, best[n] - v))
    k = sum(1 for n in E if E[n][0] and E[n][1] <= t); print('  %7.1f s: solved %5.1f%%  best play %5.1f%%  mean loss %.3f  largest %d%s' % (t / 1000., 100. * k / len(E), 100. * sum(x == 0 for x in los) / len(los), sum(los) / len(los), max(los), '  (%d plays valued without a proof)' % open_ if open_ else ''))
