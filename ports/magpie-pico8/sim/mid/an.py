# an.py: joins the judge's verdicts with the cartridge's samples and scores ways to spend the clock
import re,glob,sys,numpy as np
def norm(m):
    m=re.sub(r' +',' ',m.strip())
    if 'exch' in m.lower() or m.startswith('('): 
        x=re.search(r'ch ([A-Z?]+)',m)[1]; return 'ex '+''.join(sorted(x))
    f=m.split(' '); 
    if len(f)<2 or f[0].lower()=='pass': return 'pass'
    return f[0]+' '+re.sub(r'\(([^)]*)\)',lambda z:'.'*len(z[1]),f[1])
J={}
for f in ['judged.txt','judge_0.txt','judge_1.txt']:
    for l in open(f):
        p=l.rstrip('\n').split('|')
        if len(p)>1 and p[1]: J[int(p[0])]={norm(x.split(';')[0]):tuple(map(float,x.split(';')[1:3])) for x in '|'.join(p[1:]).split('/') if x.count(';')>=3}
D=[];miss=0;tot=0
for f in glob.glob('g_*.txt'):
    cur=None
    for l in open(f):
        if l[-1]!='\n': break
        p=l.rstrip('\n').split('|')
        if p[0]=='P':
            if cur: D.append(cur)
            cur=dict(i=int(p[1]),bag=int(p[2]),cs=float(p[3]),c=[x.split(';') for x in p[4:]],S=[])
        elif p[0]=='S': cur['S'].append([[float(y) for y in x.split(';')] for x in p[2:]])
    if cur: D.append(cur)
Q=[]
for d in D:
    if d['i'] not in J: continue
    j=J[d['i']]; n=[('ex '+''.join(sorted(c[0][3:])) if c[0].startswith('ex') else c[0]) for c in d['c']]; tot+=len(n)
    ok=[x in j for x in n]; miss+=len(n)-sum(ok)
    if not ok[0]:
        if '-v' in sys.argv: print('top missing',d['i'],n[0],list(j)[:4])
        continue
    if len([s for s in d['S'] if len(s)==len(n)])<16 or len(n)<2: continue
    K=[k for k in range(len(n)) if ok[k]]
    S=np.array([s for s in d['S'] if len(s)==len(n)])[:, K]; st=np.array([float(d['c'][k][1]) for k in K]); pm=np.array([float(d['c'][k][3]) for k in K])
    a1,e1,s1,p1,e2,ov,c1,c2=[S[:,:,x] for x in range(8)]
    Q.append(dict(i=d['i'],bag=d['bag'],cs=d['cs'],st=st,V1=st-pm-e1,V2=a1+e2-(e1-s1-p1),V1s=st-e1,c1=c1/30/.85,c2=c2/30/.85,wp=np.array([j[n[k]][0] for k in K]),eq=np.array([j[n[k]][1] for k in K])))
if __name__=='__main__': print('positions',len(Q),'plays not judged',miss,'of',tot)
