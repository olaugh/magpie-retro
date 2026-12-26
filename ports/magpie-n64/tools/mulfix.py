#!/usr/bin/env python3
"""mulfix.py FILE.s: the VR4300's first versions give a wrong product when a multiplication of the FPU is followed at once by another multiplication (GCC's -mfix4300): a nop between them"""
import sys
p = sys.argv[1]; o = []; was = 0; n = 0
for l in open(p):
    t = l.strip()
    if t and not t.startswith(('.', '#', '//')) and not t.endswith(':'):
        op = t.split()[0]; mul = op in ('mul.s', 'mul.d', 'mult', 'multu', 'dmult', 'dmultu')
        if mul and was: o.append('\tnop\n'); n += 1
        was = op in ('mul.s', 'mul.d')
    o.append(l)
if n: open(p, 'w').writelines(o)
