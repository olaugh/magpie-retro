# deep.py < output of host/deep.c : points and wins for each setting, against the first
import sys,math
R={'p':[],'e':[]}
for l in sys.stdin:
    w=l.split(); R[w[0]].append(list(map(int,w[1:])))
for k,N in (('p',(1,2,3,5,8,12)),('e',(1,10,24,48,100,200))):
    X=R[k]
    if not X: continue
    m=len(X); print({'p':'one in the bag: plays compared','e':'bag empty: searches'}[k],m,'positions')
    for j in range(len(X[0])):
        d=[x[j]-x[0] for x in X]; a=sum(d)/m; s=math.sqrt(sum((y-a)**2 for y in d)/m/m); w=[((x[j]>0)-(x[j]<0)-(x[0]>0)+(x[0]<0))/2 for x in X]; b=sum(w)/m; t=math.sqrt(sum((y-b)**2 for y in w)/m/m)
        print('  %4d: %+.2f points (+-%.2f), %+.2f%% wins (+-%.2f)'%(N[j],a,s,100*b,100*t))
