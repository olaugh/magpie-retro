import collections,random,sys
from dawg import lists
import numpy as np
from scipy.sparse import csr_matrix
from scipy.sparse.csgraph import maximum_bipartite_matching
def words(out,root):
    W=[]
    def go(i,s):
        for l,a,c in out[i]:
            t=s+(l,)
            if a: W.append(t)
            if c>=0: go(c,t)
    go(root,()); return W
def build(W):   # minimal graph, edge = (letter, accept, child)
    T=[{}]; 
    for w in W:
        n=0
        for i,l in enumerate(w):
            e=T[n].get(l)
            if e is None: e=T[n][l]=[False,-1]
            if i==len(w)-1: e[0]=True
            elif e[1]<0: e[1]=len(T); T.append({})
            if i<len(w)-1: n=e[1]
    ids={};out=[];m=[-1]*len(T)
    for n in range(len(T)-1,-1,-1):
        t=frozenset((l,e[0],m[e[1]] if e[1]>=0 else -1) for l,e in T[n].items())
        if t not in ids: ids[t]=len(out); out.append(t)
        m[n]=ids[t]
    return out,m[0]
def match(out,rounds=1):
    by=collections.defaultdict(list)
    for i,t in enumerate(out):
        for e in t: by[e].append(i)
    N=len(out); used=set(); inner={}
    # weights by size: match the largest first, then augment with smaller (matroid greedy = optimal by size)
    adj=[[] for _ in range(N)]
    for i,t in enumerate(out):
        e=min(t,key=lambda e:len(by[e]))
        adj[i]=[j for j in by[e] if len(out[j])>len(t) and t<out[j]]
    host={}
    sys.setrecursionlimit(100000)
    def aug(i,seen):
        for j in adj[i]:
            if j not in host: host[j]=i; return True
        for j in adj[i]:
            if j in seen: continue
            seen.add(j)
            if len(seen)>3000: return False
            if aug(host[j],seen): host[j]=i; return True
        return False
    outer=0
    for i in sorted(range(N),key=lambda i:-len(out[i])):
        if adj[i] and aug(i,set()): outer+=len(out[i])
    return host,sum(map(len,out))-outer
def stats(name,out):
    h,n=match(out); c=collections.Counter(len(t) for t in out)
    print(name,'lists',len(out),'edges',sum(map(len,out)),'distinct edges',len({e for t in out for e in t}),'packed',n,'carts %.2f'%(3*n/17152),dict(sorted(c.items())[:5]),flush=True)
if __name__=='__main__':
    o,r=lists()
    W=[w for w in words(o,r) if len(w)<=15]; print(len(W),'words')   # longer ones cannot be played
    if sys.argv[1]=='f': o,_=build(W); stats('forward',o)
    else:
        b,_=build([w[::-1] for w in W]); stats('backward',b)
