# stats.py NAME FREQ [HZ] < bench2 output: seconds a turn by blanks and phase. Means weighted by how often phase and blanks come in games (genpos COUNT)
import sys
hz=float(sys.argv[3]) if len(sys.argv)>3 else 8.0e6
fr=[list(map(int,l.split()[1:])) for l in open(sys.argv[2])]; tot=sum(map(sum,fr)); P=[]; M=[]; bad=0
for l in sys.stdin:
    if l[0]=='P': P.append(list(map(int,l.split()[1:])))
    elif l[0]=='M': M.append(int(l.split()[1]))
    elif l[0]!='L': print(l.strip())
N=['opening','bag over 60','26 to 60','1 to 25','bag empty']
# a cell without positions lends its weight to the others of its phase
w=[0]*len(P)
for ph in range(5):
    cells={b:[i for i,p in enumerate(P) if p[0]==ph and p[2]==b] for b in range(3)}; have=sum(fr[ph][b] for b in range(3) if cells[b])
    for b in range(3):
        for i in cells[b]: w[i]=fr[ph][b]/have*sum(fr[ph])/tot/len(cells[b])
m=sum(M)/len(M)
def row(n,ix):
    if not ix: return
    t=sorted((P[i][4]+P[i][5]+m)/hz for i in ix); W=sum(w[i] for i in ix) or 1; a=lambda f:sum(w[i]*f(P[i]) for i in ix)/W
    q=sorted(((P[i][4]+P[i][5]+m)/hz,w[i]) for i in ix); c=0; med=p95=q[-1][0]
    for x,y in q:
        if c<W/2<=c+y: med=x
        if c<W*.95<=c+y: p95=x; break
        c+=y
    print('%-12s %-14s %4d  mean %.3f  median %.3f  95%% %.3f  worst %.3f s | rack %.3f search %.3f cross checks %.3f'%(sys.argv[1],n,len(ix),a(lambda p:p[4]+p[5]+m)/hz,med,p95,t[-1],a(lambda p:p[4])/hz,a(lambda p:p[5])/hz,m/hz))
for b in range(3): row(['no blank','one blank','two blanks'][b],[i for i,p in enumerate(P) if p[2]==b])
for h in range(5): row(N[h],[i for i,p in enumerate(P) if p[0]==h])
row('all',list(range(len(P)))); print('equity differs from the frozen engine with whole leaves in',sum(p[6]!=p[7] for p in P),'of',len(P))
