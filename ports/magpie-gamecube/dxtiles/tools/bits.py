"""The one-bit shapes: text art in ../bits, a file for each size. A line of # and . is a row; the line before the first row is the shape's name, and may add
   below N    the last N rows lie under the baseline
   move N     N pixels to the right of the place that placing by rule gives (left if negative)
An empty line ends a shape; a line that begins with "// " is a remark."""
import os
HERE = os.path.dirname(os.path.abspath(__file__)) + '/../bits/'

class Art:
    def __init__(s, name, rows, below=0, move=0): s.name = name; s.rows = rows; s.below = below; s.move = move; s.w = len(rows[0]); s.h = len(rows); s.top = s.h - below

def load(file, where=HERE):
    out = {}; name = None; rows = []; opt = {}
    def end():
        nonlocal rows
        if name is None: assert not rows, file + ': rows without a name: ' + rows[0]; return
        assert rows and len({len(r) for r in rows}) == 1, '%s: %s: rows of different width, or none' % (file, name)
        assert name not in out, '%s: %s twice' % (file, name)
        out[name] = Art(name, rows, **opt); rows = []
    for l in open(where + file, encoding='utf-8').read().split('\n') + ['']:
        l = l.rstrip()
        if l.startswith('// '): continue
        if not l:
            end(); name = None; continue
        if set(l) <= {'#', '.'}: rows.append(l); continue
        assert not rows, '%s: a name among the rows: %s' % (file, l)
        f = l.split(); name = f[0]; opt = {f[i]: int(f[i + 1]) for i in range(1, len(f), 2)}
    return out
