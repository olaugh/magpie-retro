"""The smooth shapes: text art in ../gray, a file for each size. As in ../bits (see bits.py), but a character is a level:
   . is the ground, 1 to 9 and a to e are the 14 levels between, # is full ink. The first line of a shape is its name, and may add
   below N    the last N rows lie under the baseline
   move N     N pixels to the right of the place that placing by rule gives (left if negative)
An empty line ends a shape; a line that begins with "// " is a remark."""
import os
HERE = os.path.dirname(os.path.abspath(__file__)) + '/../gray/'
CHARS = '.123456789abcde#'
LEVEL = {c: i for i, c in enumerate(CHARS)}

class Art:
    def __init__(s, name, rows, below=0, move=0): s.name = name; s.rows = rows; s.below = below; s.move = move; s.w = len(rows[0]); s.h = len(rows); s.top = s.h - below; s.m = [[LEVEL[c] for c in r] for r in rows]

def load(file, where=HERE):
    out = {}; part = []
    for l in open(where + file, encoding='utf-8').read().split('\n') + ['']:
        l = l.rstrip()
        if l.startswith('// '): continue
        if l: part.append(l); continue
        if not part: continue
        f = part[0].split(); name = f[0]; rows = part[1:]; part = []
        assert rows and len({len(r) for r in rows}) == 1 and set(''.join(rows)) <= set(CHARS), '%s: %s: no rows, rows of different width, or a strange character' % (file, name)
        assert name not in out, '%s: %s twice' % (file, name)
        out[name] = Art(name, rows, **{f[i]: int(f[i + 1]) for i in range(1, len(f), 2)})
    return out
def text(name, m, below=0, move=0):
    """one shape as text"""
    return name + (' below %d' % below if below else '') + (' move %d' % move if move else '') + '\n' + '\n'.join(''.join(CHARS[v] for v in r) for r in m) + '\n'
