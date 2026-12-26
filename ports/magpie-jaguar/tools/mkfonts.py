# mkfonts.py common/rackfont.c OUT.c: the consoles' rack letters, 14 high, as a font of screen/vid.h's kind
import re, sys
t = open(sys.argv[1]).read(); v = [int(x) for x in re.findall(r'\d+', t[t.index('{') + 1:t.index('}')])]; o = []
for g in range(27):
    a = v[g * 28:g * 28 + 28]
    for r in range(14): o += [a[r], a[r + 14]]
open(sys.argv[2], 'w').write('/* made by tools/mkfonts.py */\n#include "vid.h"\nstatic const u8 b[%d] = {%s};\nconst Font f_rackjag = {13, 14, 2, 64, 27, 28, 1, b};\n' % (len(o), ','.join(map(str, o))))
