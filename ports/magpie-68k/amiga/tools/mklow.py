#!/usr/bin/env python3
"""small letters for the tiles of blanks, in the four Amiga sizes, and the letters of the dragged tile: writes src/low.c. The shapes are drawn by tools/draw/mkfonts.py (lower(), glyph()),
which is only read; the letters it draws less well at a size are given by hand below."""
import os,sys
H=os.path.dirname(os.path.abspath(__file__)); D=H+'/../../tools/draw/mkfonts.py'
src=open(D).read(); src=src[:src.index("if __name__")] if "if __name__" in src else src
g={'__file__':os.path.abspath(D),'__name__':'mkfonts'}; exec(compile(src,D,'exec'),g)
lower,glyph,A=g['lower'],g['glyph'],g['A']
# name, widest, height above the line, below it, strokes, pixel, columns of the font
S=[('f_lowpal',14,10,2,3,2,A['pal'],18),('f_low640',14,8,2,2,1,A['ntsc'],17),('f_lowpalace',12,17,5,3,3,A['palace'],18),('f_lowntlace',13,14,4,3,2,A['ntlace'],19)]
HAND={}
out=['/* made by tools/mklow.py: do not edit */','#include "draw.h"','#include "low.h"']
def width(ch,w,sx):
    k=dict(i=.0,l=.0,j=.45,f=.7,t=.7,r=.7,m=1.35,w=1.35).get(ch,1); return max(sx,int(w*k*.86+.5))
def clean(r):
    n=max((len(x.rstrip('.')) for x in r),default=0); l=min((len(x)-len(x.lstrip('.')) for x in r if '#' in x),default=0); return [x[l:n] for x in r]
sheet=[]
for name,w,h,d,sx,sy,a,W in S:
    gl=[]
    for i in range(26):
        c=chr(97+i); u=width(c,w,sx)
        if c in 'il': u=sx+4
        if c=='j': u=sx*2+3
        if c=='m': u+=(u-3*sx)%2; r=lower(c,u,h,sx,sy,a,d).rows()
        else:
            if (u-sx)%2 and c in 'tfvwxil': u+=1
            r=lower(c,u,h,sx,sy,a,d).rows()
        r=HAND.get((name,c),clean(r)); k=len(r[0]); assert k<=W,(name,c,k); l=(W-k)//2; gl.append([('.'*l+x+'.'*W)[:W] for x in r]); assert len(r)==h+d
    n=(W+15)//16*2; b=[]
    for q in [['.'*W]*(h+d)]+gl:
        for x in q: v=int((x+'.'*32)[:n*8].replace('.','0').replace('#','1'),2); b+=list(v.to_bytes(n,'big'))
    out.append('static const u8 %s_b[%d] __attribute__((aligned(4))) = {%s};\nconst Font %s = {%d, %d, %d, 96, 27, 1, %d, %s_b};'%(name,len(b),','.join(map(str,b)),name,W,h+d,n,n*(h+d),name)); sheet.append(gl)
c5=g['carr']('font.c','font58'); out.append('const u8 f_ghost[27 * 7] = {%s};'%','.join(str(v) for k in [31]+list(range(33,59)) for v in c5[k*8:k*8+7]))
open(H+'/../src/low.c','w').write('\n'.join(out)+'\n')
if '-p' in sys.argv:
    for gl in sheet:
        for a in range(0,26,9):
            for y in range(len(gl[0])): print(' '.join(q[y] for q in gl[a:a+9]))
            print()
