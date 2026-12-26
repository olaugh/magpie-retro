# turns.py [LABEL HZ] < bench output: means and worst by the number of blanks
import sys
hz=float(sys.argv[2]) if len(sys.argv)>2 else 7.67e6; R=[list(map(int,l.split()[1:])) for l in sys.stdin if l.startswith('T ')]
def row(n,q):
    if not q: return
    m=lambda i:sum(r[i] for r in q)/len(q); tot=[r[5]+r[6]+r[7] for r in q]
    print('%-22s %-9s %4d turns: rack %7.0f search %9.0f play %7.0f clocks; a turn %.2f s, worst %.2f s'%(sys.argv[1] if len(sys.argv)>1 else '',n,len(q),m(5),m(6),m(7),sum(tot)/len(q)/hz,max(tot)/hz))
for k in 0,1,2: row(['no blank','a blank','two'][k],[r for r in R if r[2]==k])
row('all',R); print('sum of equities',sum(r[8] for r in R))
