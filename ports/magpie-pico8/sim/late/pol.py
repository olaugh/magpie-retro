# pol.py: ways to spend a number of seconds on a turn with 3-15 tiles in the bag, playing the leading plays out to the end
from an import *
import sys
def policy(q,K,sec,W,prior,el):
    st=q['st'][:K]; live=list(range(len(st))); t=q['cs']; tot=np.zeros(len(st)); n=0
    x=q['v'][:,:K]; x=x+W*np.sign(x)
    def score():
        a=tot[live]/n; w=n/(n+prior); return w*(a-a.mean())+(1-w)*(st[live]-st[live].mean())
    for j in range(len(x)):
        c=q['c'][j][live].sum()
        if t+c>sec or len(live)<2: break
        t+=c; tot[live]+=x[j][live]; n+=1
        s=score(); keep=max(2,int(np.ceil(K*el**n)))
        if len(live)>keep: live=[live[i] for i in sorted(np.argsort(-s,kind='stable')[:keep])]
    return (live[int(score().argmax())] if n else 0),t
def run(G,*a):
    r=np.array([(lambda k,t:(q['wp'][k]-q['wp'][0],q['eq'][k]-q['eq'][0],t))(*policy(q,*a)) for q in G]); n=len(r); return r.mean(0),r.std(0)/n**.5
if __name__=='__main__':
    print(len(Q),'missing',miss,tot)
    for lo,hi in((3,5),(6,8),(9,11),(12,15),(3,15)):
        G=[q for q in Q if lo<=q['bag']<=hi]; print('bag',lo,hi,'n',len(G),'ceiling wp %.2f eq %.2f'%(np.mean([q['wp'].max()-q['wp'][0] for q in G]),np.mean([q['eq'].max()-q['eq'][0] for q in G])),'round of 10 plays %.0f s'%np.mean([q['c'].sum(1).mean() for q in G]))
        for sec in(20,45,90,180):
            R=[(run(G,K,sec,W,p,el),K,W,p,el) for K in(4,6,10) for W in(0,20,60) for p in(0,4,10) for el in(.7,.85,1)]
            R.sort(key=lambda z:-z[0][0][0]); print('  %3d s'%sec,'median wp %.2f'%np.median([z[0][0][0] for z in R]),' | '.join('wp %+.2f (%.2f) eq %+.2f (%.2f) %.0fs K%d W%d p%d el%.2f'%(m[0],e[0],m[1],e[1],m[2],K,W,p,el) for (m,e),K,W,p,el in R[:3]))
