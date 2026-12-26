#!/usr/bin/env python3
"""times.py RUN.txt MAC.txt: from a run of bench.exe: are its lines the Mac's (build/same)? And its times, in ms"""
import sys
o = []; T = {}; buf = ''
for l in open(sys.argv[1], errors='replace'):
    l = l.rstrip('\n')
    if l.startswith('O+'): buf += l[2:]
    elif l.startswith('O '): o.append(buf + l[2:]); buf = ''
    elif l.startswith('T '):
        p = l[2:].split()
        if len(p) == 2: T.setdefault(p[0], []).append(int(p[1]) / 1000)
    elif l and not l.startswith(('words', 'CLOCKS', 'end')): print(l)
m = [l.rstrip('\n') for l in open(sys.argv[2])]; d = sum(a != b for a, b in zip(o, m)) + abs(len(o) - len(m)); print('%d lines, %d differ from the Mac' % (len(o), d))
for a, b in zip(o, m):
    if a != b: print(' console: %s\n Mac:     %s' % (a[:200], b[:200])); break
N = {'rack': 'rack and leaves', 'best0': 'best play, no blank', 'best1': 'best play, one blank', 'best2': 'best play, two blanks', 'list0': '15 or 48 plays, no blank', 'list1': ' one blank', 'list2': ' two blanks', 'sim2': 'a sample, 2 plies', 'sim2_0': ' rack with no blank', 'sim2_1': ' one blank', 'sim2_2': ' two blanks', 'sim4': 'a sample, 4 plies', 'end': 'endgame, whole turn', 'bag': 'one in the bag, whole turn', 'load': 'words read'}
for k in N:
    if k in T: v = sorted(T[k]); n = len(v); print('%-28s %5d  mean %9.2f  median %9.2f  95%% %9.2f  worst %9.2f ms' % (N[k], n, sum(v) / n, v[n // 2], v[n * 95 // 100], v[-1]))
