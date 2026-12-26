# fonts2.py: what the game needs beside tools/fonts.py's letters, build/fonts2.c: tiles' small letters for blanks, the letters inside a blank's frame on the small board, and the clock's figures, whose points are lit by the palette (view.c, clock.inc)
import os,sys
D=os.path.dirname(os.path.abspath(__file__))+'/..'; os.chdir(D); sys.path.insert(0,'tools')
import art256 as A
LOW='''
a ...... ...... ...... .####. ....## .##### ##..## ##..## ##..## .#####
b ##.... ##.... ##.... #####. ##..## ##..## ##..## ##..## ##..## #####.
c ...... ...... ...... .####. ##..## ##.... ##.... ##.... ##..## .####.
d ....## ....## ....## .##### ##..## ##..## ##..## ##..## ##..## .#####
e ...... ...... ...... .####. ##..## ##..## ###### ##.... ##..## .####.
f ..###. .##... .##... #####. .##... .##... .##... .##... .##... .##...
g ...... ...... .##### ##..## ##..## ##..## .##### ....## ##..## .####.
h ##.... ##.... ##.... #####. ##..## ##..## ##..## ##..## ##..## ##..##
i ..##.. ..##.. ...... ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##..
j ....## ....## ...... ....## ....## ....## ....## ....## ##..## .####.
k ##.... ##.... ##.... ##..## ##.##. ####.. ###... ####.. ##.##. ##..##
l ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##.. ..##..
m ....... ....... ....... ######. ##.#.## ##.#.## ##.#.## ##.#.## ##.#.## ##.#.##
n ...... ...... ...... #####. ##..## ##..## ##..## ##..## ##..## ##..##
o ...... ...... ...... .####. ##..## ##..## ##..## ##..## ##..## .####.
p ...... ...... #####. ##..## ##..## ##..## #####. ##.... ##.... ##....
q ...... ...... .##### ##..## ##..## ##..## .##### ....## ....## ....##
r ...... ...... ...... ##.### ###... ##.... ##.... ##.... ##.... ##....
s ...... ...... ...... .##### ##.... ##.... .####. ....## ....## #####.
t .##... .##... .##... #####. .##... .##... .##... .##... .##... ..###.
u ...... ...... ...... ##..## ##..## ##..## ##..## ##..## ##..## .#####
v ...... ...... ...... ##..## ##..## ##..## ##..## .####. .####. ..##..
w ....... ....... ....... ##.#.## ##.#.## ##.#.## ##.#.## ##.#.## ####### .##.##.
x ...... ...... ...... ##..## ##..## .####. ..##.. .####. ##..## ##..##
y ...... ...... ##..## ##..## ##..## ##..## .##### ....## ##..## .####.
z ...... ...... ...... ###### ....## ...##. ..##.. .##... ##.... ######
'''
CK='''
0 .####. ##..## ##..## ##..## ##..## ##..## .####.
1 ..##.. .###.. ..##.. ..##.. ..##.. ..##.. ..##..
2 .####. ##..## ....## .####. ##.... ##.... ######
3 .####. ##..## ....## ..###. ....## ##..## .####.
4 ##..## ##..## ##..## ###### ....## ....## ....##
5 ###### ##.... #####. ....## ....## ##..## .####.
6 .####. ##..## ##.... #####. ##..## ##..## .####.
7 ###### ....## ...##. ..##.. ..##.. ..##.. ..##..
8 .####. ##..## ##..## .####. ##..## ##..## .####.
9 .####. ##..## ##..## .##### ....## ##..## .####.
'''
def arr(n,rows): return 'const u8 %s[%d] = {\n'%(n,sum(map(len,rows)))+''.join(' '+','.join(map(str,r))+',\n' for r in rows)+'};\n'
low=A.load(LOW,10); ck=A.load(CK,7); g={l.split()[0]:l.split()[1:] for l in CK.strip().split('\n')}
s='/* made by game/fonts2.py */\n#include "engine.h"\n'+arr('tlc',[[0]*10]+[low[chr(97+i)][1] for i in range(26)])+arr('tls',[[0]*6]+[A.S[c][1] for c in A.AZ])+arr('ckf',[ck[str(d)][1] for d in range(10)])
# the points of a figure that are lit in the same figures are one kind, with a color of its own: rows 0 to 2 lie in the upper cell, 3 to 6 in the lower one
inc='; made by game/fonts2.py: by figure (10: none) and half, which kinds are lit, from bit 0\n'; pat=[]; lit=[]
for rows in (range(0,3),range(3,7)):
    k={}
    for y in rows:
        for x in range(6):
            v=tuple(g[str(d)][y][x]=='#' for d in range(10))
            if any(v): k.setdefault(v,[]).append((x,y))
    k=sorted(k.items()); assert len(k)<=12,len(k); lit.append([sum(1<<i for i,(v,_) in enumerate(k) if v[d]) for d in range(10)]+[0])
    pat.append([[sum(0x80>>x for x,y in k[i][1] if y==r) if i<len(k) else 0 for r in range(rows[0],rows[0]+4)] for i in range(12)]); print(len(k),'kinds of points')
s+=arr('ckp',[r for h in pat for r in h])         # 2 halves of 12 kinds of 4 rows
open('build/fonts2.c','w').write(s); open('build/ckfont.inc','w').write(inc+'cklit:\n'+''.join('        .word %d, %d\n'%(lit[0][d],lit[1][d]) for d in range(11)))
# the close letters: a small l like a capital I in hIGHVEl(D), so it gets a foot. build/fonts1.c is build/fonts.c with that
import re
s=open('build/fonts.c').read(); k=ord('l')-32
def patch(s,n,at,v):
    m=re.search(r'(const u8 %s\[[^\]]*\]\s*=\s*\{)(.*?)(\})'%n,s,re.S); a=[x.strip() for x in m[2].split(',') if x.strip()]; a[at]=str(v); return s[:m.start()]+m[1]+','.join(a)+m[3]+s[m.end():]
s=patch(s,'txb',k*8+6,0xC0); s=patch(s,'txbw',k,3); open('build/fonts1.c','w').write(s)
