#!/usr/bin/env python3
"""prof.py PROGRAM.elf.all [FUNCTION]: work/prof.txt by function, or by instruction of one"""
import sys, subprocess, bisect
L = '/opt/homebrew/opt/llvm/bin/'; s = []
for l in subprocess.run([L + 'llvm-nm', sys.argv[1]], capture_output=True, text=True).stdout.split('\n'):
    p = l.split()
    if len(p) == 3 and p[1] in 'tT' and not p[2].startswith('$'): s.append((int(p[0], 16) & 0xffffffff, p[2]))
s.sort(); at = [x[0] for x in s]; h = {}; e = {}; tot = 0
for l in open('work/prof.txt'):
    a, n, c = l.split(); a = int(a, 16); n = int(n); c = int(c); f = s[bisect.bisect_right(at, a) - 1][1]; x = h.setdefault(f, [0, 0]); x[0] += n; x[1] += c; e[a] = (n, c); tot += c
if len(sys.argv) < 3:
    for f, x in sorted(h.items(), key=lambda q: -q[1][1])[:25]: print('%6.2f%% %12d cycles %12d instructions %5.2f  %s' % (x[1] * 100 / tot, x[1], x[0], x[1] / x[0], f))
else:
    for l in subprocess.run([L + 'llvm-objdump', '-d', '--no-show-raw-insn', '--disassemble-symbols=' + sys.argv[2], sys.argv[1]], capture_output=True, text=True).stdout.split('\n'):
        try: a = int(l.split(':')[0], 16)
        except ValueError: print(l); continue
        n, c = e.get(a, (0, 0)); print('%9d %6.2f %5.2f%%  %s' % (n, c / n if n else 0, c * 100 / tot, l))
