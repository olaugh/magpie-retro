#!/usr/bin/env python3
"""gc/signs.h: the pad's buttons for the panel's hints, 13 x 13 dots: round for A, B, X, Y and the C stick, whose arrow is left out of the disc, and with cut corners for Z, L and R."""
import os
H = os.path.dirname(os.path.abspath(__file__))
L = {'A': '..#..|.###.|.#.#.|##.##|#####|#...#|#...#', 'B': '####.|#..##|#..##|####.|#..##|#..##|####.', 'X': '##.##|##.##|.###.|..#..|.###.|##.##|##.##', 'Y': '##.##|##.##|##.##|.###.|..#..|..#..|..#..', 'Z': '#####|...##|..##.|.##..|##...|##...|#####', 'L': '##...|##...|##...|##...|##...|##...|#####', 'R': '####.|##.##|##.##|####.|####.|##.##|##.##'}
UP = '...#...|..###..|.#####.|#######|..###..|..###..|..###..'.split('|'); DOWN = UP[::-1]; LEFT = [''.join(UP[x][y] for x in range(7)) for y in range(7)]; RIGHT = [r[::-1] for r in LEFT]
def sign(rows, round_):
    m = [[(x - 6) ** 2 + (y - 6) ** 2 <= 41 if round_ else not ((x in (0, 12)) and (y in (0, 12))) for x in range(13)] for y in range(13)]; w = len(rows[0]); x0 = (13 - w) // 2
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c == '#': m[3 + y][x0 + x] = False
    return [sum(v << (15 - i) for i, v in enumerate(r)) for r in m]
out = [sign(L['A'].split('|'), 1), sign(L['B'].split('|'), 1), sign(L['X'].split('|'), 1), sign(L['Y'].split('|'), 1)] + [sign(a, 1) for a in (UP, DOWN, LEFT, RIGHT)] + [sign(L[c].split('|'), 0) for c in 'ZLR']
open(H + '/../gc/signs.h', 'w').write('/* made by tools/mksigns.py: A, B, X, Y, C stick up, down, left, right, Z, L, R */\n' + ',\n'.join('{' + ', '.join('0x%04X' % v for v in s) + '}' for s in out) + '\n')
for a in range(13): print(' '.join(''.join('.#'[s[a] >> (15 - x) & 1] for x in range(13)) for s in out))
