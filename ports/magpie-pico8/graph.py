# the word graph as a bit stream. A node: letter 5, ends a word 1, ends the list 1, child 2 (0 none, 1 the next new list, 2 address of 18 bits)
import os,collections
from dawg2 import build,match
PAGE=32700; CART=17152
def text(lex): 
    L=[l.split()[0].strip().upper() for l in open(os.path.join(os.environ['MAGPIE'],'data/lexica/%s.txt'%lex)) if l.strip()]
    return [tuple(ord(c)-64 for c in w) for w in L if len(w)<=15]
def make(lex):
    W=text(lex); out,root=build(W); host,_=match(out)
    if root in host.values(): host={a:b for a,b in host.items() if b!=root}
    while 1:
        inner=set(host.values()); up={b:a for a,b in host.items()}
        def nodes(i):
            r=[]; ch=[i]
            while ch[-1] in host: ch.append(host[ch[-1]])
            for a,b in zip(ch,ch[1:]+[None]): r.append((a,sorted(out[a]-(out[b] if b is not None else frozenset()))))
            return r
        q=[root]; seen={root}; h=0
        while h<len(q):
            for a,ns in nodes(q[h]):
                for l,ac,c in ns:
                    if c>=0 and c not in inner and c not in seen: seen.add(c); q.append(c)
            h+=1
        left=[i for i in range(len(out)) if i not in inner and i not in seen]
        if not left: break
        # lists nothing emitted points to: free the lists nested in them that are pointed to
        ptr={c for i in q for a,ns in nodes(i) for _,_,c in ns if c in inner}; n=0
        for c in ptr:
            t=c
            while t in up: t=up[t]
            if t not in seen: del host[up[c]]; n+=1
        print('freed',n)
    pos={}; seq=[]; pg,o=0,1
    for i in q:
        if o>PAGE-26: pg+=1; o=1
        for a,ns in nodes(i):
            pos[a]=(pg,o)
            for x in ns: seq.append([x,0,(pg,o)]); o+=1
        seq[-1][1]=1
    seen={root}; b=bytearray(); acc=0; nb=0; left=CART
    def flush():
        nonlocal acc,nb,b
        while nb>0: b.append(acc&255); acc>>=8; nb-=8
        nb=0; acc=0
    for (l,ac,c),e,_ in seq:
        if (len(b)%CART if len(b)%CART or nb else 0)>CART-5:   # fewer than 5 bytes left: next cartridge
            flush(); b+=bytes(-len(b)%CART)
        kind=0 if c<0 else 2 if c in inner or c in seen else 1
        if kind==1: seen.add(c)
        acc|=(l|int(ac)<<5|e<<6|kind<<7)<<nb; nb+=9
        if kind==2: acc|=(pos[c][1]|pos[c][0]<<15)<<nb; nb+=18
        while nb>=8: b.append(acc&255); acc>>=8; nb-=8
    flush(); b+=bytes(-len(b)%CART)
    print(lex,'words',len(W),'nodes',len(seq),'pages',pg+1,'last',o,'carts',len(b)//CART)
    return bytes(b),len(seq),W
if __name__=='__main__':
    import sys; make(sys.argv[1])
