#!/usr/bin/env python3
"""mkfnt.py SCREENDIR OUT.C OUT.FNT [NOWEIGHTS]: takes the bitmaps out of screen/fonts.c into a file, one block for each mode with the fonts screen/layout.c gives it, so that only the mode in use
has them in memory; OUT.C has the fonts' measures and where the bits are"""
import sys,re
d=sys.argv[1]; s=open(d+'/fonts.c').read(); lay=open(d+'/layout.c').read(); lay=lay[:lay.index('#ifdef BIGMODES')]
bits={m[1]:bytes(int(x,0) for x in re.findall(r'0x[0-9A-Fa-f]+|\b\d+\b',re.sub(r'/\*.*?\*/','',m[3],flags=re.S))) for m in re.finditer(r'static const u8 VDATA (\w+)_b\[(\d+)\] = \{(.*?)\};',s,re.S)}
siz={m[1]:int(m[2]) for m in re.finditer(r'static const u8 VDATA (\w+)_b\[(\d+)\]',s)}; meas={m[1]:m[2] for m in re.finditer(r'const Font VDATA (\w+) = \{(.*?), \w+_b\};',s)}
modes=[[f.strip() for f in m[2].split(',')] for m in re.finditer(r'\b([FG])\((f_[^)]*)\)',lay)]; assert len(modes)==5,modes
if 'NOWEIGHTS' not in sys.argv[4:]:        # the second weight for plays without brackets, W2 or W3 of the same line
    lines=[l for l in lay.split('\n') if re.search(r'\b[FG]\(f_',l)]; [m.extend(f.strip() for f in w[1].split(',')) for m,l in zip(modes,lines) for w in [re.search(r'\bW[23]\((f_[^)]*)\)',l)] if w]
for i in (0,1): modes[i].append('f_thin320')      # panel.c's, where a line has little room
used=[]; at=[0]; blob=b''; tab=[]
for i,m in enumerate(modes):
    m=list(dict.fromkeys(m)); o=0
    for f in m:
        assert len(bits[f])==siz[f],(f,len(bits[f]),siz[f]); tab.append((i,f,o)); blob+=bits[f]; o+=siz[f]; used+=[f] if f not in used else []
    at.append(len(blob))
open(sys.argv[3],'wb').write(blob)
c='/* made by tools/mkfnt.py */\n#include <dos.h>\ntypedef unsigned char u8; typedef unsigned short u16; typedef struct { u8 w, h, stride, first, n, size, stem; const u8 __far *bits; } Font;\n'
for f in used: c+='Font __far %s = {%s, 0};\n'%(f,meas[f])
c+='const u16 fontsat[6] = {%s};\nstatic const struct { u8 mode; Font __far *f; u16 at; } tab[%d] = {%s};\n'%(', '.join(map(str,at)),len(tab),', '.join('{%d, &%s, %d}'%t for t in tab))
c+='void fonts_set(u8 m, u16 seg) { u8 i; for (i = 0; i < %d; i++) if (tab[i].mode == m) tab[i].f->bits = (const u8 __far *)MK_FP(seg, tab[i].at); }\n'%len(tab)
open(sys.argv[2],'w').write(c); print('fonts by mode:',[at[i+1]-at[i] for i in range(5)])
