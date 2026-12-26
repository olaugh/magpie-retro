#!/usr/bin/env python3
"""Draws every font of the DOS screens, each for its own size and pixel shape: writes screen/fonts.c, and with an argument a preview picture.
A letter is made of bars, round corners and diagonals whose strokes have whole widths: sx pixels for an upright stroke, sy for a flat one,
chosen for each mode so that both look the same on a 4:3 monitor. Nothing is stretched or thresholded from another size.
The two smallest alphabets are drawn by hand (common/font.c and tilefont.c are read for CGA 320x200, SMALL below for CGA 640x200).
So are the figures and % . , : - + of all the panel's alphabets, and 10 to 15 as tight pairs of figures: digits.txt beside this file, text to be edited by hand."""
import os,sys,re,zlib,struct
HERE=os.path.dirname(os.path.abspath(__file__)); OUT=HERE+'/../screen/fonts.c'
COMMON=os.environ.get('COMMON','/private/tmp/claude-501/dossnap/common')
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
    elif ch=='l':        # a foot curved to the right, as Inter's other l: a bare stroke is an I
        k=max(2,sx); x=max(0,c-k//2); g.V(x,0,h-sy); [g.box(x+(max(1,sx-1) if i==sy-1 else 0),h-sy+i,x+sx+k,h-sy+i+1) for i in range(sy)]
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
! ...##.. ...##.. ...##.. ...##.. ...##.. ....... ...##..
? .#####. ##...## .....## ...###. ...##.. ....... ...##..
; ....... ...##.. ...##.. ....... ...##.. ...##.. ..##...
= ....... ....... .#####. ....... .#####. ....... .......
/ .....## ....##. ....##. ...##.. ..##... ..##... .##....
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
def hand():
    """digits.txt: '@ alphabet width height', then '= character' and its rows. f_pair...: 10 to 15, the cell's width with the air around them"""
    d={}
    for l in open(HERE+'/digits.txt').read().split('\n'):
        if l[:2]=='@ ': _,n,w,h=l.split(); f=d[n]={}; w,h=int(w),int(h)
        elif l[:2]=='= ': r=f[l[2:]]=[]
        elif l: assert len(l)==w and set(l)<=set('.#') and len(r)<h,(n,l); r.append(l)
    for n in d: assert set(d[n])==(set(map(str,range(10,16))) if n.startswith('f_pair') else set('0123456789%.,:-+')) and len({len(r) for r in d[n].values()})==1,n
    return d
HAND=hand()
def tails():
    """tails.txt: the Q of the panel's alphabets, whole cells: its tail hangs below the line"""
    d={}
    for l in open(HERE+'/tails.txt').read().split('\n'):
        if l[:2]=='@ ': n=l.split()[1]; d[n]=[]
        elif l: d[n].append(l)
    return d
TAILS=tails()
def weights():
    """weights.txt: '@ alphabet width height', then '= letter' and its rows, whole cells: the second weight of the panel's letters, for plays without brackets; A to Z, or one letter only"""
    d={}
    for l in open(HERE+'/weights.txt').read().split('\n'):
        if l[:2]=='@ ': _,n,w,h=l.split(); f=d[n]={}; w,h=int(w),int(h)
        elif l[:2]=='= ': r=f[l[2:]]=[]
        elif l and l[0] in '.#' and l[:2]!='# ': assert len(l)==w and set(l)<=set('.#'),(n,l); r.append(l)
    for n in d: assert all(len(r)==len(next(iter(d[n].values()))) for r in d[n].values()) and list(d[n]) in (list(map(chr,range(65,91))),list(d[n])[:1]),n
    return d
WEIGHTS=weights()
def weight(name,why,a,guard=''): g=WEIGHTS[name]; r=list(g.values()); add(name,why,r,len(r[0][0]),len(r[0]),ord(next(iter(g))),a,guard)
def add(name,why,gl,w,h,first,a,guard='',stem=1): 
    for c,r in HAND.get(name,{}).items():
        t=0 if name=='f_text320' else (h-len(r))//2; gl[ord(c)-first]=['.'*w]*t+[q.ljust(w,'.') for q in r]+['.'*w]*(h-t-len(r))
    if name in TAILS: gl[ord('Q')-first]=TAILS[name]
    for i,g in enumerate(gl): assert len(g)==h and all(len(r)==w for r in g),(name,i,w,h,g)
    FONTS.append((name,why,w,h,first,gl,a,guard)); STEM[name]=stem
def center(g,w,h):
    l=(w-g.w)//2; return [('.'*l+r+'.'*w)[:w] for r in g.rows()]
def tilefont(name,why,w,h,sx,sy,a,guard='',maxw=None):
    small=name.startswith('f_tile')      # the rack shows a blank as a blank
    gl=[glyph(chr(65+i),w,h,sx,sy,a) for i in range(26)]; W=max(g.w for g in gl)
    if maxw and W>maxw: gl[22]=glyph('W',w*maxw/W*.999,h,sx,sy,a); W=max(g.w for g in gl)
    if not small or guard: add(name,why,[['.'*W]*h]+[center(g,W,h) for g in gl],W,h,64,a,guard); return
    d=max(3,int(h*.25)) if h>8 else 1; H=h+d; sl=min(sy,2)           # small letters after Z, hanging d rows below the line: a blank's, if the person wants them so
    lo=[lower(chr(97+i),{'m':w+(w+sx)%2,'w':w+2*(sx>2)}.get(chr(97+i),w-(h>8)-2*(chr(97+i) in 'cfrst' and h>8)),h,sx,sl,a,d) for i in range(26)]; add(name,why,[['.'*W]*H]+[center(g,W,h)+['.'*W]*d for g in gl]+[center(g,W,H) for g in lo],W,H,64,a,guard)
def pairs(name,why,ch,a,guard=''):
    """10 to 15 at [ \\ ] ^ _ `, about one and a half letters wide"""
    P=[HAND[name][str(i)] for i in range(10,16)]; w,h=len(P[0][0]),len(P[0]); t=0 if ch==8 and w==8 else (ch-h)//2
    FONTS.append((name,why,w,ch,91,[['.'*w]*t+r+['.'*w]*(ch-t-h) for r in P],a,guard)); STEM[name]=1
def wide(name,why,w,h,sx,sy,a,ch,guard='',hand=None):
    """the W of DW and TW, wider than the panel's letters"""
    r=art(hand) if hand else glyph('W',w,h,sx,sy,a).rows(); W=len(r[0]); t=(ch-len(r))//2; add(name,why,[['.'*W]*t+r+['.'*W]*(ch-t-len(r))],W,ch,87,a,guard)
# the 2 by hand where it is small: its neck one even diagonal. Drawn by strokes it goes straight down first and then jumps to the left
TWO=dict(f_pts5x7='.###. ##.## ...## ..##. .##.. ##... #####',f_pts5x7v='.###. #...# ....# ...#. ..#.. .#... #####',
    f_rpts8x9='.#####. ##...## .....## ....##. ...##.. ..##... .##.... ##..... #######',f_rpts7x10='..###.. .#####. ##...## .....## ....##. ...##.. ..##... .##.... ####### #######')
def digits(name,why,w,h,sx,sy,a,guard=''): add(name,why,[TWO[name].split() if i==2 and name in TWO else glyph(str(i),w,h,sx,sy,a,True).rows() for i in range(10)],w,h,48,a,guard,sx)
def text(name,why,w,h,sx,sy,a,cw,ch,guard='',hand=None):
    """w x h letters in cells cw x ch: ASCII 32 to 122; nothing at [ \\ ] ^ _ `, which stand for 10 to 15 (pairs)"""
    gl=[]; bl=ch-h-(1 if ch-h>2 else 0)   # rows above
    bl=(ch-h)//2
    for i in range(91):
        c=chr(32+i); low=c>='a'
        if low: d=ch-h-bl; r=lower(c,w,h,sx,sy,a,d).rows()
        elif i==0 or i>=59: r=['.'*w]*h
        elif c in HAND.get(name,''): r=['.'*w]*h      # by hand: add() puts it in
        elif hand: r=hand[c]
        else: r=glyph(c,w,h,sx,sy,a,True,True).rows()
        gl.append(['.'*cw]*bl+[(q+'.'*cw)[:cw] for q in r]+['.'*cw]*(ch-bl-len(r)))
    add(name,why,gl,cw,ch,32,a,guard)
def low320(c5):
    """the console's small letters are part of its alphabet only as far as it needs them: these are ours"""
    return [center(lower(chr(97+i),5 if chr(97+i) not in 'mw' else 5,7,1,1,1.2,1),6,8) for i in range(26)]
def build():
    c5=carr('font.c','font58'); t6=carr('tilefont.c','fonttile'); p3=carr('tilefont.c','fontpts')
    A=(4/320)/(3/200),(4/640)/(3/200),(4/720)/(3/348),(4/640)/(3/350),1.0
    t5=[[bits(v,5) if i<59 or i>64 else '.....' for v in c5[i*8:i*8+8]] for i in range(91)]
    for c,g in dict(M='#...# ##.## #.#.# #.#.# #...# #...# #...#',W='#...# #...# #...# #.#.# #.#.# ##.## #...#').items(): t5[ord(c)-32]=art(g)+['.....']    # theirs, four pixels wide, read as H. panel.c leaves a pixel after them
    t5[ord('l')-32]=art('.#... .#... .#... .#... .#... .#... ..#..')+['.....']      # and their l is all but their I. A longer foot makes it an L
    add('f_text320','CGA 320x200: the consoles\' letters, but for M, W and l',t5,5,8,32,A[0]); pairs('f_pair320','CGA 320x200',8,A[0])
    add('f_tile320','tiles 13x11: the consoles\' letters',[[bits(v,6) for v in t6[i*8:i*8+8]] for i in range(27)]+[[('.'+r)[:6].ljust(6,'.') for r in g] for g in low320(c5)],6,8,64,A[0])
    f46=carr('font.c','font46'); t4=[[bits(f46[i*6+k],4) for k in range(6)] for i in range(91)]; t4[ord('l')-32]=art('.#.. .#.. .#.. .#.. ..#. ....'); t4[ord('N')-32]=art('##.. #.#. #.#. #.#. #.#. ....'); add('f_thin320','the panel, where a play is too long',t4,4,6,32,A[0])
    wide('f_wide320','',7,7,1,1,A[0],8,hand='#..#..# #..#..# #..#..# #..#..# #..#..# #.#.#.# .#...#.')
    wide('f_wide640','',11,7,2,1,A[1],8,hand='##...##...## ##...##...## ##...##...## ##..####..## .##.#..#.##. .####..####. ..##....##..')
    wide('f_wide12','Hercules and EGA',11,9,2,1,.69,12,hand='##...#...## ##...#...## ##..###..## ##..###..## .##.#.#.##. .##.#.#.##. .####.####. ..##...##.. ..##...##..')
    wide('f_wide14','VGA',11,10,1,1,1,14,hand='#....#....# #....#....# #....#....# .#..#.#..#. .#..#.#..#. .#..#.#..#. .#..#.#..#. ..#.....#.. ..#.....#.. ..#.....#..')
    add('f_pts320','',[[bits(v,3) for v in p3[i*5:i*5+5]] for i in range(10)],3,5,48,A[0])
    add('f_crd320','over the columns, A to O',[[(x+'....')[:5] for x in g.split()] for g in ('.##. #..# #### #..# #..#','###. #..# ###. #..# ###.','.### #... #... #... .###','###. #..# #..# #..# ###.','#### #... ###. #... ####','#### #... ###. #... #...','.### #... #.## #..# .###','#..# #..# #### #..# #..#','### .#. .#. .#. ###','..## ...# ...# #..# .##.','#..# #.#. ##.. #.#. #..#','#... #... #... #... ####','#...# ##.## #.#.# #...# #...#','#..# ##.# #.## #..# #..#','.##. #..# #..# #..# .##.')],5,5,65,A[0])
    tilefont('f_rack320','rack tiles 16x13',7,10,1,1,A[0],maxw=8)
    text('f_text640','CGA 640x200',7,7,2,1,A[1],8,8,hand=small()); pairs('f_pair640','CGA 640x200',8,A[1])
    text('f_crd640','over the columns',7,5,2,1,A[1],8,5)
    tilefont('f_tile640','tiles 27x11',13,8,2,1,A[1],maxw=17)
    digits('f_pts640','',6,5,2,1,A[1])
    tilefont('f_rack640','rack tiles 30x13',15,10,2,1,A[1],maxw=18)
    text('f_text8x12','Hercules and EGA',7,9,2,1,.69,8,12); pairs('f_pair8x12','Hercules and EGA',12,.69)
    tilefont('f_tileherc','tiles 31x19',15,13,3,2,A[2],maxw=20)
    digits('f_pts5x7','Hercules and EGA',5,7,2,1,.69)
    tilefont('f_rackherc','rack tiles 48x31',24,21,5,3,A[2],maxw=33)
    digits('f_rpts8x9','Hercules and EGA rack',7,9,2,1,.69)
    tilefont('f_tileega','tiles 27x19',14,13,3,2,A[3],maxw=18)
    tilefont('f_rackega','rack tiles 44x32',22,22,4,3,A[3],maxw=30)
    text('f_text8x14','VGA',7,10,1,1,1,8,14); pairs('f_pair8x14','VGA',14,1)
    tilefont('f_tilevga','tiles 27x27',14,17,3,3,1,maxw=19)
    digits('f_pts5x7v','VGA',5,7,1,1,1)
    tilefont('f_rackvga','rack tiles 38x38',21,25,4,4,1,maxw=28)
    digits('f_rpts7x10','VGA rack',7,10,2,2,1)
    wide('f_wide18','800x600',15,13,2,2,1,18,'BIGMODES')
    wide('f_wide22','1024x768',19,16,2,2,1,22,'BIGMODES')
    text('f_text10','800x600',9,13,2,2,1,10,18,'BIGMODES'); pairs('f_pair10','800x600',18,1,'BIGMODES')
    tilefont('f_tile800','tiles 34x34',18,21,3,3,1,'BIGMODES',maxw=25)
    digits('f_pts800','',6,9,1,1,1,'BIGMODES')
    tilefont('f_rack800','rack tiles 47x47',24,31,4,4,1,'BIGMODES',maxw=32)
    digits('f_rpts800','',9,12,2,2,1,'BIGMODES')
    text('f_text12','1024x768',11,16,2,2,1,12,22,'BIGMODES'); pairs('f_pair12','1024x768',22,1,'BIGMODES')
    tilefont('f_tile1024','tiles 44x44',23,28,4,4,1,'BIGMODES',maxw=32)
    digits('f_pts1024','',8,12,2,2,1,'BIGMODES')
    tilefont('f_rack1024','rack tiles 58x58',31,39,5,5,1,'BIGMODES',maxw=40)
    digits('f_rpts1024','',11,15,2,2,1,'BIGMODES')
    # plays by weight: tiles put down in one alphabet, letters played through in another
    weight('f_bold320','plays by weight, CGA 320x200: put down',A[0]); weight('f_light8x12','EGA: played through',.69); weight('f_odd8x12','EGA: Y of the weight of the others',.69); weight('f_bold8x14','VGA: put down',1)
    weight('f_light10','800x600: played through',1,'BIGMODES'); weight('f_bold12','1024x768: put down',1,'BIGMODES'); weight('f_odd12','1024x768: W of the weight of the others',1,'BIGMODES')
def write():
    o='/* made by tools/mkfonts.py: do not edit */\n#include "vid.h"\n'; tot=0; big=0
    for (n,why,w,h,first,gl,a,guard) in FONTS:
        st=(w+7)//8; o+='#ifdef '+guard+'\n' if guard else ''; o+='/* %d x %d%s */\nstatic const u8 VDATA %s_b[%d] = {\n'%(w,h,', '+why if why else '',n,st*h*len(gl))
        for g in gl:
            v=[]; 
            for r in g: r=r.ljust(st*8,'.'); v+=[str(int(r[k:k+8].replace('.','0').replace('#','1'),2)) for k in range(0,st*8,8)]
            o+=' '+','.join(v)+',\n'
        o+='};\nconst Font VDATA %s = {%d, %d, %d, %d, %d, %d, %d, %s_b};\n'%(n,w,h,st,first,len(gl),st*h,STEM[n],n)+('#endif\n' if guard else '')
        if guard: big+=st*h*len(gl)
        else: tot+=st*h*len(gl)
    open(OUT,'w').write(o); print('%d bytes, and %d for 800x600 and 1024x768'%(tot,big))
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
