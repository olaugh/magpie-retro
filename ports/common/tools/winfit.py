# winfit.py WINPCT.csv : fits MAGPIE's table with a logistic curve for each number of tiles in the bag, 1..86, both racks full; writes ../winpct.h
# A row of the table: which half of the games, bag, tiles of the player to move, of the other, games, then how many of them that player gained
# less than -500, -500..500, or more than 500 points from there to the end. Ahead by s one wins if the gain is over -s
import sys,math,os
f=open(sys.argv[1]); h=f.readline().split(); assert h[0]=='winpct' and h[1]=='2'; MB,MS=int(h[3]),int(h[4]); D={}
for l in f:
    r=list(map(int,l.split()))
    if r[1] and r[2]==r[3]==7: d=D.setdefault(r[1],[0]*(2*MS+3)); D[r[1]]=[a+b for a,b in zip(d,r[5:])]
def table(d):
    t=sum(d); up=0; P={}
    for v in range(MS,-MS-1,-1): c=d[v+MS+1]; P[-v]=(up+(d[2*MS+2])+c/2)/t; up+=c
    return P
O=[];K=[];worst=0;se=0; bags=[]
for n in range(1,MB+1):
    if n not in D: O.append(None);K.append(None);continue
    P=table(D[n]); pts=[(s,P[s]) for s in range(-120,121,3)]
    def err(o,k): return sum((p-1/(1+math.exp(-max(-60,min(60,(s+o)*k)))))**2 for s,p in pts)
    o,k=10.0,.03; do,dk=8.0,.01; e=err(o,k)
    while do>.05:
        m=False
        for a,b in((do,0),(-do,0),(0,dk),(0,-dk)):
            if k+b>0:
                q=err(o+a,k+b)
                if q<e: e,o,k,m=q,o+a,k+b,True
        if not m: do/=2; dk/=2
    O.append(o);K.append(k); r=math.sqrt(e/len(pts)); se+=r; worst=max(worst,r); bags.append((n,round(o,1),round(1/k,1),round(r,4)))
for i in range(MB):
    if O[i] is None: j=min((abs(j-i),j) for j in range(MB) if O[j] is not None and j+1 in D)[1]; O[i],K[i]=O[j],K[j]
print('typical error %.4f, worst row %.4f; %d of %d bags have games'%(se/len(D),worst,len(D),MB)); print([b for b in bags if b[0] in (1,2,3,5,8,12,20,40,60,80,86)])
L=[round(250/(1+math.exp(-i/16))) for i in range(128)]
open(os.path.dirname(os.path.abspath(__file__))+'/../winpct.h','w').write('/* made by tools/winfit.py: the player to move, s eighths ahead with n tiles in the bag, wins LG[(s + WO[n-1]) * WK[n-1] / 1024] 250ths of the time */\nstatic const s16 WO[%d] = {'%MB+','.join(str(round(8*o)) for o in O)+'};\nstatic const u8 WK[%d] = {'%MB+','.join(str(min(255,max(1,round(k*16/8*1024)))) for k in K)+'};\nstatic const u8 LG[128] = {'+','.join(map(str,L))+'};\n')
