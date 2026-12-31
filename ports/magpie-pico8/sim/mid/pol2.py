# pol2.py: spends a fixed number of seconds a turn: static search, then rounds over plays that are still close, dropping the worst
from an import *
def policy(q,V,two,K,sec,w,win,drop,smin):
    st=q['st'][:K]; c=q['c1']+(q['c2'] if two else 0); live=[k for k in range(len(st)) if st[0]-st[k]<win]; t=q['cs']/30/.85; tot=np.zeros(len(st)); n=0
    if len(live)<2 or q['bag']<smin: return 0,t
    def score(n): x=tot[live]/n; ww=w*n/(n+drop); return ww*(x-x.mean())+(1-ww)*(st[live]-st[live].mean())
    for j in range(len(q[V])):
        cost=c[j][live].sum()
        if t+cost>sec: break
        t+=cost; tot[live]+=q[V][j][live]; n+=1
        s=score(n); keep=max(2,int(np.ceil(K*.75**n)))
        if len(live)>keep: live=[live[i] for i in sorted(np.argsort(-s)[:keep])]
    return (live[int(score(n).argmax())] if n else 0),t
if __name__=='__main__':
    R=[]
    for sec in(12,24,48,110):
        res=[]
        for V,two in(('V1s',0),('V2',1)):
          for K in(3,4,6,8):
            for win in(4,8,99):
              for w,dr in((.5,0),(.7,0),(1,4),(1,8),(1,16)):
                r=np.array([(lambda k,t:(q['wp'][k]-q['wp'][0],q['eq'][k]-q['eq'][0],t))(*policy(q,V,two,K,sec,w,win,dr,0)) for q in Q]); n=len(r)
                res.append((r[:,0].mean()+r[:,1].mean()*.25,r[:,0].mean(),r[:,0].std()/n**.5,r[:,1].mean(),r[:,1].std()/n**.5,r[:,2].mean(),V,K,win,w,dr))
        res.sort(reverse=True); print('--',sec,'s a turn; median policy %.3f'%np.median([x[0] for x in res]))
        for x in res[:7]: print('wp %+.2f (%.2f) eq %+.2f (%.2f) s %.0f  %s K%d win%d w%.1f shrink%d'%x[1:])
