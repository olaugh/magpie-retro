import numpy as np
from approx import *
from math import comb
def wt(A):
    cnt=np.zeros((len(A),27),dtype=int)
    for i in range(A.shape[1]): np.add.at(cnt,(np.arange(len(A)),A[:,i]),1)
    T=np.array([[comb(D[l],c) for c in range(7)] for l in range(27)],float); return np.prod([T[l][cnt[:,l]] for l in range(27)],0)
def go(name,p,m5,m6):
    V=LV.copy()
    for k,ms in((5,m5),(6,m6)):
        A=block(k); r=rank(A); W=wt(A); w=W>0; X=feats(V,A,k,ms); q=np.sqrt(W[w]**p)[:,None]
        co=np.linalg.lstsq(X[w]*q,LV[r][w]*q[:,0],rcond=None)[0]; V[r]=np.where(w,X@co,0); e=(V[r]-LV[r])[w]/1000; ww=W[w]/W[w].sum()
        print(name,k,'plain sd %.3f likely-weighted %.3f'%(e.std(),np.sqrt((ww*e*e).sum())),np.round(co,4),flush=True)
    V.round().astype('<i4').tofile(S2+'lv_%s.bin'%name)
if __name__=='__main__':
    import sys
    go(*{'w':('w',1,(3,4),(4,5)),'v':('v',.5,(3,4),(4,5)),'x':('x',1,(2,3,4),(3,4,5))}[sys.argv[1]])
