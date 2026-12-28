import re
ops=re.findall(r'^\s*(OP_\w+)[,/ ]',open('lua/lopcodes.h').read().split('typedef enum {')[1].split('} OpCode')[0],re.M)
real={}
for l in open('cal2.txt'):
    m=re.search(r'CASE (.*)\|([\d.]+)',l)
    if m: real[m[1]]=float(m[2])+1
H={}
for l in open('hist.txt'):
    n,h=l.rstrip('\n').split('|')
    if 'ERR' in h: print('no hist',n); continue
    H[n]={int(a):float(b) for a,b in (x.split(':') for x in h.split())}
W={ops.index('OP_'+k):v for k,v in dict(FORLOOP=1.0,CALL=1.0,LOADTRUE=.5,LOADFALSE=.5,SETFIELD=1.0,EXTRAARG=0.0).items()}
ch=True
while ch:
    ch=False
    for n,h in H.items():
        if n not in real: continue
        un=[o for o in h if o not in W and h[o]>.01]
        if len(un)==1 and not n.startswith(('math','flr','min','string','add tbl','tostr','next')):
            W[un[0]]=round(2*(real[n]-sum(W[o]*k for o,k in h.items() if o in W))/h[un[0]])/2; ch=True
for n,h in H.items():
    un=[ops[o] for o in h if o not in W and h[o]>.01]
    if un: print('unresolved',n,un); continue
    p=sum(W[o]*k for o,k in h.items() if o in W)
    if n in real and abs(p-real[n])>.02: print('mismatch %-14s real %.2f model %.2f'%(n,real[n],p),{ops[o]:k for o,k in h.items() if k>.01})
print({ops[o][3:]:w for o,w in sorted(W.items())}); print('unknown:',[o[3:] for i,o in enumerate(ops) if i not in W])
import json; json.dump({ops[o]:w for o,w in W.items()},open('weights.json','w'))

DEF=dict(LOADKX=.5,LFALSESKIP=.5,GETFIELD=1,SELF=1,SUBK=.5,BORK=.5,BXORK=.5,MOD=1,POW=1,DIV=1,IDIV=1,MMBIN=1,MMBINI=1,MMBINK=1,TBC=1,LEI=1,GEI=1,TESTSET=1,TAILCALL=1,RETURN=1,TFORPREP=1,TFORCALL=1,TFORLOOP=1,VARARG=1,VARARGPREP=1)
W.update({ops.index('OP_'+k):1.0 for k in('NEWTABLE','CLOSURE','CLOSE','SETLIST','LFALSESKIP')}) # allocation is charged by the allocator
full=[W.get(i,DEF.get(o[3:])) for i,o in enumerate(ops)]
print('assumed, not measured:',[o[3:] for i,o in enumerate(ops) if i not in W])
open('weights.h','w').write('/* Picotron 0.2.1b cost of each opcode in half units; made by fit.py from cal2.txt */\nstatic const int WEIGHTS[NUM_OPCODES]={'+','.join(str(int(x*2)) for x in full)+'};\n')
