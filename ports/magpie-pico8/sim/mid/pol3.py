# by tiles in the bag: what is there to win, and what blended sampling gets (16 samples, 8 plays)
from pol2 import *
for lo,hi in((3,9),(10,19),(20,39),(40,59),(60,80)):
    G=[q for q in Q if lo<=q['bag']<=hi]; n=len(G); o='bag %d-%d n %d'%(lo,hi,n)
    J=np.array([q['wp'].max()-q['wp'][0] for q in G]); o+=' | ceiling wp %.2f'%J.mean()
    for nm,V,two,K,sec,w in(('reply',"V1s",0,6,48,.5),('two moves',"V2",1,6,110,.3)):
        r=np.array([(lambda k,t:(q['wp'][k]-q['wp'][0],q['eq'][k]-q['eq'][0]))(*policy(q,V,two,K,sec,w,8,0,0)) for q in G]); o+=' | %s wp %+.2f (%.2f) eq %+.2f (%.2f)'%(nm,r[:,0].mean(),r[:,0].std()/n**.5,r[:,1].mean(),r[:,1].std()/n**.5)
    print(o)
