# the rack's letters, 14 high and up to 13 wide, drawn with an oval pen from strokes; writes rackfont.c
import math,os
H=14; RX,RY=1.5,1.05
def L(*p): # a line through points
    o=[]
    for (a,b),(c,d) in zip(p,p[1:]):
        n=int(max(abs(a-c),abs(b-d))*8)+1; o+=[(a+(c-a)*i/n,b+(d-b)*i/n) for i in range(n+1)]
    return o
def A(cx,cy,rx,ry,s,e): # an arc, degrees, 0 = right, 90 = down
    n=int(abs(e-s)/2)+1; return [(cx+rx*math.cos(math.radians(s+(e-s)*i/n)),cy+ry*math.sin(math.radians(s+(e-s)*i/n))) for i in range(n+1)]
l,t,b,m=1.5,1,13,6.9
def g(w): return w-1.5
G={}
W=12; r=g(W); c=W/2
G['A']=(W,[L((-.1,15.2),(c-.3,0)),L((c+.3,0),(W+.1,15.2)),L((3,9.4),(9,9.4))])
G['B']=(11,[L((l,-1),(l,15)),L((l,t),(6,t)),L((l,m-.4),(6.3,m-.4)),L((l,b),(6.3,b)),A(6,3.8,3,2.8,-90,90),A(6.2,9.8,3.3,3.2,-90,90)])
G['C']=(W,[A(c+.2,7,c-1.6,6,42,318)])
G['D']=(W,[L((l,-1),(l,15)),L((l,t),(5,t)),L((l,b),(5,b)),A(5,7,5.5,6,-90,90)])
G['E']=(10,[L((l,-1),(l,15)),L((l,t),(12,t)),L((l,m),(8.2,m)),L((l,b),(12,b))])
G['F']=(10,[L((l,-1),(l,15)),L((l,t),(12,t)),L((l,m),(8.2,m))])
G['G']=(W,[A(c+.2,7,c-1.6,6,0,318) if 0 else A(c+.2,7,c-1.6,6,40,318),L((r,7.6),(r,12)),L((7,7.6),(r,7.6))])
G['H']=(W,[L((l,-1),(l,15)),L((r,-1),(r,15)),L((l,m),(r,m))])
G['I']=(7,[L((3.5,-1),(3.5,15)),L((-1,t),(8,t)),L((-1,b),(8,b))])
G['J']=(10,[L((8.5,-1),(8.5,9)),A(5,9.2,3.5,3.8,0,165)])
G['K']=(W,[L((l,-1),(l,15)),L((11.6,-1),(3,8.2)),L((5,5.6),(11.6,15))])
G['L']=(10,[L((l,-1),(l,15)),L((l,b),(12,b))])
G['M']=(13,[L((l,-1),(l,15)),L((11.5,-1),(11.5,15)),L((1.2,-.5),(6.5,9)),L((11.8,-.5),(6.5,9))])
G['N']=(W,[L((l,-1),(l,15)),L((r,-1),(r,15)),L((1.6,0),(10.4,14))])
G['O']=(W,[A(c,7,c-1.5,6,0,360)])
G['P']=(11,[L((l,-1),(l,15)),L((l,t),(6,t)),L((l,8),(6,8)),A(6,4.5,3.4,3.5,-90,90)])
G['Q']=(W,[A(c,6.7,c-1.5,5.7,0,360),L((6.8,9),(11.6,14.2))])
G['R']=(W,[L((l,-1),(l,15)),L((l,t),(6,t)),L((l,7.6),(6,7.6)),A(6,4.3,3.8,3.3,-90,90),L((6,7.8),(11.2,15))])
G['S']=(11,[A(5.5,4,3.9,3,-25,-180),A(5.5,4,3.9,3,180,90),A(5.5,10,4,3,-90,0),A(5.5,10,4,3,0,155)])
G['T']=(W,[L((c,-1),(c,15)),L((-1,t),(13,t))])
G['U']=(W,[L((l,-1),(l,8.5)),L((r,-1),(r,8.5)),A(c,8.5,c-1.5,4.5,0,180)])
G['V']=(W,[L((.2,-1),(c-.2,13.6)),L((W-.2,-1),(c+.2,13.6))])
G['W']=(13,[L((.9,-1),(3.6,14.5)),L((3.6,14.5),(6.5,3)),L((6.5,3),(9.4,14.5)),L((9.4,14.5),(12.1,-1))])
G['X']=(W,[L((.6,-1),(11.4,15)),L((11.4,-1),(.6,15))])
G['Y']=(W,[L((.2,-1),(c,7.5)),L((W-.2,-1),(c,7.5)),L((c,7),(c,15))])
G['Z']=(11,[L((-1,t),(12,t)),L((-1,b),(12,b)),L((9.8,1),(1.2,13))])
out=[]; art={}
for ch in map(chr,range(65,91)):
    w,st=G[ch]; pts=[p for s in st for p in s]; rows=[]; rx=1.2 if ch in 'MW' else RX
    for y in range(H):
        v=0
        for x in range(w):
            k=0
            for i in range(5):
                for j in range(5):
                    X,Y=x+(i+.5)/5,y+(j+.5)/5; k+=any(((X-a)/rx)**2+((Y-q)/RY)**2<=1 for a,q in pts if abs(X-a)<2)
            if k>=13: v|=0x8000>>(x+(13-w)//2)
        rows.append(v)
    out.append(rows); art[ch]=rows
s='/* made by tools/rackfont.py: letters 14 high, two bytes a row */\n#include "engine.h"\nconst u8 fontrack[756] = {\n '+','.join(['0']*28)+',\n'
for q in out: s+=' '+','.join(str(v>>8) for v in q)+','+','.join(str(v&255) for v in q)+',\n'
open(os.path.dirname(os.path.abspath(__file__))+'/../rackfont.c','w').write(s+'};\n')
