"""bothsides.py IN OUT: common/review.c for a game that MAGPIE plays against itself too: then the turns of both sides are judged (WATCHED), each with a place of its own for its simulation, and the
summary is about the side `whom`. A person's game comes out as before. A review.c that knows of WATCHED by itself only gets the names it asks for"""
import sys
s=open(sys.argv[1]).read()
def sub(a,b,n):
    global s
    if s.count(a)!=n: sys.exit('bothsides.py: review.c is not as it was: %d of %d x %s'%(s.count(a),n,a))
    s=s.replace(a,b)
inc='#include "sim.h"\n'; names=inc+'extern u8 whom;\n#define WATCHED G.j[0].spare\n#define KEPTS MAXTURNS\n'
if 'WATCHED' in s: sub(inc,names,1)
else:
    m='static u8 mover(u8 i) { return (u8)(G.turn ^ ((G.n - i) & 1)); }\n'
    sub(inc,names,1); sub('if (!(i & 1)) v_kept(&ke, i >> 1, 1);','v_kept(&ke, i, 1);',1)
    sub('mover(i) == you','ours(i)',3); sub('if (mover(i) != you || !sim.n)','if (!ours(i) || !sim.n)',1); sub('if (mover(i) != you || !G.t[i].rank)','if (mover(i) != whom || !G.t[i].rank)',1)
    sub('v_kept(&ke, i >> 1,','v_kept(&ke, place(i),',3)
    sub(m,m+'static u8 ours(u8 i) { return WATCHED || mover(i) == you; }\nstatic u8 place(u8 i) { return WATCHED ? i : i >> 1; }\n',1)
open(sys.argv[2],'w').write(s)
