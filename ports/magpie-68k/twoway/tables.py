# tables.py FILE...: the tables of TWOWAY.md. Means as in games: every cell weighs what its turns do in the games seen
import sys, costs as c
w=c.F['two planes, 3 bytes']; P=c.P; S=sorted(P[0]['s'])
G=[('all',lambda p:1),('no blank',lambda p:p['blank']==0),('one',lambda p:p['blank']==1),('two',lambda p:p['blank']==2),('early',lambda p:p['cell']<3),('middle',lambda p:3<=p['cell']<6),('late',lambda p:p['cell']>5)]
def T(f,g): m=c.stat([(f(p)/1e3,p['w']) for p in P if g(p)]); return '%d / %d / %d'%m
print(len(P),'positions; cells',c.have,'of',c.N)
print('| Kclk mean / median / 95% |',' | '.join(n for n,_ in G),'|')
for s in S: print('|',c.names[s],'|',' | '.join(T(lambda p:c.clk(p['s'][s],w),g) for _,g in G),'|')
for i,n in ((0,'GADDAG, all plays'),(5,'GADDAG, bounds')): print('|',n,'(164 an arc) |',' | '.join(T(lambda p:p['G'][i]*164,g) for _,g in G),'|')
t=sum(p['w'] for p in P); M=lambda f:sum(f(p)*p['w'] for p in P)/t
print('\n| counts, mean | arcs | of them levels | nodes | tiles laid | words ended | plays valued |')
for s in S:
    q=lambda *a:M(lambda p:sum(p['s'][s][e] for e in a)); print('| %s | %.0f | %.0f | %.0f | %.0f | %.0f | %.0f |'%(c.names[s],q('parc','larc','tarc','arc'),q('parc','larc'),q('node','thru','pnode'),q('lay','ent'),q('word'),q('rec')))
a=[M(lambda p:p['A'][i]) for i in range(3)]; g=[M(lambda p:p['G'][i]) for i in range(10)]
print('| plain A&J, no levels | %.0f | 0 | %.0f | %.0f |'%tuple(a)); print('| GADDAG all | %.0f | | %.0f | %.0f | | %.0f |\n| GADDAG bounds | %.0f | | %.0f | %.0f | | %.0f |'%(g[0],g[1]+g[4],g[2],g[3],g[5],g[6]+g[9],g[7],g[8]))
print('\nformats, Kclk mean / median / 95%, all')
for s in S: print('|',c.names[s],'|',' | '.join('%d / %d / %d'%c.stat([(c.clk(p['s'][s],f)/1e3,p['w']) for p in P]) for f in c.F.values()),'|')
