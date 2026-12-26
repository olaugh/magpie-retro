"decode TSP's @OSW word files: 3 bytes a node: letter (0=A) | 0x20 last | 0x40 end of word | 0x80 pointer bit 16; pointer low,high, but high,low in nodes that end a word"
import sys,os
def words(f):
    b=open(f,"rb").read(); n=len(b)//3
    def nd(i):
        a,x,y=b[3*i:3*i+3]; p=(x<<8|y) if a&64 else (y<<8|x); return a&31,a&32,a&64,p|(65536 if a&128 else 0)
    # root: the A..Z list from which most words can be made (fillers stand at the end of each 682-node page)
    C={}; m=min(n,b.rfind(b"Copyright")//3-60)
    def cnt(i,d=0):
        if i in C: return C[i]
        if d>20: return 0
        j=i;t=0
        for _ in range(40):
            if j>=n: break
            l,e,w,p=nd(j); t+=bool(w)+(cnt(p,d+1) if p else 0); j+=1
            if e: break
        C[i]=t; return t
    best=max((cnt(i),i) for i in range(1,m)); best=(best[1],best[0])
    W=[]; bad=0
    def go(i,s):
        nonlocal bad
        while True:
            if i>=n or len(s)>16: bad+=1; return
            l,e,w,p=nd(i); t=s+chr(65+l)
            if w: W.append(t)
            if p: go(p,t)
            if e: return
            i+=1
    if best is None: return None,[],0
    go(best[0],""); return best,W,bad
if __name__=="__main__":
    d=sys.argv[1]; S={}
    for f in sorted(os.listdir(d)):
        if f.startswith("@"):
            r,W,bad=words(d+"/"+f); S[f]=set(W); print(f,"root",r,"words",len(W),"distinct",len(S[f]),"bad",bad,W[:4],W[-2:])
    for k,v in S.items(): open(f"{sys.argv[2]}/tsp{k[1:]}.txt","w").write("\n".join(sorted(v))+"\n")
    import collections
    big=S["@OSW.1-6"]
    for y in "1234":
        o=set(open(os.path.expanduser(f"~/sources/dec21-ospd/osw/OSW{y}.txt")).read().split()); o9={w for w in o if len(w)<=9}; b9={w for w in big if len(w)<=9}
        print("OSW"+y,len(o),"extra in TSP",len(big-o),"missing",len(o-big),"| up to 9 letters: extra",len(b9-o9),"missing",len(o9-b9),sorted(b9-o9)[:6],sorted(o9-b9)[:6])
    print("by length",sorted(collections.Counter(map(len,big)).items()))
