#!/usr/bin/env python3
"""hilo.py FILE.s: MIPS I wants two instructions between mfhi/mflo and the next multiplication or division (the result read is not sure else). clang does not see to it: nops go in"""
import sys, re
L = open(sys.argv[1]).read().split('\n')
W = {'mult', 'multu', 'div', 'divu', 'mthi', 'mtlo'}
J = re.compile(r'^\t(b\w*|j\w*)\s')
def ins(s): return re.match(r'^\t([a-z][\w.]*)(\s|$)', s)
out = []; since = 9
for l in L:
    m = ins(l)
    if not m:
        out.append(l); continue
    o = m.group(1)
    if o in W and since < 2:
        at = len(out); j = at - 1
        while j >= 0 and not ins(out[j]): j -= 1
        if j >= 0 and J.match(out[j]): at = j      # in a branch's slot: before the branch
        out[at:at] = ['\tnop'] * (2 - since)
    out.append(l); since = 0 if o in ('mfhi', 'mflo') else since + 1
# a load in the slot after a branch, and what it brought used by the first instruction there: a nop before that one
loads = {'lb', 'lbu', 'lh', 'lhu', 'lw', 'mfc0', 'mfc2', 'cfc2'}; stores = {'sb', 'sh', 'sw', 'swl', 'swr', 'mult', 'multu', 'jr', 'jalr', 'mtc0', 'mthi', 'mtlo', 'mtc2', 'ctc2'}
def nexti(i):
    while i < len(out) and not ins(out[i]): i += 1
    return i
def uses(l, r):
    a = l.split('#')[0].split(None, 1); regs = re.findall(r'\$\w+', a[1]) if len(a) > 1 else []
    if a[0] in stores or a[0][0] == 'b' or a[0] in ('div', 'divu', 'lwl', 'lwr'): return r in regs
    return r in regs[1:]
labels = {l[:-1]: i for i, l in enumerate(out) if re.match(r'^[$\w.]+:$', l)}; need = set()
for i, l in enumerate(out):
    if not J.match(l) or not ins(l): continue
    k = nexti(i + 1)
    if k >= len(out) or ins(out[k]).group(1) not in loads: continue
    r = re.findall(r'\$\w+', out[k])[0]; t = l.split('#')[0].split(',')[-1].split()[-1]; at = [nexti(labels[t])] if t in labels else []
    if ins(l).group(1) not in ('b', 'j', 'jr'): at.append(nexti(k + 1))
    for q in at:
        if q < len(out) and uses(out[q], r): need.add(q)
for q in sorted(need, reverse=True): out.insert(q, '\tnop')
open(sys.argv[1], 'w').write('\n'.join(out))
