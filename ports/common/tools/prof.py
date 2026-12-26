# prof.py PCS SYMBOLS(name hexaddr per line) [N]: share of the samples by function
import sys,bisect,collections
S=sorted((int(a,16),n) for n,a in (l.split()[:2] for l in open(sys.argv[2]) if len(l.split())>1)); K=[a for a,_ in S]; c=collections.Counter(); t=0
for l in open(sys.argv[1]):
    x=int(l,16); i=bisect.bisect_right(K,x)-1; c[S[i][1] if i>=0 and x-K[i]<0x4000 else '?']+=1; t+=1
for n,k in c.most_common(int(sys.argv[3]) if len(sys.argv)>3 else 22): print('%5.1f%%  %s'%(100*k/t,n))
