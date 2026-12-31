# writes approximate copies of the leave and utility tables, to see what they cost in play
import numpy as np,itertools
from leaves import *
S2=DATA+'p8_%s/'%PRE; os.makedirs(S2,exist_ok=True)
def feats(V,A,k,ms):
    X=[np.ones(len(A))]
    for m in ms:
        s=np.zeros(len(A))
        for c in itertools.combinations(range(k),m): s+=V[rank(A[:,list(c)])]
        X.append(s)
    return np.stack(X,1)
def real(A):
    cnt=np.zeros((len(A),27),dtype=np.int8)
    for i in range(A.shape[1]): np.add.at(cnt,(np.arange(len(A)),A[:,i]),1)
    return (cnt<=np.array(D)).all(1)
def run(name,resid4,resid5,ms5,ms6):
    V=LV.copy(); V[1:31465]=np.round(V[1:31465]/4)*4
    for k,ms,q in((5,ms5,resid5),(6,ms6,0)):
        A=block(k); r=rank(A); w=real(A); X=feats(V,A,k,ms); co=np.linalg.lstsq(X[w],LV[r][w],rcond=None)[0]; p=X@co
        if q: p=p+np.clip(np.round((LV[r]-p)/q),-8,7)*q
        V[r]=np.where(w,np.round(p),0); e=(V[r]-LV[r])[w]/1000; print(name,k,'error sd %.3f max %.1f'%(e.std(),abs(e).max()),np.round(co,4),flush=True)
    V.astype('<i4').tofile(S2+'lv_%s.bin'%name)
if __name__=='__main__':
    run('a',0,0,(1,2,3,4),(1,2,3,4,5)); run('b',0,0,(3,4),(4,5)); run('c',0,200,(3,4),(4,5)); run('d',0,0,(4,),(5,))
    U=np.frombuffer(open(S+'ut.bin','rb').read(),'<i2').reshape(-1,1201).astype(float)
    for st in (4,8,20):
        x=np.arange(1201); g=np.arange(0,1201,st); Y=np.stack([np.interp(x,g,np.round(u[g]/80)*80) for u in U]); print('ut',st,'max err by bag',np.abs(Y-U).max(1)[[0,1,2,5,10,30,86]].astype(int),'rms',np.sqrt(((Y-U)**2).mean())); Y.round().astype('<i2').tofile(S2+'ut_%d.bin'%st)
