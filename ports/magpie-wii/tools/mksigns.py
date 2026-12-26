#!/usr/bin/env python3
"""wii/signs.h: the buttons for the panel's hints, twice: 13 x 13 dots for a 4:3 picture, 11 x 13 for a 16:9 one, whose dots are wider, so that both are round on the television."""
import os
H = os.path.dirname(os.path.abspath(__file__))
L = {'A': '..#..|.###.|.#.#.|##.##|#####|#...#|#...#', 'B': '####.|#..##|#..##|####.|#..##|#..##|####.', 'X': '##.##|##.##|.###.|..#..|.###.|##.##|##.##', 'Y': '##.##|##.##|##.##|.###.|..#..|..#..|..#..', 'Z': '#####|...##|..##.|.##..|##...|##...|#####', 'L': '##...|##...|##...|##...|##...|##...|#####', 'R': '####.|##.##|##.##|####.|####.|##.##|##.##',
     '1': '.##.|###.|.##.|.##.|.##.|.##.|####', '2': '.###.|##.##|...##|..##.|.##..|##...|#####', '+': '.......|...#...|...#...|.#####.|...#...|...#...|.......', '-': '.......|.......|.......|.#####.|.......|.......|.......'}
UP = '...#...|..###..|.#####.|#######|..###..|..###..|..###..'.split('|'); DOWN = UP[::-1]; LEFT = [''.join(UP[x][y] for x in range(7)) for y in range(7)]; RIGHT = [r[::-1] for r in LEFT]
def sign(rows, round_, W):
    c = (W - 1) / 2; m = [[((x - c) * 6 / c) ** 2 + (y - 6) ** 2 <= 41 if round_ else not ((x in (0, W - 1)) and (y in (0, 12))) for x in range(W)] for y in range(13)]; w = len(rows[0]); x0 = (W - w) // 2
    for y, r in enumerate(rows):
        for x, ch in enumerate(r):
            if ch == '#': m[3 + y][x0 + x] = False
    return [sum(v << (15 - i) for i, v in enumerate(r)) for r in m]
def all_(W): return [sign(L[c].split('|'), 1, W) for c in 'ABXY'] + [sign(a, 1, W) for a in (UP, DOWN, LEFT, RIGHT)] + [sign(L[c].split('|'), 0, W) for c in 'ZLR'] + [sign(L[c].split('|'), 1, W) for c in '12+-']
s = [all_(11), all_(13)]
open(H + '/../wii/signs.h', 'w').write('/* made by tools/mksigns.py: A, B, X, Y, arrows up, down, left, right, Z, L, R, 1, 2, +, -; for 16:9, then for 4:3 */\n' + ',\n'.join('{' + ',\n'.join('{' + ', '.join('0x%04X' % v for v in q) + '}' for q in t) + '}' for t in s) + '\n')
for W, t in zip((11, 13), s):
    for a in range(13): print(' '.join(''.join('.#'[q[a] >> (15 - x) & 1] for x in range(W)) for q in t))
