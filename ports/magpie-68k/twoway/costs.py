# costs.py FILE... : tables from what twoway wrote. 68000 clocks from the counts, by arc format (loops.sh measured the loops; the rest is counted from magpie-68k/engine/src/search68.s)
import sys
ev="parc larc ent pnode test hit htile node tarc thru arc lay desc word rec run est ldesc".split()
base=dict(parc=36,larc=30,ent=124,pnode=260,test=64,hit=250,htile=190,node=96,tarc=36,thru=54,arc=36,lay=440,desc=100,word=80,rec=0,run=2900,est=90,ldesc=266)
def fmt(scan,child):
    w=dict(base); d=scan-36
    for e in('parc','larc','tarc','arc'): w[e]+=d
    w['desc']+=child-86; w['ldesc']+=child-86; return w
AC=.12*0+.45*229+.40*171+.15*413   # near, popular, escape: shares of the static arcs with a child
F={'two planes, 3 bytes':fmt(36,86),'4 bytes':fmt(40,62),'arc-compressed':fmt(147,AC)}
names=["forward only","backward only","line, by estimate","line, hindsight","anchors with walls, greedy","anchors with walls, best by estimate","anchors with walls, hindsight","pairs, best by estimate","pairs, hindsight","bounds: forward only","bounds: backward only","bounds: line by estimate","bounds: run by run","bounds, best play known: forward","bounds, best play known: line","bounds, best play known: walls","bounds, best play known: pairs","bounds: run by run, by share","bounds: lines planned, walls","bounds: lines planned, pairs","bounds: run by run, true costs"]
P=[];N=[0]*9;X=[0]*8;cur=None
for fn in sys.argv[1:]:
    for l in open(fn):
        f=l.split()
        if f[0]=='P': cur=dict(zip(('game','turn','bag','board','blank','cell','plays'),map(int,f[1:])));cur['s']={};P.append(cur)
        elif f[0]=='S': cur['s'][int(f[1])]=dict(zip(ev,map(float,f[2:])))
        elif f[0] in 'AGL': cur[f[0]]=list(map(float,f[1:]))
        elif f[0]=='N': N=[a+int(b) for a,b in zip(N,f[1:])]
        elif f[0]=='X': X=[a+float(b) for a,b in zip(X,f[1:])]
have=[sum(p['cell']==c for p in P) for c in range(9)]
for p in P: p['w']=N[p['cell']]/have[p['cell']]
def clk(c,w): return sum(c[e]*w[e] for e in ev)
def stat(v): # (value, weight)
    v=sorted(v); t=sum(w for _,w in v); m=sum(a*w for a,w in v)/t; q=[]
    for z in(.5,.95):
        s=0
        for a,w in v:
            s+=w
            if s>=z*t: q.append(a);break
    return m,q[0],q[1]
if __name__=='__main__':
    print(len(P),'positions, by cell',have,'of turns seen',N)
    groups=[('all, as in games',lambda p:True)]+[(n+' blank'+'s'*(k!=1),lambda p,k=k:p['blank']==k) for k,n in enumerate(('no','one','two'))]+[(n,lambda p,k=k:p['cell']//3==k) for k,n in enumerate(('early','middle','late'))]
    for gn,g in groups:
        q=[p for p in P if g(p)]; print('\n==',gn,len(q)); w=F['two planes, 3 bytes']
        ref={0:None,9:None}
        for s in sorted(q[0]['s']):
            m=stat([(clk(p['s'][s],w),p['w']) for p in q]); b=0 if s<9 else 9
            if s==b: ref[b]=m
            c=lambda *a:sum(p['w']*sum(p['s'][s][e] for e in a) for p in q)/sum(p['w'] for p in q)
            print('%-38s arcs %8.0f nodes %7.0f plays %6.0f levels %7.0f | Kclk mean %7.0f median %7.0f 95%% %8.0f | %5.1f%% of forward'%(names[s],c('parc','larc','tarc','arc'),c('node','thru','pnode'),c('rec'),c('parc','larc'),m[0]/1e3,m[1]/1e3,m[2]/1e3,100*m[0]/ref[b][0]))
    print()
    for n,w in F.items(): print(n,' '.join('%s %.0f'%(names[s],stat([(clk(p['s'][s],w)/1e3,p['w']) for p in P])[0]) for s in sorted(P[0]['s'])))
    t=sum(p['w'] for p in P); print('A&J without levels: arcs, nodes, tiles',[round(sum(p['w']*p['A'][i] for p in P)/t) for i in range(3)])
    print('GADDAG all: arcs nodes lays plays through; best play:',[round(sum(p['w']*p['G'][i] for p in P)/t) for i in range(10)])
    for k in range(3): r=[p for p in P if p['blank']==k]; print('level sizes',k,[round(sum(p['L'][i] for p in r)/len(r)) for i in range(14)])
    if X[0]: print('cross checks: %d; arcs each %.1f forward, better way %.1f; letters in front %d: %.1f forward, %.1f backward; in the middle %d: %.1f'%(X[0],X[1]/X[0],X[7]/X[0],X[2],X[3]/X[2],X[4]/X[2],X[5],X[6]/X[5]))
