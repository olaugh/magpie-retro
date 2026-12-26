"""simval.py LEXICON POSITIONS: the winning chances that the console's simulation (build/simval, 2 plies, 1500 samples for each play) and native MAGPIE's (60000 iterations) give the same plays of the same positions, and what our best play loses by native's count"""
import sys, re, os, subprocess, math
from concurrent.futures import ThreadPoolExecutor
here = os.path.dirname(os.path.abspath(__file__)); D = os.path.join(here, '../../tools-dl/magpie-main/MAGPIE'); lex, pos = sys.argv[1:3]; plies = sys.argv[3] if len(sys.argv) > 3 else '2'
def one(l):
    n, bag, cgp = l.split(None, 2); env = dict(os.environ, DATA='words/')
    o = subprocess.run(['nice', 'build/simval', lex, plies, '1500'], input=l, capture_output=True, text=True, env=env, cwd=os.path.join(here, '..')).stdout
    mine = {w[1]: tuple(map(float, w[2:6])) for w in (x.split('\t') for x in o.strip().split('\n'))}
    c = 'set -lex %s -threads 1 -savesettings false -autosavegcg false\ncgp %s\nset -plies %s -numplays 15 -iterations 60000 -scondition none\ngenerate\nsimulate\nquit\n' % (lex, cgp.strip(), plies)
    t = subprocess.run(['nice', './bin/magpie'], input=c, capture_output=True, text=True, cwd=D).stdout; t = t[t.rindex('P1-S'):]; nat = {}
    for m in re.finditer(r'\d+:\s+(\S+ \S+)\s+(?:[A-Z?]*\s+)?(-?\d+)\s+([\d.]+)\s+(-?[\d.]+)\s+(-?[\d.]+)\s+(\d+)', t): nat[re.sub(r'[()]', '', m[1])] = (float(m[3]), float(m[4]), int(m[6]))
    return n, bag, mine, nat
with ThreadPoolExecutor(4) as ex: R = list(ex.map(one, open(pos)))
d = []; e = []; loss = []; sl = []
for n, bag, a, b in R:
    k = [p for p in a if p in b]; d += [a[p][0] - b[p][0] for p in k]; e += [a[p][1] - b[p][1] for p in k]
    if not k: print(n, 'none in common', list(a)[:3], list(b)[:3]); continue
    top = max(b[p][0] for p in b); me = max(k, key=lambda p: a[p][3]); st = max(k, key=lambda p: a[p][2]); loss.append(top - b[me][0]); sl.append(top - b[st][0])
def f(x): m = sum(x) / len(x); return '%.2f +- %.2f (spread %.2f)' % (m, math.sqrt(sum((y - m) ** 2 for y in x) / (len(x) - 1) / len(x)), math.sqrt(sum((y - m) ** 2 for y in x) / (len(x) - 1)))
print(len(R), 'positions,', len(d), 'plays in common; win%% ours less native %s; points %s\nwin%% lost by native count: our simulated best %s, best static play %s' % (f(d), f(e), f(loss), f(sl)))
