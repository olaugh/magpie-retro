# lex.py WORDS.txt GAME.gcg OUT.bin: a small GADDAG in the consoles' format: every word the game's board ever shows, all of two letters and some hundreds more. Addresses from 0
import random,re,sys
allw=open(sys.argv[1]).read().split(); full=set(allw); random.seed(5); W={x for x in allw if len(x)==2}
b=[[' ']*15 for _ in range(15)]
for l in open(sys.argv[2]):
    t=l.split()
    if l[0]!='>' or t[1][0]=='(' or t[2][0]=='-': continue
    m=re.fullmatch(r'(?:(\d+)([A-O])|([A-O])(\d+))',t[2]); d=m[1] is None; r,c=int(m[1] or m[4])-1,ord(m[2] or m[3])-65
    for i,ch in enumerate(t[3]):
        if ch!='.': b[r+i*d][c+i*(not d)]=ch.upper()
    for q in [''.join(x) for x in b]+[''.join(x) for x in zip(*b)]:
        for w in q.split():
            if len(w)>1: assert w in full or len(w)<2,w; W.add(w)
W|=set('HEX MAX HEXA EX HEME HAME WELK TWP AWK TUP DUP SPREAD JOE JO SOJA DEMO'.split())&full
W|=set(random.sample([x for x in allw if len(x)==3],220)); W|=set(random.sample([x for x in allw if 4<=len(x)<=5 and not set(x)&set('QXZKV')],330)); W|=set(random.sample([x for x in allw if len(x)==7 and len(set(x)&set('AEINORST'))>=6],25))
root={}
def add(s):
    n=root
    for k,ch in enumerate(s):
        e=n.setdefault(ch,[False,{}])
        if k==len(s)-1: e[0]=True
        n=e[1]
for w in sorted(W):
    for i in range(1,len(w)+1): add([ord(c)-64 for c in w[:i][::-1]]+([0]+[ord(c)-64 for c in w[i:]] if i<len(w) else []))
memo={}; lists=[]
def mk(n):
    if not n: return -1
    k=tuple((l,n[l][0],mk(n[l][1])) for l in sorted(n))
    if k not in memo: memo[k]=len(lists); lists.append(k)
    return memo[k]
r=mk(root); pos=[0]*len(lists); p=4
for i in reversed(range(len(lists))): pos[i]=p; p+=sum(4 if a[2]>=0 else 2 for a in lists[i])
o=bytearray(p)
def far(at,fl,ad): o[at]=0x80|fl; o[at+1]=ad>>16; o[at+2]=ad>>8&255; o[at+3]=ad&255
far(0,0x40,pos[r])
for i,l in enumerate(lists):
    q=pos[i]
    for j,(c,acc,ch) in enumerate(l):
        f=c|(0x40 if j==len(l)-1 else 0)|(0x20 if acc else 0)
        if ch>=0: far(q,f,pos[ch]); q+=4
        else: o[q]=f; q+=2
assert p<=65536; open(sys.argv[3],'wb').write(o); print(len(W),'words,',p,'bytes')
