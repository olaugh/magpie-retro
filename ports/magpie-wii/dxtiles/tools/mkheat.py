#!/usr/bin/env python3
"""Makes ../dxheatdat.h, the colors of the heat map: palette entries 192 to 255 for each theme.
As MAGPIEdx (gui/src/appearance.rs): the ramp from #aaaa00 to #ff0000 in Oklab, laid at 75% over the square's own color, also in Oklab; labels black or white by WCAG contrast.
11 levels of heat for each of the 5 kinds of square are 55 entries; the other 9 are chosen for the labels' edges, to go with the 160 of dxdata.c. python3 mkheat.py [-v]"""
import re,math,os,sys
H=os.path.dirname(os.path.abspath(__file__))+'/..'; N=11; LOW,HIGH='#aaaa00','#ff0000'; SHARE=.75; FLOOR=.04
FILLS=[["#262a34","#213e4b","#22344f","#43283b","#4a2a2f"],["#e3e6ec","#d5e8ef","#d9e4f5","#f2dbe5","#f6d9d9"]]        # none, DL, TL, DW, TW: engine.h's order
lin=lambda v: v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4
def lab(c):
    r,g,b=map(lin,c); l,m,s=[x**(1/3) for x in(.4122214708*r+.5363325363*g+.0514459929*b,.2119034982*r+.6806995451*g+.1073969566*b,.0883024619*r+.2817188376*g+.6299787005*b)]
    return (.2104542553*l+.7936177850*m-.0040720468*s,1.9779984951*l-2.4285922050*m+.4505937099*s,.0259040371*l+.7827717662*m-.8086757660*s)
def srgb(L):
    a,b,c=L; l=(a+.3963377774*b+.2158037573*c)**3; m=(a-.1055613458*b-.0638541728*c)**3; s=(a-.0894841775*b-1.2914855480*c)**3
    o=[min(1,max(0,v)) for v in(4.0767416621*l-3.3077115913*m+.2309699292*s,-1.2684380046*l+2.6097574011*m-.3413193965*s,-.0041960863*l-.7034186147*m+1.7076147010*s)]
    return [v*12.92 if v<=.0031308 else 1.055*v**(1/2.4)-.055 for v in o]
hx=lambda h:[int(h[i:i+2],16)/255 for i in(1,3,5)]
def ramp(a,b,t): return [math.floor(v*255+.5)/255 for v in srgb([x+(y-x)*t for x,y in zip(lab(a),lab(b))])]
def black(c): L=.2126*lin(c[0])+.7152*lin(c[1])+.0722*lin(c[2]); return (L+.05)/.05>=1.05/(L+.05)
def heat(theme,kind,level): return ramp(hx(FILLS[theme][kind]),ramp(hx(LOW),hx(HIGH),level),SHARE)
six=lambda c:tuple(math.floor(v*63+.5) for v in c)
def dist(a,b):                                  # as dxtiles.c's shadow: a wrong tint counts more
    u,v,w=[x-y for x,y in zip(a,b)]; return u*u+v*v+w*w+2*((u-v)**2+(v-w)**2)
def main():
    src=open(H+'/dxdata.c').read(); m=re.search(r'dx_dac\[2\]\[480\] = \{(.*?)\n\};',src,re.S).group(1); n=[int(x) for x in re.findall(r'\d+',m)]
    out=[]; masks=[]
    for t in(0,1):
        base=[tuple(n[t*480+3*i:t*480+3*i+3]) for i in range(160)]
        fills=[[heat(t,k,FLOOR+(1-FLOOR)*i/(N-1)) for i in range(N)] for k in range(5)]
        masks.append([sum((not black(c))<<i for i,c in enumerate(f)) for f in fills])
        pal=[six(c) for f in fills for c in f]; have=base+pal; want={}
        for k in range(5):
            for c in fills[k]:
                to=0. if black(c) else 1.
                for v in range(1,16):           # full ink counts most: it is most of a letter
                    q=tuple(63*(x+(to-x)*v/15) for x in c); want[q]=want.get(q,0)+(8 if v==15 else 1)*(3 if k==0 else 1)*(1 if k else .0)
        want={q:w for q,w in want.items() if w}
        near=lambda q,s: min(dist(q,p) for p in s)
        extra=[]
        for _ in range(9):                      # the color that is missed most, then moved to the middle of those it serves
            d={q:near(q,have+extra) for q in want}; cand=max(want,key=lambda q:sum(w*max(0,d[r]-dist(r,q)) for r,w in want.items())); extra.append(tuple(round(x) for x in cand))
            for _ in range(8):
                groups=[[] for _ in extra]
                for q in want:
                    s=[dist(q,e) for e in extra]; i=min(range(len(s)),key=s.__getitem__)
                    if s[i]<near(q,have): groups[i].append(q)
                new=[tuple(round(sum(q[j]*want[q] for q in g)/sum(want[q] for q in g)) for j in range(3)) if g else e for g,e in zip(groups,extra)]
                if new==extra: break
                extra=new
        out.append(pal+extra)
        if '-v' in sys.argv:
            e=[math.dist(q,min(have+extra,key=lambda p:dist(q,p)))*255/63 for q in want]; e0=[math.dist(q,min(have,key=lambda p:dist(q,p)))*255/63 for q in want]
            st=[math.dist(lab(a),lab(b)) for f in fills for a,b in zip(f,f[1:])]
            print('theme',t,'extras',extra,'label shades off by (of 255, all channels together): mean %.1f worst %.1f; without extras %.1f %.1f'%(sum(e)/len(e),max(e),sum(e0)/len(e0),max(e0)),'one level is %.3f to %.3f in Oklab'%(min(st),max(st)),'white labels',masks[t])
    f=open(H+'/dxheatdat.h','w'); f.write('/* Made by tools/mkheat.py: do not edit. The heat map\'s palette entries, 6 bits: 11 levels for each kind of square (none, DL, TL, DW, TW), then 9 for the edges of labels; and a bit for each level whose labels are white */\nstatic const u8 heatdac[2][192] = {\n')
    for p in out: f.write(' {'+',\n  '.join(','.join('%d,%d,%d'%c for c in p[i:i+11]) for i in range(0,64,11))+'},\n')
    f.write('};\nstatic const unsigned short heatwhite[2][5] = {'+', '.join('{'+', '.join(map(str,m))+'}' for m in masks)+'};\n')
if __name__=='__main__': main()
