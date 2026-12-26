# sims.py HZ A:B:...: seconds an iteration (times.c with SIMS), and in how many positions the plays won as often as in A
import sys
R=lambda n:[l.split() for l in open(f'b_{n}/out') if l[0]=='S' and l[1]==' ']
for g in sys.argv[2:]:
    ns=g.split(':'); b=R(ns[0])
    for n in ns:
        r=R(n); t=sorted(int(x[2])/float(sys.argv[1]) for x in r); q=lambda f:t[min(len(t)-1,int(f*len(t)))]
        print('%-14s %d positions: mean %.2f median %.2f 95%% %.2f worst %.2f; same wins %d'%(n,len(t),sum(t)/len(t),q(.5),q(.95),t[-1],sum(x[4]==y[4] and x[3]==y[3] for x,y in zip(b,r))))
