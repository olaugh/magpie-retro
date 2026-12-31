from an import *
import numpy as np
print('positions',len(Q),'not judged',miss,'of',tot)
rng=np.random.default_rng(1)
def rep(name,f):
    r=np.array([f(q) for q in Q]); g,w,t=r.T; n=len(r)
    print('%-26s wp %+.2f (%.2f)  eq %+.2f (%.2f)  s %.1f'%(name,w.mean(),w.std()/n**.5,g.mean(),g.std()/n**.5,t.mean()))
def pick(q,k,t): return q['eq'][k]-q['eq'][0],q['wp'][k]-q['wp'][0],t
rep('best by judge wp',lambda q:pick(q,int(q['wp'].argmax()),0)); rep('best by judge eq',lambda q:pick(q,int(q['eq'].argmax()),0))
for V,two in(('V1',0),('V1s',0),('V2',1)):
  for K in(4,8):
    for n in(4,8,16):
      for w in(.3,.6,1):
        def f(q):
            v=q[V][:n,:K]; k=int((w*(v.mean(0)-v.mean())+(1-w)*(q['st'][:K]-q['st'][:K].mean())).argmax())
            return pick(q,k,(q['c1'][:n,:K]+two*q['c2'][:n,:K]).sum())
        rep('%s K%d n%d w%.1f'%(V,K,n,w),f)
