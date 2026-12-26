# same.py A:B ...: do two runs of times.c find the same equities, the same plays; and does B find what genpos expects (whole leaves)
import sys
R=lambda n:[l.split() for l in open(f'b_{n}/out') if l[0]=='P']
for p in sys.argv[1:]:
    a,b=p.split(':'); x,y=R(a),R(b); print(p,len(x),len(y),'equity differs',sum(p[7]!=q[7] for p,q in zip(x,y)),'another play',sum(p[9]!=q[9] for p,q in zip(x,y)),'expected differs',sum(q[7]!=q[8] for q in y))
