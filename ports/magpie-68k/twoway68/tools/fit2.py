# fit2.py < TRAIN output > src/cost2.h: the table of what walks cost. A cost is a term by blanks, side, kind of the first joining square, open squares before and after it, times one for the
# tile there or the number of letters that fit; the logarithms are kept. Building levels that a walk is the first to need is charged to it in part (BETA)
import sys,math
from collections import defaultdict
BETA=float(sys.argv[1]) if len(sys.argv)>1 else .3
R=[];B=defaultdict(list)
for l in sys.stdin:
    a=l.split()
    if a[0]=='R': R.append((tuple(map(int,a[1:6])),(int(a[2]),int(a[3]),int(a[6])),float(a[9])))
    elif a[0]=='B': B[tuple(map(int,a[1:5]))].append(float(a[7]))
W=defaultdict(lambda:1.);T=defaultdict(lambda:1.)
for it in range(12):
    for A,i,O,j in (W,0,T,1),(T,1,W,0):
        x=defaultdict(float);y=defaultdict(float);n=defaultdict(int)
        for r in R: x[r[i]]+=r[2]; y[r[i]]+=O[r[j]]; n[r[i]]+=1
        for k in x: A[k]=x[k]/y[k] if n[k]>=8 or i==0 else 1.
lg=lambda v:8*math.log2(v)
base=lg(400)-24        # tile terms are kept over 0 by an offset
off=24
def out(v): return str(max(0,min(255,round(v))))
print('/* made by tools/fit2.py: do not edit. 8 x log2 of clocks, less an offset */\n#define MARGIN2 %s'%(sys.argv[2] if len(sys.argv)>2 else '4'))
def term(b,g,t,k,m):
    for mm in list(range(m,8))+list(range(m,-1,-1)):
        if (b,g,t,k,mm) in W: return lg(W[b,g,t,k,mm])-base+off-off
    for bb in (1-b,):
        for mm in list(range(m,8))+list(range(m,-1,-1)):
            if (bb,g,t,k,mm) in W: return lg(W[bb,g,t,k,mm])-base
    return 200
J=lambda f,n:'{'+','.join(f(i) for i in range(n))+'}'
print('static const u8 walk2[2][2][2][8][8] = '+J(lambda b:J(lambda g:J(lambda t:J(lambda k:J(lambda m:out(term(b,g,t,k,m)),8),8),2),2),2)+';')
print('static const u8 tile2[2][32] = '+J(lambda g:J(lambda l:out(24+(lg(T[g,0,l]) if (g,0,l) in T else 0)),32),2)+';')
print('static const u8 cross2[2][32] = '+J(lambda g:J(lambda l:out(24+(lg(T[g,1,l]) if (g,1,l) in T else 0)),32),2)+';')
def bld(b,g,f,k):
    c=0
    for q in range(f,k):
        v=B.get((b,g,q,q+1)) or [x for (bb,gg,ff,kk),z in B.items() if ff==q and kk==q+1 for x in z] or [3000*4**q]
        c+=sum(v)/len(v)
    return lg(max(1,c*BETA))-base+24
print('static const u8 build2[2][2][8][8] = '+J(lambda b:J(lambda g:J(lambda f:J(lambda k:out(bld(b,g,f,k)) if k>f else '0',8),8),2),2)+';')
