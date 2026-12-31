import numpy as np,struct,os
LEX=os.environ.get('LEX','NWL23'); PRE=LEX[:3].lower()  # which word list: NWL23 or CSW24
from math import comb
HERE_=os.path.dirname(os.path.abspath(__file__)); DATA=HERE_+'/build/'; S=HERE_+'/../magpie-picotron/build/%s/'%LEX  # tables made by the Picotron port's mkcart.sh
LV=np.frombuffer(open(S+'lvr.bin','rb').read(),'<i4').astype(float)
BS=[0,0]; 
# blockstart: sizes C(26+k,k); block for k starts after smaller ones (k=0 has 1)
st=[0]
for k in range(8): st.append(st[-1]+comb(26+k,k))
D=[2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1]
import itertools
def block(k):
    A=np.array(list(itertools.combinations_with_replacement(range(27),k)),dtype=np.int64)
    return A
def rank(A):
    k=A.shape[1]; r=np.full(len(A),st[k],dtype=np.int64)
    for i in range(k):
        a=A[:,i]; x=np.ones(len(A),dtype=np.int64)
        for j in range(i+1): x=x*(a+j)//(j+1)
        r+=x
    return r
if __name__=='__main__':
    print(len(LV),st)
    P={}
    for k in range(1,7):
        A=block(k); r=rank(A); cnt=np.zeros((len(A),27),dtype=np.int8)
        for i in range(k): np.add.at(cnt,(np.arange(len(A)),A[:,i]),1)
        real=(cnt<=np.array(D)).all(1); v=LV[r]; X=[np.ones(len(A))]
        subs={}
        for m in range(1,k):
            s=np.zeros(len(A))
            for c in itertools.combinations(range(k),m): s+=LV[rank(A[:,list(c)])]
            X.append(s)
        X=np.stack(X,1); w=real
        co=np.linalg.lstsq(X[w],v[w],rcond=None)[0]; e=(v-X@co)[w]
        print(k,'n',len(A),'real',w.sum(),'sd',round(v[w].std()/1000,2),'range',v[w].min()/1000,v[w].max()/1000,'resid sd',round(e.std()/1000,3),'coef',np.round(co,3)); 
