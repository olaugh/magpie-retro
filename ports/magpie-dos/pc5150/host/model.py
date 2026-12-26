# model.py STEPS OUT...: clocks measured on the emulated 5150 (bench.c) against what the host counted for the same turns, least squares, then the time of every turn counted
import sys
S={}
for l in open(sys.argv[1]):
    w=list(map(int,l.split())); S[w[0],w[1]]=w[2:]
X=[];Y=[];U=[];B=[]
for f in sys.argv[2:]:
    for l in open(f):
        w=l.split()
        if len(w)==6 and w[0].isdigit():
            k=(int(w[0]),int(w[1]))
            if k[1]==0: continue        # the first play has no bounds to work out
            s=S[k]; X.append([1,(s[1]+s[2]),s[5]+0*s[3],s[4]]); Y.append(int(w[4])); U.append(int(w[3])); B.append(int(w[2]))
n=len(X[0]); wt=[1/y for y in Y]
A=[[sum(w*w*a[i]*a[j] for a,w in zip(X,wt)) for j in range(n)]+[sum(w*w*a[i]*y for a,y,w in zip(X,Y,wt))] for i in range(n)]
for i in range(n):
    p=A[i][i]; A[i]=[x/p for x in A[i]]
    for r in range(n):
        if r!=i: t=A[r][i]; A[r]=[x-t*y for x,y in zip(A[r],A[i])]
c=[a[n] for a in A]; print('clocks a turn = %.0f + %.0f an arc + %.0f a tile laid + %.0f an entry tested'%tuple(c))
e=[sum(p*q for p,q in zip(c,x))/y-1 for x,y in zip(X,Y)]; print(len(Y),'turns; error rms %.1f%%, worst %.1f%%'%(100*(sum(x*x for x in e)/len(e))**.5,100*max(map(abs,e))))
H=4772727.
setup=sorted(u for u in U if u>200000); setup=sum(setup)/len(setup); print('rack and leaves %.2f s'%(setup/H))
def show(name,v):
    v=sorted(v); 
    if v: print('%-26s %4d turns: mean %.1f s, median %.1f, 90%% %.1f, 99%% %.1f, worst %.1f'%(name,len(v),sum(v)/len(v),v[len(v)//2],v[int(.9*len(v))],v[int(.99*len(v))],v[-1]))
for b,name in ((0,'measured, no blank'),(1,'measured, a blank'),(2,'measured, two blanks')): show(name,[(y+u)/H for y,u,k in zip(Y,U,B) if k==b])
T={0:[],1:[]}
for (g,t),s in S.items():
    if t: T[s[0]].append((sum(p*q for p,q in zip(c,[1,s[1]+s[2],s[5],s[4]]))+setup)/H)
show('all counted, no blank',T[0]); show('all counted, blanks',T[1])
