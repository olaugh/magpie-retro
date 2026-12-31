# packs the word graph: node lists in any letter order, a list that is part of another shares its tail. 3 bytes a node
import struct,sys,collections,random
import os
from leaves import S
raw=open(S+'kwg.bin','rb').read(); K=struct.unpack('<%dI'%(len(raw)//4),raw)
def lists():
    memo={};ids={};out=[]
    sys.setrecursionlimit(10000)
    def go(a):
        if a==0: return -1
        if a in memo: return memo[a]
        L=[];j=a
        while 1:
            x=K[j]; L.append((x>>24,(x>>23)&1,go(x&0x3fffff)))
            if x&(1<<22): break
            j+=1
        t=frozenset(L)
        if t not in ids: ids[t]=len(out); out.append(t)
        memo[a]=ids[t]; return ids[t]
    r=go(K[0]&0x3fffff); return out,r
def pack(seed=1):
    out,root=lists(); by=collections.defaultdict(list)
    for i,t in enumerate(out):
        for e in t: by[e].append(i)
    # each list may sit in the tail of one bigger list; each bigger list carries one smaller. largest gain first
    inner={};outer={}
    order=sorted(range(len(out)),key=lambda i:-len(out[i]))
    for i in order:
        t=out[i]; e=min(t,key=lambda e:len(by[e])); best=None
        for j in by[e]:
            if j!=i and j not in inner and len(out[j])>len(t) and t<out[j]:
                if best is None or len(out[j])<len(out[best]): best=j
        if best is not None: inner[best]=i; outer[i]=best
    return out,root,inner,outer
if __name__=='__main__':
    out,root,inner,outer=pack(); n=sum(len(t) for i,t in enumerate(out) if i not in outer)
    print('lists',len(out),'nodes',n,'bytes',3*n,'carts',3*n/17152)
