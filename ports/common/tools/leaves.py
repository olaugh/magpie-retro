# how well do small leave tables stand in for the full one? 6-tile leaves from the 1-5 tile ones, by least squares
import struct,sys,itertools,random,array
d=open(sys.argv[1],'rb').read(); n,=struct.unpack_from('<I',d); K=struct.unpack_from(f'<{n}I',d,4); m,=struct.unpack_from('<I',d,4+4*n); V=array.array('h',d[8+4*n:8+4*n+2*m]); L=[]
def walk(i,p):
    while 1:
        x=K[i]; q=p+(x>>24,)
        if x>>23&1: L.append(q)
        if x&0x3fffff: walk(x&0x3fffff,q)
        if x>>22&1: return
        i+=1
walk(K[0]&0x3fffff,()); assert len(L)==m; D=dict(zip(L,V)); D[()]=0
from collections import Counter
print(sorted(Counter(map(len,L)).items()),'range',min(V)/8,max(V)/8)
random.seed(1); tiles=[l for l,c in enumerate([2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1]) for _ in range(c)]
S=[tuple(sorted(random.sample(tiles,6))) for _ in range(30000)]; y=[D[s] for s in S]
def f(s):
    q=[D[s[:i]+s[i+1:]] for i in range(6)]; mean=lambda k:sum(D[c] for c in itertools.combinations(s,k))/len(list(itertools.combinations(s,k)))
    return [1,sum(q)/6,mean(4),mean(3),mean(2),mean(1),max(q),min(q)]
X=[f(s) for s in S]
def fit(cols,name):
    k=len(cols); A=[[0.0]*(k+1) for _ in range(k)]; h=len(S)//2
    for r in range(h):
        x=[X[r][c] for c in cols]
        for i in range(k):
            for j in range(k): A[i][j]+=x[i]*x[j]
            A[i][k]+=x[i]*y[r]
    for i in range(k):
        p=A[i][i]
        for j in range(i,k+1): A[i][j]/=p
        for r in range(k):
            if r!=i:
                t=A[r][i]
                for j in range(i,k+1): A[r][j]-=t*A[i][j]
    w=[A[i][k] for i in range(k)]; e=[sum(w[i]*X[r][c] for i,c in enumerate(cols))-y[r] for r in range(h,len(S))]
    a=sorted(abs(t) for t in e); print('%-16s rms %.2f points, 95%% within %.2f'%(name,(sum(t*t for t in e)/len(e))**.5/8,a[int(.95*len(a))]/8),[round(t,3) for t in w])
fit([0],'nothing'); fit([0,1],'5s'); fit([0,1,2],'5s 4s'); fit([0,1,2,3,4,5],'5..1'); fit(list(range(8)),'5..1 max min')
