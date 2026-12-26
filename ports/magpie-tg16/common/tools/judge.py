# judge.py MAGPIE_DIR FILES.. : host/judge.c's verdicts against native MAGPIE's, the same plays simulated with ITER iterations at 2 and 5 plies.
import sys,os,re,subprocess,math
from concurrent.futures import ThreadPoolExecutor
D=sys.argv[1]; IT=int(os.environ.get('ITER','60000')); pos={}
for tag in sys.argv[2:]:
    name,fn=tag.split('='); cur=None
    for l in open(fn):
        w=l.split()
        if l[0]=='G': cur=pos.setdefault(int(w[1]),{'bag':int(w[2]),'in':int(w[3]),'v':{}}); cur['v'][name]={}
        elif l[0]=='C': cur['cgp']=l[2:].strip()
        elif l[0]=='M': cur['m']=[x.strip() for x in l[2:].split(',')]
        elif l[0]=='E': cur['eq']=[int(x)/8 for x in w[1:]]
        elif l[0]=='S': cur['v'][name][int(w[1])]=[tuple(map(float,x.split(','))) for x in w[2:]]
def native(job):
    ids,pl=job; c='set -lex NWL23 -wmp true -threads 1 -plies %d -it %d -scond none -sr rr %s -numplays 15 -savesettings false -autosavegcg false\n'%(pl,IT,os.environ.get('MOPT',''))
    for g in ids: c+='cgp '+pos[g]['cgp']+'\naddmoves '+', '.join(pos[g]['m'])+'\nsim\n'
    out=subprocess.run(['./bin/magpie'],input=c+'quit\n',capture_output=True,text=True,cwd=D).stdout; res={}; cur=None; k=-1
    for l in out.split('\n'):
        if 'Move ' in l and ' Wp ' in l: k+=1; cur=res.setdefault(ids[k],{}); e=l.index('Lv'); a=l.index('Move'); 
        m=re.search(r'(\d+): (.+?)\s{2,}|(\d+): (\S+ \S+) ',l[40:]) if cur is not None else None
        if m:
            r=l[40+m.start():]; mv=re.match(r'\d+: (\S+(?: \S+)?)',r)[1]
            t=re.findall(r'-?\d+\.\d+',r); cur[re.sub(r'[()]','',mv).replace('exch','ex').strip()]=(float(t[0]),float(t[1]))
    return pl,res,out
if __name__=='__main__':
    ids=sorted(pos); jobs=[(ids[i::7],pl) for i in range(7) for pl in (2,5)]; N={2:{},5:{}}
    with ThreadPoolExecutor(int(os.environ.get('CORES','12'))) as ex:
        for pl,r,o in ex.map(native,jobs): N[pl].update(r); last=o
    def ref(pl,g):
        r=N[pl].get(g,{}); v=[]
        for m in pos[g]['m']:
            if m not in r: return None
            v.append(r[m])
        return v
    ok=[g for g in ids if ref(2,g) and ref(5,g)]; print(len(ids),'positions,',len(ok),'read back')
    if len(ok)<len(ids)*.8:
        g=[g for g in ids if g not in ok][0]; print(pos[g]['m'],N[2].get(g)); 
    def lead(g): x=pos[g]['cgp'].split(' ')[2].split('/'); return int(x[0])-int(x[1])
    def loss(v,i,g): b=max(range(len(v)),key=lambda j:v[j][0]+50/(1+math.exp(-(v[j][1]+lead(g))/100))); return v[b][0]-v[i][0], v[b][1]-v[i][1]
    def stat(name,f,base):
        d=[(f(g),loss(ref(base,g),pos[g]['in'],g)) for g in ok]; n=len(d); out='%-34s'%name
        for k,u in ((0,'%'),(1,' pts')):
            if d[0][0][k] is None: out+=' '*46; continue
            e=[a[k]-b[k] for a,b in d]; x=[a[k] for a,b in d]; y=[b[k] for a,b in d]; mx=sum(x)/n; my=sum(y)/n
            r=sum((p-mx)*(q-my) for p,q in zip(x,y))/math.sqrt(sum((p-mx)**2 for p in x)*sum((q-my)**2 for q in y)+1e-9)
            out+='  bias %+5.2f, off by %5.2f%s, r %.3f  '%(sum(e)/n,math.sqrt(sum(q*q for q in e)/n),u,r)
        print(out)
    for base in (2,5):
        L=[loss(ref(base,g),pos[g]['in'],g) for g in ok]; print('\nagainst MAGPIE at %d plies: the weaker player loses %.2f%% and %.2f points a turn'%(base,sum(x[0] for x in L)/len(L),sum(x[1] for x in L)/len(L)))
        stat('static equity',lambda g:(None,max(pos[g]['eq'])-pos[g]['eq'][pos[g]['in']]),base)
        if base==5: stat('MAGPIE at 2 plies',lambda g:loss(ref(2,g),pos[g]['in'],g),base)
        for name in pos[ok[0]]['v']:
            for s in (25,50,100,200,400,800,3200): stat('%s, %d samples'%(name,s),lambda g:loss(pos[g]['v'][name][s],pos[g]['in'],g),base)
