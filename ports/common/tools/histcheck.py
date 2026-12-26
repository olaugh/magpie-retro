# histcheck.py MID.ppm: the Game Boy's move list, 14 turns in: every row must show a play's words, or be the second row of a play that is too long: then it has the score, in the color of the row above, while the next play is the other player's and has another color; and the rows must not all look alike
import sys
p = open(sys.argv[1], 'rb').read()[-69120:]; at = lambda x, y: p[(y * 160 + x) * 3:(y * 160 + x) * 3 + 3]; rows = []
bg = max((l := [at(x, y) for y in range(35, 115) for x in range(122, 148)]), key=l.count)
for r in range(11): rows.append(tuple(at(x, y) != bg for y in range(36 + 7 * r, 41 + 7 * r) for x in range(122, 148)))
def ink(r, a, b): l = [at(x, y) for y in range(36 + 7 * r, 41 + 7 * r) for x in range(a, b) if at(x, y) != bg]; return max(l, key=l.count) if l else None
empty = sum(not any(q) and not (r and any(rows[r - 1]) and ink(r, 149, 159) and ink(r, 149, 159) == ink(r - 1, 122, 148)) for r, q in enumerate(rows)); bad = empty > 0 or len(set(rows)) < 4
print('the move list: %s (%d rows without words, %d different)' % ('WRONG' if bad else 'shown', empty, len(set(rows)))); sys.exit(bad)
