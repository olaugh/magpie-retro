# times.py OUT.TXT..: play86's times by blanks on the rack, and what each side takes for a whole game. Seconds on the 5150: a turn is everything from the rack to the cross checks after the play
import sys
R=[]
for k,f in enumerate(sys.argv[1:]):
    for l in open(f):
        w=l.split()
        if len(w)==11 and w[0].isdigit(): R.append([(k,int(w[0]))]+[int(x) for x in w[1:]])
S=4772727.; q=lambda v,p: sorted(v)[min(len(v)-1,int(p*len(v)))]
def row(n,r):
    if not r: return
    t=[(x[5]+(x[7] or x[6])+x[8])/S for x in r]; print('%-26s %6d turns  mean %6.2f  median %6.2f  90%% %6.2f  99%% %6.2f  worst %6.2f    rack %.2f  search %.2f  play %.2f'%(n,len(r),sum(t)/len(t),q(t,.5),q(t,.9),q(t,.99),max(t),sum(x[5] for x in r)/len(r)/S,sum(x[7] or x[6] for x in r)/len(r)/S,sum(x[8] for x in r)/len(r)/S))
bag=[x for x in R if x[4]]
row('no blank',[x for x in bag if x[2]==0]); row('one blank',[x for x in bag if x[2]==1]); row('two blanks',[x for x in bag if x[2]==2]); row('bag empty, one search',[[*x[:7],0,*x[8:]] for x in R if not x[4]]); row('bag empty, endgame',[x for x in R if x[7]])
side={}
for x in R: side.setdefault((x[0],x[1]&1),[]).append((x[5]+(x[7] or x[6])+x[8])/S)
g=[sum(v) for v in side.values()]; print('a side in a game: %d, mean %.0f s, 90%% %.0f, 99%% %.0f, worst %.0f; over 5 minutes %d, over 10 %d, over 25 %d'%(len(g),sum(g)/len(g),q(g,.9),q(g,.99),max(g),sum(x>300 for x in g),sum(x>600 for x in g),sum(x>1500 for x in g)))
