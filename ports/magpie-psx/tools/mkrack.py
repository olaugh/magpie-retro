#!/usr/bin/env python3
"""psx/rackdat.h: the rack's outline as t3.c of the Nintendo 64 version works it out in floating point at every drawing: where each point of it is on the screen at its left and right end, and how its wood is lit there (128: as the texture has it). The PlayStation has no such arithmetic, and the rack never moves"""
import math, os
RX, RY = 64, 399; RY0 = RY - 8; RX0 = RX - 11; RX1 = RX + 6 * 40 + 38 + 11; CX, CY, D = (RX0 + RX1) / 2, RY + 20 - 300, 600; EDGE = 20; ROUND, GLEAM = 1.7, .45; WOOD = (150, 92, 50)
crest = [(0, -4), (0, 1), (1, 4), (3, 6), (5, 5), (6, 2), (7, 0)]; back = [(7, 0), (24, -2), (47, -4)]; lip = [(41, 6), (42, 10), (44, 13), (46, 13), (49, 11), (52, 8), (55, 4), (57, 0)]
def see(x, y, z): k = D / (D - z); return round(EDGE + CX + (x - CX) * k), round(EDGE + CY + (y - CY) * k)
def lit(c, l):
    r, g, b = (v * l for v in c)
    if l < 1: g *= 1 - (1 - l) * .14; b *= 1 - (1 - l) * .30
    return [min(255, round(min(v, 255) * 128 / 200)) for v in (r, g, b)]          # the texture's brightest is 255, its middle about 200
def sweep(o, x0, x1, gain, last):
    n = len(o); ny = []; nz = []; R = []
    for i in range(n - 1): dy = o[i + 1][0] - o[i][0]; dz = o[i + 1][1] - o[i][1]; g = math.hypot(dy, dz); ny.append(-dz / g); nz.append(dy / g)
    ny.append(ny[-1]); nz.append(nz[-1])
    for i in range(n):
        for k in (0, 1):
            p = i - 1 if i else 0; a = (ny[i] + ny[p]) / 2; b = (nz[i] + nz[p]) / 2; l = .42 + .72 * (b * .72 - a * .69); h = (b * .93 - a * .37) ** 8; l = (1 + (l - 1) * ROUND + h * h * GLEAM) * gain * (.90 if k else 1.06)
            x, y = see(x1 if k else x0, RY0 + o[i][0], o[i][1])
            if i == n - 1: l *= last
            R.append((x, y, *lit(WOOD, max(l, 0)), int(o[i][0] + o[i][1] * .5 + 16) & 31))
    return R
out = open(os.path.dirname(os.path.abspath(__file__)) + '/../psx/rackdat.h', 'w'); out.write('/* made by tools/mkrack.py: x, y, red, green, blue, the row of the wood; left and right end in turn */\n')
for n, a in (('back_', sweep(back, RX0, RX1, .84, .3)), ('crest', sweep(crest, RX0, RX1, 1.05, 1)), ('lip', sweep(lip, RX0 - 1, RX1 + 1, 1.05, .8))): out.write('static const s16 %s[%d][6] = {%s};\n' % (n, len(a), ', '.join('{%s}' % ', '.join(map(str, v)) for v in a)))
