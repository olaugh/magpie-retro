#!/usr/bin/env python3
"""psx/signs.h: the pad's buttons for the panel's hints and the tiles, 13 dots high: a dark disc with the sign in its color for the four at the right, the four arrows, and a plate with letters for L1, R1, L2, R2, START and SELECT"""
import os
H = os.path.dirname(os.path.abspath(__file__))
X = ['##...##', '###.###', '.#####.', '..###..', '.#####.', '###.###', '##...##']; O = ['..###..', '.#####.', '##...##', '##...##', '##...##', '.#####.', '..###..']
SQ = ['#######', '#######', '##...##', '##...##', '##...##', '#######', '#######']; TRI = ['...#...', '..###..', '..###..', '.##.##.', '.##.##.', '#######', '#######']
UP = ['...#...', '..###..', '.#####.', '#######', '..###..', '..###..', '..###..']; DOWN = UP[::-1]; LEFT = [''.join(UP[x][y] for x in range(7)) for y in range(7)]; RIGHT = [r[::-1] for r in LEFT]
F = {'L': '#..|#..|#..|#..|#..|#..|###', 'R': '##.|#.#|#.#|##.|##.|#.#|#.#', '1': '.#.|##.|.#.|.#.|.#.|.#.|.#.', '2': '##.|..#|..#|.#.|#..|#..|###', 'S': '.##|#..|#..|.#.|..#|..#|##.', 'T': '###|.#.|.#.|.#.|.#.|.#.|.#.', 'A': '.#.|#.#|#.#|###|#.#|#.#|#.#', 'E': '###|#..|#..|##.|#..|#..|###', 'C': '.##|#..|#..|#..|#..|#..|.##'}
def word(w): g = [F[c].split('|') for c in w]; return ['.'.join(q[y] for q in g) for y in range(7)]
def sign(rows, col, round_):
    n = len(rows[0]); w = 13 if n <= 7 else n + 4; x0 = (w - n) // 2; d = []; s = []
    for y in range(13):
        d.append(sum(1 << (31 - x) for x in range(w) if ((x - 6) ** 2 + (y - 6) ** 2 <= 41 if round_ else not (x in (0, w - 1) and y in (0, 12)))))
        s.append(sum(1 << (31 - x0 - x) for x, c in enumerate(rows[y - 3]) if c == '#') if 3 <= y < 10 else 0)
    return w, col, d, s
S = [sign(X, 3, 1), sign(O, 4, 1), sign(SQ, 5, 1), sign(TRI, 6, 1)] + [sign(word(w), 7, 0) for w in ('L1', 'R1', 'L2', 'R2', 'START', 'SELECT')] + [sign(a, 7, 1) for a in (UP, DOWN, LEFT, RIGHT)]
open(H + '/../psx/signs.h', 'w').write('/* made by tools/mksigns.py: width, color, plate, sign: cross, circle, square, triangle, L1, R1, L2, R2, START, SELECT, up, down, left, right */\n' + ',\n'.join('{%d, %d, {%s}, {%s}}' % (w, c, ', '.join('0x%08X' % v for v in d), ', '.join('0x%08X' % v for v in s)) for w, c, d, s in S) + '\n')
if __name__ == '__main__':
    for y in range(13): print(' '.join(''.join('o' if s[y] >> (31 - x) & 1 else '#' if d[y] >> (31 - x) & 1 else '.' for x in range(w)) for w, c, d, s in S))
