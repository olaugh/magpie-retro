#!/usr/bin/env python3
"""A copy of tools/draw/mkfonts.py (24 December 2026): only the ST's fonts, with small letters for blanks (f_low*), the labels of premium squares drawn whole with
a wide W (f_lab*), and four arrows at { | } ~ in the panel's letters.
Draws every font of the ST and Amiga screens, each for its own size and pixel shape: writes fonts.c and fonts.h, and with an argument a preview picture.
A copy of magpie-dos/tools/mkfonts.py (24 December 2026) with its own list of fonts (build), even row lengths and other output (write).
A letter is made of bars, round corners and diagonals whose strokes have whole widths: sx pixels for an upright stroke, sy for a flat one,
chosen for each mode so that both look the same on a 4:3 monitor. Nothing is stretched or thresholded from another size.
The two smallest alphabets are drawn by hand (common/font.c and tilefont.c are read for CGA 320x200, SMALL below for CGA 640x200)."""
import os,sys,re,zlib,struct
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=HERE+'/fonts.c'
COMMON=os.environ.get('COMMON','/private/tmp/claude-501/m68k-next/common')
SS=8
class G:
    """a glyph being drawn: w x h pixels, strokes sx, sy; a = width of a pixel over its height"""
    def __init__(s,w,h,sx,sy,a): s.w,s.h,s.sx,s.sy,s.a=w,h,sx,sy,a; s.p=[[0]*w for _ in range(h)]
    def set(s,x,y,v=1):
        if 0<=x<s.w and 0<=y<s.h: s.p[y][x]=v
    def box(s,x0,y0,x1,y1,v=1):
        for y in range(max(0,y0),min(s.h,y1)):
            for x in range(max(0,x0),min(s.w,x1)): s.p[y][x]=v
    def V(s,x,y0,y1): s.box(x,y0,x+s.sx,y1)
    def H(s,y,x0,x1): s.box(x0,y,x1,y+s.sy)
    def bowl(s,x0,y0,x1,y1,c='1111',k=1.0,sides='1111'):
        """a ring in the box; c: which corners are round (tl tr br bl), sides: top right bottom left drawn"""
        W,H=x1-x0,y1-y0; rx=min(W/2,W/2*k); ry=min(H/2,max(rx*s.a*1.05,s.sy+(.5 if H>6 else 0)))
        if rx*s.a>ry*1.05: rx=max(ry/s.a*1.0,min(rx,s.sx+1))
        ix,iy=max(rx-s.sx,.01),max(ry-s.sy,.01)
        def ins(px,py,o):     # inside the outer (o=0) or inner outline
            dx,dy=(s.sx,s.sy) if o else (0,0); qx,qy=(ix,iy) if o else (rx,ry)
            if not(x0+dx<=px<=x1-dx and y0+dy<=py<=y1-dy): return False
            left,top=px<(x0+x1)/2,py<(y0+y1)/2
            if c[(0 if left else 1) if top else (3 if left else 2)]=='0': return True
            ex=(x0+rx-px) if left else (px-(x1-rx)); ey=(y0+ry-py) if top else (py-(y1-ry))
            return ex<=0 or ey<=0 or (ex/qx)**2.15+(ey/qy)**2.15<=1
        for y in range(y0,y1):
            for x in range(x0,x1):
                n=0
                for j in range(SS):
                    for i in range(SS):
                        px,py=x+(i+.5)/SS,y+(j+.5)/SS; n+=ins(px,py,0) and not ins(px,py,1)
                if n*2>=SS*SS:
                    fx,fy=x-x0,y-y0
                    if sides[0]=='0' and fy<s.sy and rx<=fx<W-rx: continue
                    if sides[1]=='0' and fx>=W-s.sx and ry<=fy<H-ry: continue
                    if sides[2]=='0' and fy>=H-s.sy and rx<=fx<W-rx: continue
                    if sides[3]=='0' and fx<s.sx and ry<=fy<H-ry: continue
                    s.set(x,y)
    def diag(s,x0,y0,x1,y1,mirror=False,hw=None):
        """a stroke whose left edge runs from x0 in row y0 to x1 in row y1-1; every row has the same width"""
        n=y1-y0-1; sl=(x1-x0)/max(n,1)
        if hw is None: hw=max(int(s.sx*(1+(sl*s.a)**2)**.5+.45),int(abs(sl)+.999))
        for r in range(n+1):
            b=int(x0+sl*r+.5+1e-6)
            for x in range(b,b+hw): s.set(x,y0+r); mirror and s.set(s.w-1-x,y0+r)
    def hw(s,dx,rows): sl=dx/max(rows-1,1); return max(int(s.sx*(1+(sl*s.a)**2)**.5+.45),int(abs(sl)+.999))
    def rows(s): return [''.join('.#'[v] for v in r) for r in s.p]
# widths, over the usual one
WID=dict(I=0,J=.8,E=.86,F=.82,L=.82,B=.95,P=.95,R=1,S=.95,T=1,M=1.2,W=1.45,K=1,Z=.95,Y=1.05,A=1.1,V=1.08,X=1.05,O=1.08,Q=1.08,G=1.05,C=1.02,U=1)
def par(w,sx): return w if (w-sx)%2==0 else w+1        # symmetric about its middle
def glyph(ch,w,h,sx,sy,a,mono=False,serif=False):
    """mono: all in the same width w (text); else each letter as wide as it likes to be"""
    small=w<9
    if not mono: w=max(sx,int(w*WID.get(ch,1)+.5))
    if ch in 'TIYVWMAX' and not mono: w=par(w,sx) if not(ch=='W' and w>=10) else w
    if ch=='I' and not mono: g=G(sx,h,sx,sy,a); g.V(0,0,h); return g
    g=G(w,h,sx,sy,a); ym=(h-sy)//2; R=w-sx; c=(w-sx)//2; B=h-sy
    if ch in 'EF':
        g.V(0,0,h); g.H(0,0,w); g.H(ym,0,w-max(1,w//8)); ch=='E' and g.H(B,0,w)
    elif ch=='L': g.V(0,0,h); g.H(B,0,w)
    elif ch=='H': g.V(0,0,h); g.V(R,0,h); g.H(ym,0,w)
    elif ch=='I':
        m=(w-sx)//2; e=min(m,max(1,(w-sx)//4+ (1 if w>6 else 0))); g.V(m,0,h); g.H(0,m-e,m+sx+e); g.H(B,m-e,m+sx+e)
    elif ch=='T':
        g.H(0,0,w); g.V(c,0,h)
        if (w-sx)%2: g.box(w-1,0,w,sy,0)
    elif ch=='J':
        t=int(h*.45); g.V(R,0,h-h//3); g.bowl(0,t if h>8 else t,w,h,'0011',1,'0110'); g.box(0,0,R,h-max(sy+1,int(h*.3)),0)
    elif ch=='U': g.V(0,0,h//2+1); g.V(R,0,h//2+1); g.bowl(0,-h,w,h,'0011')
    elif ch=='D': g.bowl(0,0,w,h,'0110',.9)
    elif ch in 'OQ':
        g.bowl(0,0,w,h)
        if ch=='Q':
            if small: g.box(R-sx,h-sy-2,R,h-sy-1); g.box(R-sx//2-(sx>1),h-sy-1,R+1,h-sy); g.box(R,h-1,w,h); g.box(R,h-sy-1,w,h-sy,1)
            else: k=max(3,h//4); g.diag(R-max(1,int((k-1)/a*.85))-sx//3,h-k,R,h)
    elif ch in 'CG':
        g.bowl(0,0,w,h); t=max(sy+1,int(h*.29+.5)); b=h-t
        g.box(w//2+sx if ch=='G' else w//2+(w-sx)%2,t,w,b,0)
        if ch=='G': y=ym+ (1 if h>8 else 0); g.H(y,w//2,w); g.box(R,y,w,h-max(sy,int(h*.2)))
    elif ch=='B':
        n=max(1,w//10) if w>=8 else 0; g.bowl(0,0,w-n,ym+sy,'0110',.8); g.bowl(0,ym,w,h,'0110',.8)
    elif ch in 'PR':
        y=h//2+ (1 if h>8 else 0); y=max(y,sy*2+1); g.bowl(0,0,w,y,'0110',.8); g.V(0,0,h)
        if ch=='R':
            if small: x=w//2-(sx>1); g.diag(x,y,R,h,hw=sx)
            else: x=int(w*.42); g.diag(x,y-sy,w-g.hw(R-x,h-y),h)
    elif ch=='S':
        n=ym+sy; T=G(w,h,sx,sy,a); T.bowl(0,0,w,n); t=max(sy+(h>8),int(h*.26+.5)); T.box(w//2,t if h>8 else sy+ (n>4),w,n-sy,0); T.box(R,n-sy-(1 if h>8 else 0),w,n,0) if h>8 else None
        for y in range(n-sy,n): T.box(w//2,y,w,y+1,0)
        U=G(w,h,sx,sy,a); U.bowl(0,ym,w,h); b=h-t; U.box(0,ym+sy,w//2,b if h>8 else h-sy-(n>4),0)
        for y in range(ym,ym+sy): U.box(0,y,w//2,y+1,0)
        for y in range(h):
            for x in range(w): g.p[y][x]=T.p[y][x]|U.p[y][x]
        g.box(w//2-sx//2-1,ym,w//2+sx//2+1,ym+sy)
    elif ch=='A':
        if small: g.bowl(0,0,w,h*2,'1100'); g.H(ym+(h>8),0,w)
        else:
            hw=g.hw((w-sx)/2,h); g.diag((w-hw)/2,0,0,h,True); y=int(h*.62); g.H(y,int(w*.2),w-int(w*.2))
    elif ch=='V':
        hw=g.hw((w-sx)/2,h); g.diag(0,0,(w-hw)/2,h,True)
        if small: g.p=[[0]*w for _ in range(h)]; k=h-max(2,h//3); g.V(0,0,k); g.V(R,0,k); g.diag(0,k-1,(w-sx)/2,h,True,sx)
    elif ch=='Y':
        k=h//2+(1 if h>8 else 0); hw=g.hw((w-sx)/2,k+1); g.diag(0,0,(w-hw)/2,k+1,True) if not small else (g.V(0,0,k-1-(h>8)),g.V(R,0,k-1-(h>8)),g.diag(0,k-2-(h>8),(w-sx)/2,k+1,True,sx)); g.V(c,k,h); (w-sx)%2 and g.box(c+sx,k,c+sx+1,h)
    elif ch=='X':
        if small: g.V(0,0,2); g.V(R,0,2); g.diag(0,1,R,h-1,True,sx); g.V(0,h-2,h); g.V(R,h-2,h)
        else: hw=g.hw(w-sx,h); g.diag(0,0,w-hw,h,True)
    elif ch=='K':
        if small: g.V(0,0,h); g.diag(R,0,sx,ym+1,hw=sx); g.diag(sx,ym,R,h,hw=sx)
        else:
            k=int(h*.6); hw=g.hw(w-sx,k); g.V(0,0,h); g.diag(w-hw,0,sx-hw//2,k)
            x=int(w*.3); y=int(k-1-(x-(sx-hw//2))/((w-hw)-(sx-hw//2))*(k-1)); hw2=g.hw(w-sx-x,h-y); g.diag(x,y,w-hw2,h); g.box(0,0,sx,h)
    elif ch=='N': g.V(0,0,h); g.V(R,0,h); hw=g.hw(w-sx,h) if not small else sx; g.diag(0,0,w-hw,h) if not small else g.diag(sx-1,1,R-sx+1,h-1,hw=sx)
    elif ch=='M' and small and sx==2:
        g.V(0,0,h); g.V(R,0,h); g.box(2,1,3,3); g.box(4,1,5,3); g.box(3,2,4,6)
    elif ch=='M':
        g.V(0,0,h); g.V(R,0,h); k=int(h*(.72 if not small else .6)); hw=g.hw((w-sx)/2,k); g.diag(0,0,(w-hw)/2,k,True) if not small else g.diag(sx-1,1,(w-sx)/2,k+1,True,sx)
    elif ch=='W' and w<11 and sx==2 and h>8:
        g.V(0,0,h); g.V(R,0,h); f=['##.#.##']*(h//2-1)+['#######','.##.##.'] if w<9 else ['##..#..##']*(h//2-3)+['##.###.##']*2+['####.####','.##...##.']
        for y,q in enumerate(f): [g.set(x,h-len(f)+y,int(v=='#')) for x,v in enumerate(q)]
    elif ch=='W':
        if small: g.V(0,0,h-1); g.V(R,0,h-1); k=int(h*.45); g.V(c,k,h-1); (w-sx)%2 and g.box(c+sx,k,c+sx+1,h-1); g.H(B,1,c); g.box(c+sx,B,w-1,h) ; g.box(c,h-1,c+sx,h,0)
        else:
            hw=g.hw(w/4,h); q=(w-hw)/4; g.diag(0,0,q,h,True,hw); g.diag(2*q,0,q,h,True,hw)
    elif ch=='Z': g.H(0,0,w); g.H(B,0,w); hw=max(g.hw(w-sx,h-2*sy+2),sx); g.diag(w-hw,sy-1 if sy==1 else sy,0,h-sy+(1 if sy==1 else 0))
    elif ch=='0': g.bowl(0,0,w,h,k=.95)
    elif ch=='1':
        x=(w-sx)//2+(1 if w>4 and not serif else 0); g.V(x,0,h); f=max(1,sx) if w>4 else 1; g.diag(x-f,max(1,int(f*a)),x,sy,hw=sx) if False else [g.box(x-i,sy//2+int(i*a),x+1,sy//2+int(i*a)+sy) for i in range(1,f+1)]
        if serif: g.H(B,x-sx+(sx>1)*0,x+2*sx)
    elif ch=='2':
        k=h//2; g.bowl(0,0,w,k+2 if h>8 else k+2); t=max(sy+1,int(h*.27)); g.box(0,t,w-sx,h,0); g.box(0,k,w,h,0)
        g.H(B,0,w); x0=R; g.diag(R,k,0,B+(sy==1),hw=max(sx,int((R)/max(1,B-k)+.99)) if w<6 else g.hw(R,B-k+1))
    elif ch=='3':
        n=ym+sy; g.bowl(0,0,w,n); g.bowl(0,ym,w,h); t=max(sy+(h>8),int(h*.24+.5)); g.box(0,t,w//2 if w>4 else R,h-t,0); g.H(ym,w//3 if w>3 else 0,w-(1 if w>4 else 0)); w>4 and g.box(w-1,ym,w,ym+sy,0)
    elif ch=='4':
        y=int(h*.62+.5); y=min(y,h-sy-1); x=R-max(0,w//7) if w>4 else R; g.V(x,0,h); g.H(y,0,w)
        g.diag(max(x-0,0),0,0,y+1,hw=sx) if w>4 else g.V(0,0,y)
    elif ch=='5':
        y=int(h*.38); g.H(0,0,w-(w>6)); g.V(0,0,y+sy); T=G(w,h,sx,sy,a); T.bowl(0,y,w,h); t=max(sy+(h>8),int(h*.24+.5)); T.box(0,y+sy,w//2 if w>4 else R,h-t,0); T.H(y,0,w//2)
        for q in range(h):
            for x in range(w): g.p[q][x]|=T.p[q][x]
    elif ch in '69':
        y=int(h*.4); T=G(w,h,sx,sy,a); T.bowl(0,0,w,h); t=max(sy+(h>8),int(h*.24+.5)); T.box(w//2 if w>4 else sx,t,w,h//2+1,0); T.box(w//2,h//2,w,h,0); T.bowl(0,y,w,h); g.p=T.p
        if ch=='9': g.p=[r[::-1] for r in g.p[::-1]]
    elif ch=='7':
        g.H(0,0,w); k=int(w*.3); g.diag(R,sy-(sy==1),k,h,hw=max(sx,g.hw(w-k-sx,h-sy) if w>8 else sx))
    elif ch=='8': n=ym+sy; e=1 if w>=9 else 0; g.bowl(e,0,w-e,n); g.bowl(0,ym,w,h)
    elif ch in '.,;:':
        d=max(sy,2) if h>8 else sy; dx=max(sx,int(d/a+.5) if h>8 else sx); x=(w-dx)//2; y=h-d
        if ch!=',' and ch!=';': g.box(x,y,x+dx,h)
        else: g.box(x,y-1,x+dx,h-1); g.box(x,h-1,x+max(1,dx-1),h)
        if ch in ':;': y=int(h*.35); g.box(x,y,x+dx,y+d)
    elif ch=='-': g.H(ym,w//8,w-w//8)
    elif ch=='+': e=int((w-sx)/2*a+.5); g.H(ym,0+(w-sx)%2,w); x=(w-sx+1)//2; g.V(x,max(0,ym-e),min(h,ym+sy+e))
    elif ch=='=': g.H(ym-sy-(h>8),0,w); g.H(ym+sy+(h>8),0,w)
    elif ch=='_': g.H(B,0,w)
    elif ch in '/\\': g.diag(w-sx,0,0,h,hw=max(sx,int((w-sx)/(h-1)+.99))); ch=='\\' and setattr(g,'p',[r[::-1] for r in g.p])
    elif ch in '()':
        k=max(2,min(w-1,sx+max(1,int(h*.18/a+.5)))); x=(w-k)//2; g.bowl(x,0,x+2*k,h,'1111',1); g.box(x+k,0,w,h,0)
        if ch==')': g.p=[r[::-1] for r in g.p]
    elif ch in "'\"":
        x=(w-sx)//2; n=max(2,h//4)
        if ch=="'": g.box(x,0,x+sx,n)
        else: g.box(x-sx+(sx>1)*0,0,x,n); g.box(x+sx-(sx>1)*0,0,x+2*sx,n)
    elif ch=='!': x=(w-sx)//2; g.V(x,0,h-2*sy-(h>8)); g.box(x,B-(sy==1 and h>8),x+sx,h)
    elif ch=='?':
        k=h//2+1; g.bowl(0,0,w,k+(h>8)); t=max(sy+1,int(h*.27)); g.box(0,t,w-sx,h,0); x=(w-sx)//2; g.box(0,k-1+(h>8),w,h,0); g.H(k-sy+(h>8),x,R); g.box(x,k-sy+(h>8),x+sx,h-2*sy-(h>8)+(h<=8)*0); g.box(x,B-(sy==1 and h>8),x+sx,h)
    elif ch=='%':
        dx=max(sx+1,w//3); dy=max(sy+1,int(dx*a+.5)); g.diag(w-sx,0,0,h,hw=max(sx-(sx>1),1)); g.box(0,0,dx,dy); g.box(w-dx,h-dy,w,h)
        if w>=9: [g.box(*q) for q in ((sx-1+0,sy-1+0,sx-1,sy-1),)]
    elif ch=='#': x=w//4; [g.box(q,0,q+max(1,sx-1),h) for q in (x,w-x-max(1,sx-1))]; g.H(int(h*.3),0,w); g.H(int(h*.62),0,w)
    elif ch=='*': m=(h-1)//2; g.H(m,0,w); r=min(m,w//2); [g.set((w-1)//2+i*s+o,m+j) for i in range(-r,r+1) for s in (1,-1) for o in range(max(1,sx-1)) for j in (int(i*a+(.5 if i>0 else -.5)),)]
    elif ch in '<>': g.diag(w-sx,0,0,ym+1); g.diag(0,ym,w-sx,h); ch=='>' and setattr(g,'p',[r[::-1] for r in g.p])
    elif ch=='$': return glyph('S',w,h,sx,sy,a,mono)
    elif ch=='&': return glyph('8',w,h,sx,sy,a,mono)
    elif ch=='@': g.bowl(0,0,w,h); g.box(w//2-1,h//3,w//2+1,h-h//3)
    return g
def lower(ch,w,h,sx,sy,a,d):
    """small letters: h + d rows, of which d hang below the line"""
    xh=max(5,int(h*.7+.5)); t=h-xh; H=h+d; g=G(w,H,sx,sy,a); R=w-sx; c=(w-sx)//2; m=t+(xh-sy)//2
    def put(q,dy): [g.set(x,y+dy) for y in range(q.h) for x in range(q.w) if q.p[y][x]]
    if ch in 'cosvwxz': put(glyph(ch.upper(),w,xh,sx,sy,a,True),t)
    elif ch=='a': y=t+max(sy+1,int(xh*.42)); g.bowl(0,t,w,h+xh,'0100'); g.box(0,t+sy,R,H,0); g.box(0,t,1,t+sy,0); g.box(0,h,w,H,0); g.V(R,t+xh//3,h); g.bowl(0,y,w+0,h,'1001')
    elif ch in 'bpdq': g.bowl(0,t,w,h); g.V(0,0 if ch in 'bd' else t,h if ch in 'bd' else H); ch in 'dq' and setattr(g,'p',[r[::-1] for r in g.p])
    elif ch=='e': g.bowl(0,t,w,h); g.H(m,0,w); g.box(w//2,m+sy,w,h-sy,0); 
    elif ch=='f': g.V(c,sy,h); g.bowl(c,0,c+2*(w-c),2*h,'1000'); g.box(c+sx,sy,w,H,0); g.box(c,h,w,H,0); g.H(t,max(0,c-max(1,w//4)),w-1)
    elif ch=='g': g.bowl(0,t,w,h-(d<2)); g.V(R,t,H-1 if d<2 else H-sy); g.H(H-sy,w//5,w-1); 
    elif ch in 'hn': g.bowl(0,t,w,t+2*xh,'0100'); g.box(0,t+sy,R if xh<7 else sx,H,0) if False else None; g.box(0,h,w,H,0); g.V(0,0 if ch=='h' else t,h); g.V(R,m,h)
    elif ch in 'ij':
        g.V(c,t,h if ch=='i' else H-sy); g.box(c,max(0,t-sy-max(1,sy)-(h>12)),c+sx,max(0,t-sy-(h>12)) if h>8 else t-1)
        if ch=='j': g.H(H-sy,max(0,c-max(1,w//4)),c+(sx+1)//2)
    elif ch=='k': g.V(0,0,h); q=glyph('K',w,xh,sx,sy,a,True); put(q,t)
    elif ch=='l': g.V(c,0,h)
    elif ch=='m': g.V(0,t,h); g.V(R,t+1,h); g.V(c,t+1,h); g.H(t,0,w-1)
    elif ch=='r': g.V(0,t,h); g.bowl(0,t,w,t+2*xh,'0100'); g.box(sx,t+sy+(1 if h>8 else 0),w,H,0); g.box(0,h,w,H,0)
    elif ch=='t': g.V(c,max(0,t-max(2,h//5)),h-sy+(sy==1)); g.H(t,max(0,c-max(1,w//4)),w-1); g.H(h-sy,c+(sx>1),w-1)
    elif ch in 'uy':
        g.bowl(0,t-xh,w,h,'0011'); g.box(0,0,w,t,0)
        if ch=='u': g.V(R,t,h)
        else: g.V(R,t,H-sy); g.H(H-sy,w//5,w-1)
    return g
def art(t): return [r for r in t.split()]
# 7 x 7 with upright strokes of two pixels, for CGA 640x200: letters by hand
SMALL='''
A ..###.. .##.##. ##...## ##...## ####### ##...## ##...##
B ######. ##...## ##...## ######. ##...## ##...## ######.
C .#####. ##...## ##..... ##..... ##..... ##...## .#####.
D #####.. ##..##. ##...## ##...## ##...## ##..##. #####..
E ####### ##..... ##..... ######. ##..... ##..... #######
F ####### ##..... ##..... ######. ##..... ##..... ##.....
G .#####. ##...## ##..... ##..### ##...## ##...## .######
H ##...## ##...## ##...## ####### ##...## ##...## ##...##
I .######. ...##.. ...##.. ...##.. ...##.. ...##.. .######.
J ....### .....## .....## .....## ##...## ##...## .#####.
K ##...## ##..##. ##.##.. ####... ##.##.. ##..##. ##...##
L ##..... ##..... ##..... ##..... ##..... ##..... #######
M ##...## ###.### ####### ##.#.## ##...## ##...## ##...##
N ##...## ###..## ####.## ##.#### ##..### ##...## ##...##
O .#####. ##...## ##...## ##...## ##...## ##...## .#####.
P ######. ##...## ##...## ######. ##..... ##..... ##.....
Q .#####. ##...## ##...## ##...## ##.#.## ##..##. .###.##
R ######. ##...## ##...## ######. ##.##.. ##..##. ##...##
S .#####. ##...## ##..... .#####. .....## ##...## .#####.
T .######. ...##.. ...##.. ...##.. ...##.. ...##.. ...##..
U ##...## ##...## ##...## ##...## ##...## ##...## .#####.
V ##...## ##...## ##...## ##...## .##.##. ..###.. ...#...
W ##...## ##...## ##...## ##.#.## ####### ###.### ##...##
X ##...## .##.##. ..###.. ..###.. ..###.. .##.##. ##...##
Y .##..##. .##..##. .##..##. ..####. ...##.. ...##.. ...##..
Z ####### .....## ....##. ...##.. ..##... .##.... #######
0 .#####. ##...## ##..### ##.#.## ###..## ##...## .#####.
1 ...##.. ..###.. .####.. ...##.. ...##.. ...##.. .######.
2 .#####. ##...## .....## ...###. ..##... .##.... #######
3 .#####. ##...## .....## ..####. .....## ##...## .#####.
4 ....##. ...###. ..####. .##.##. ####### ....##. ....##.
5 ####### ##..... ######. .....## .....## ##...## .#####.
6 ..####. .##.... ##..... ######. ##...## ##...## .#####.
7 ####### .....## ....##. ...##.. ..##... ..##... ..##...
8 .#####. ##...## ##...## .#####. ##...## ##...## .#####.
9 .#####. ##...## ##...## .###### .....## ....##. .####..
! ...##.. ...##.. ...##.. ...##.. ...##.. ....... ...##..
? .#####. ##...## .....## ...###. ...##.. ....... ...##..
. ....... ....... ....... ....... ....... ...##.. ...##..
, ....... ....... ....... ....... ...##.. ...##.. ..##...
: ....... ...##.. ...##.. ....... ...##.. ...##.. .......
; ....... ...##.. ...##.. ....... ...##.. ...##.. ..##...
- ....... ....... ....... .#####. ....... ....... .......
+ ....... ...##.. ...##.. .######. ...##.. ...##.. .......
= ....... ....... .#####. ....... .#####. ....... .......
/ .....## ....##. ....##. ...##.. ..##... ..##... .##....
% ##...## ##..##. ....##. ...##.. ..##... .##..## ##...##
( ....##. ...##.. ..##... ..##... ..##... ...##.. ....##.
) ..##... ...##.. ....##. ....##. ....##. ...##.. ..##...
' ...##.. ...##.. ..##... ....... ....... ....... .......
" .##.##. .##.##. .##.##. ....... ....... ....... .......
* ....... .##.##. ..###.. ####### ..###.. .##.##. .......
# .##.##. .##.##. ####### .##.##. ####### .##.##. .##.##.
< ....##. ...##.. ..##... .##.... ..##... ...##.. ....##.
> .##.... ..##... ...##.. ....##. ...##.. ..##... .##....
& ..###.. .##.##. ..###.. .###.## ##.###. ##..##. .###.##
_ ....... ....... ....... ....... ....... ....... #######
@ .#####. ##...## ##.#### ##.#### ##.###. ##..... .#####.
$ ...##.. .#####. ##..... .#####. .....## .#####. ...##..
'''
def small():
    d={}
    for l in SMALL.strip().split('\n'):
        f=l.split(); r=f[1:]; assert len(r)==7,l; d[f[0]]=[(q+'.')[:8] for q in r]
    return d
def carr(f,name):
    s=open(COMMON+'/'+f).read(); m=re.search(name+r'\[\d*\] = \{(.*?)\};',s,re.S); return [int(x) for x in re.findall(r'\d+',m.group(1))]
bits=lambda v,n: ''.join('.#'[v>>(7-i)&1] for i in range(n))
FONTS=[]; STEM={}        # name, comment, w, h, first, count, glyphs as rows of strings, adv, pixel shape, guard
ART=HERE+'/../../tools/draw'        # digits.txt, tails.txt, weights.txt: letters and figures drawn by hand, text to be edited
def hand():
    """digits.txt: '@ alphabet width height', then '= character' and its rows. f_pair...: 10 to 15, the cell's width with the air around them"""
    d={}
    for l in open(ART+'/digits.txt').read().split('\n'):
        if l[:2]=='@ ': _,n,w,h=l.split(); f=d[n]={}; w,h=int(w),int(h)
        elif l[:2]=='= ': r=f[l[2:]]=[]
        elif l and l[:2]!='# ': assert len(l)==w and set(l)<=set('.#') and len(r)<h,(n,l); r.append(l)
    for n in d: assert set(d[n])==(set(map(str,range(10,16))) if n.startswith('f_pair') else set('0123456789') if n=='f_thin320' else set('0123456789%.,:-+')) and len({len(r) for r in d[n].values()})==1,n
    return d
def tails():
    """tails.txt: '@ alphabet width height [letter]': whole cells, of a Q if no letter is named. A Q's tail hangs below the line"""
    d={}
    for l in open(ART+'/tails.txt').read().split('\n'):
        if l[:2]=='@ ': f=l.split(); g=d.setdefault(f[1],{})[f[4] if len(f)>4 else 'Q']=[]
        elif l: g.append(l)
    return d
HAND=hand(); TAILS=tails()
def pairs(name,why,ch,a,guard=''):
    """10 to 15 at [ \\ ] ^ _ `, about one and a half letters wide"""
    P=[HAND[name][str(i)] for i in range(10,16)]; w,h=len(P[0][0]),len(P[0]); t=0 if ch==8 else (ch-h)//2
    FONTS.append((name,why,w,ch,91,[['.'*w]*t+r+['.'*w]*(ch-t-h) for r in P],a,guard)); STEM[name]=1
def weights(guards):
    """weights.txt: the letters of plays drawn by weight, and the small ones of the review's list; guards: ST, AM, BOTH there -> the guard here"""
    for b in re.split(r'(?m)^(?=@ )',open(ART+'/weights.txt').read())[1:]:
        L=b.strip().split('\n'); _,n,w,h,top,sc=L[0].split(); w,h,top=int(w),int(h),int(top); gl=[]
        if sc not in guards: continue
        for i,l in enumerate(L[1:]):
            q=l.split(); assert q[0]==chr(65+i),(n,l); r=[]
            for t in q[1:]: x,_,k=t.partition('*'); r+=[x]*int(k or 1)
            assert len({len(x) for x in r})==1 and len(r[0])<=w,(n,l,r); r=['.'*w]*top+[x.ljust(w,'.') for x in r]; gl.append(r+['.'*w]*(h-len(r)))
        assert len(gl)==26,n; add(n,'plays by weight, or small',gl,w,h,65,1,guards[sc])
def add(name,why,gl,w,h,first,a,guard='',stem=1): 
    for c,r in HAND.get(name,{}).items():
        t=0 if name in('f_text320','f_thin320') else (h-len(r))//2; gl[ord(c)-first]=['.'*w]*t+[q.ljust(w,'.') for q in r]+['.'*w]*(h-t-len(r))
    for c,r in TAILS.get(name,{}).items(): gl[ord(c)-first]=r
    for i,g in enumerate(gl): assert len(g)==h and all(len(r)==w for r in g),(name,i,w,h,g)
    FONTS.append((name,why,w,h,first,gl,a,guard)); STEM[name]=stem
def center(g,w,h):
    l=(w-g.w)//2; return [('.'*l+r+'.'*w)[:w] for r in g.rows()]
def tilefont(name,why,w,h,sx,sy,a,guard='',maxw=None,q=None):
    """q: the width of the Q, where its own would run into the 10"""
    gl=[glyph(chr(65+i),w,h,sx,sy,a) for i in range(26)]; W=max(g.w for g in gl)
    if q: gl[16]=glyph('Q',q/1.08,h,sx,sy,a)
    if maxw and W>maxw: gl[22]=glyph('W',w*maxw/W*.999,h,sx,sy,a); W=max(g.w for g in gl)
    add(name,why,[['.'*W]*h]+[center(g,W,h) for g in gl],W,h,64,a,guard)
def digits(name,why,w,h,sx,sy,a,guard=''): add(name,why,[glyph(str(i),w,h,sx,sy,a,True).rows() for i in range(10)],w,h,48,a,guard,sx)
ARR1='...#... ..#.... .###### ..#.... ...#...','...#... ....#.. ######. ....#.. ...#...','...#... ..###.. .#.#.#. ...#... ...#... ...#...','...#... ...#... ...#... .#.#.#. ..###.. ...#...'
ARR2='..##... .##.... ####### .##.... ..##...','...##.. ....##. ####### ....##. ...##..','...##.. ..####. .##..## ...##.. ...##..'.replace('.##..##','.######'),'...##.. ...##.. .###### ..####. ...##..'
ARR3='..#.. .##.. ##### .##.. ..#..','..#.. ..##. ##### ..##. ..#..','..#.. .###. ##### ..#.. ..#.. ..#..','..#.. ..#.. ..#.. ##### .###. ..#..'
def arrows(A,cw,ch): return [(['.'*cw]*((ch-len(q.split()))//2)+[(r+'.'*cw)[:cw] for r in q.split()]+['.'*cw]*ch)[:ch] for q in A]
def lowtile(name,why,w,h,sx,sy,a,d,guard,W,H):
    gl=[]
    for i in range(26):
        g=lower(chr(97+i),w+(3 if chr(97+i) in 'mw' else 0),h,sx,sy,a,d); r=center(g,W,h); r=r[:H]+['.'*W]*(H-len(r)); gl.append(r)
    add(name,why,gl,W,H,65,a,guard)
def labels(name,why,L,guard,a):
    """DL TL DW TW, each a picture"""
    W=max(len(r) for g in L for r in g); add(name,why,[[(r+'.'*W)[:W] for r in g] for g in L],W,len(L[0]),49,a,guard)
def beside(p,q,gap): return [x+'.'*gap+y for x,y in zip(p,q)]
def text(name,why,w,h,sx,sy,a,cw,ch,guard='',hand=None):
    """w x h letters in cells cw x ch: ASCII 32 to 90, nothing at [ \\ ] ^ _ `, which stand for 10 to 15 (pairs)"""
    gl=[]; bl=ch-h-(1 if ch-h>2 else 0)   # rows above
    bl=(ch-h)//2
    for i in range(91):
        c=chr(32+i); low=c>='a'
        if low: d=ch-h-bl; r=lower(c,w,h,sx,sy,a,d).rows()
        elif i==0 or i>=59 or c in HAND.get(name,''): r=['.'*w]*h     # figures by hand: add() puts them in; 10 to 15 are pairs()
        elif hand: r=hand[c]
        else: r=glyph(c,w,h,sx,sy,a,True,True).rows()
        gl.append(['.'*cw]*bl+[(q+'.'*cw)[:cw] for q in r]+['.'*cw]*(ch-bl-len(r)))
    gl+=arrows(ARR2 if sx==2 else ARR1,cw,ch)
    add(name,why,gl,cw,ch,32,a,guard)
# the shape of a pixel, width over height, on a monitor whose picture is as wide as the machine makes it (TOOLS.md): the ST at 50 and 60 Hz, the Amiga in PAL and NTSC
A=dict(high=1.0, med50=.461, med60=.384, low=.86, pal=.52, ntsc=.4286, palace=1.04, ntlace=.857)
ST='defined(FONTS_ST) || defined(FONTS_ALL)'; AM='defined(FONTS_AMIGA) || defined(FONTS_ALL)'; BOTH=''; HI=MED=LO=ST
def build():
    c5=carr('font.c','font58'); t6=carr('tilefont.c','fonttile'); p3=carr('tilefont.c','fontpts')
    t5=[[bits(v,5) if i<59 or i>64 else '.....' for v in c5[i*8:i*8+8]] for i in range(91)]
    for c,g in dict(M='#...# ##.## #.#.# #.#.# #...# #...# #...#',W='#...# #...# #...# #.#.# #.#.# ##.## #...#').items(): t5[ord(c)-32]=art(g)+['.....']    # the consoles' are four wide and read as H; text.c leaves a pixel after these
    # ST, 640x400
    text('f_text8x14','ST 640x400, and the Amiga interlaced',7,10,1,1,1,8,14); pairs('f_pair8x14','',14,1)
    tilefont('f_tilehigh','tiles 23x23',12,14,3,3,1,HI,maxw=17)
    digits('f_pts5x7v','',5,7,1,1,1)
    tilefont('f_rackhigh','rack tiles 27x27',15,17,3,3,1,HI,maxw=20)
    text('f_crd8','over the columns',7,7,1,1,1,8,8)
    # 640x200, on both
    text('f_text640','640x200 in both',7,7,2,1,A['ntsc'],8,8,hand=small()); pairs('f_pair640','',8,A['ntsc'])
    text('f_crd640','over the columns',7,5,2,1,A['ntsc'],8,5)
    tilefont('f_tile640','tiles 25x11 to 27x11',13,8,2,1,A['ntsc'],maxw=17,q=12)
    digits('f_pts640','',6,5,2,1,A['ntsc'])
    tilefont('f_rack640','rack tiles',16,10,2,1,A['ntsc'],maxw=20,q=14)
    # ST, 320x200: the consoles' letters
    add('f_text320','ST 320x200: the consoles\' letters',t5+arrows(ARR3,5,8),5,8,32,A['low'],LO); pairs('f_pair320','',8,A['low'],LO)
    f46=carr('font.c','font46'); add('f_thin320','figures and the thinnest letters, five high',[[bits(f46[i*6+k],4) for k in range(6)] for i in range(91)],4,6,32,A['low'],LO)
    add('f_tile320','tiles 12x11',[[bits(v,6) for v in t6[i*8:i*8+8]] for i in range(27)],6,8,64,A['low'],LO)
    add('f_pts320','',[[bits(v,3) for v in p3[i*5:i*5+5]] for i in range(10)],3,5,48,A['low'],LO)
    add('f_crd320','over the columns, A to O',[[(x+'....')[:5] for x in g.split()] for g in ('.##. #..# #### #..# #..#','###. #..# ###. #..# ###.','.### #... #... #... .###','###. #..# #..# #..# ###.','#### #... ###. #... ####','#### #... ###. #... #...','.### #... #.## #..# .###','#..# #..# #### #..# #..#','### .#. .#. .#. ###','..## ...# ...# #..# .##.','#..# #.#. ##.. #.#. #..#','#... #... #... #... ####','#...# ##.## #.#.# #...# #...#','#..# ##.# #.## #..# #..#','.##. #..# #..# #..# .##.')],5,5,65,A['low'],LO)
    tilefont('f_rack320','rack tiles 16x13',8,10,1,1,A['low'],LO,maxw=9)
    # blanks in small letters
    lowtile('f_lowhigh','blanks in small letters',11,15,2,2,1,4,HI,17,19)
    lowtile('f_low640','',13,8,2,1,A['ntsc'],1,MED,17,9)
    add('f_low320','',[[bits(v,5)+'.' for v in c5[i*8:i*8+8]] for i in range(65,91)],6,8,65,A['low'],LO)
    # what is on the premium squares
    q=lambda c,w: glyph(c,w,10,1,1,1,True).rows(); labels('f_labhigh','DL TL DW TW',[beside(q('D',7),q('L',6),2),beside(q('T',7),q('L',6),2),beside(q('D',7),glyph('W',11,10,1,1,1,True).rows(),1),beside(q('T',7),glyph('W',11,10,1,1,1,True).rows(),1)],HI,1)
    h=small(); w='##..##..## ##..##..## ##..##..## ##.####.## ########## .###..###. .##....##.'.split(); c=lambda k: [r[:7] for r in h[k]]; t=[r[:6] for r in ['######','######','..##..','..##..','..##..','..##..','..##..'][1:]+['..##..']]
    labels('f_lab640','',[beside(c('D'),c('L'),1),beside(t,c('L'),2),beside(c('D'),w,1),beside(t,w,1)],MED,A['ntsc'])
    d='###. #..# #..# #..# #..# #..# ###.'.split(); l='#... #... #... #... #... #... ####'.split(); t='#### .##. .##. .##. .##. .##. .##.'.replace('.##.','.#..').split(); t=['###.','.#..','.#..','.#..','.#..','.#..','.#..']; w='#...# #...# #...# #.#.# #.#.# #.#.# .#.#.'.split()
    labels('f_lab320','',[beside(d,l,1),beside(t,l,1),beside(d,w,1),beside(t,w,1)],LO,A['low'])
    weights(dict(ST=LO,BOTH=MED))
def write():
    o='/* made by mkfonts.py: do not edit */\n#include "draw.h"\n'; h_='/* made by mkfonts.py: do not edit */\nextern const Font '+', '.join(f[0] for f in FONTS)+';\n'; tot={}
    for (n,why,w,h,first,gl,a,guard) in FONTS:
        st=(w+7)//8; st+=st>1 and st&1; o+='#if '+guard+'\n' if guard else ''; o+='/* %d x %d%s */\nstatic const u8 __attribute__((aligned(2))) %s_b[%d] = {\n'%(w,h,', '+why if why else '',n,st*h*len(gl))
        for g in gl:
            v=[]
            for r in g: r=r.ljust(st*8,'.'); v+=[str(int(r[k:k+8].replace('.','0').replace('#','1'),2)) for k in range(0,st*8,8)]
            o+=' '+','.join(v)+',\n'
        o+='};\nconst Font %s = {%d, %d, %d, %d, %d, %d, %d, %s_b};\n'%(n,w,h,st,first,len(gl),STEM[n],st*h,n)+('#endif\n' if guard else ''); tot[guard]=tot.get(guard,0)+st*h*len(gl)
    open(OUT,'w').write(o); open(HERE+'/fonts.h','w').write(h_); print('fonts, bytes: in both %d, ST only %d, Amiga only %d'%(tot[''],tot[ST],tot.get(AM,0)))
def preview(f,names):
    """the glyphs, each pixel as wide and high as on the monitor (scale 4 for the height)"""
    rows=[]; W=1500
    for (n,why,w,h,first,gl,a,guard) in FONTS:
        if names and n not in names: continue
        sy=4 if h<20 else 2; cx=int((w+2)*a*sy); per=(W-8)//cx
        for k in range(0,len(gl),per):
            for y in range(h*sy):
                l=bytearray(b'\xf0'*W)
                for i,g in enumerate(gl[k:k+per]):
                    r=g[y//sy]
                    for x in range(int(w*a*sy)):
                        if r[min(w-1,int(x/(a*sy)))]=='#': l[8+i*cx+x]=20
                rows.append(bytes(l))
            rows+=[b'\xf0'*W]*8
        rows+=[b'\x80'*W]*2+[b'\xf0'*W]*6
    ck=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    open(f,'wb').write(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',struct.pack('>IIBBBBB',W,len(rows),8,0,0,0,0))+ck(b'IDAT',zlib.compress(b''.join(b'\0'+r for r in rows)))+ck(b'IEND',b''))
if __name__=='__main__':
    build(); write()
    if len(sys.argv)>1: preview(sys.argv[1],sys.argv[2:])
