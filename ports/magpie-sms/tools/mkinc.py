# mkinc.py LEX.d68 OUT.inc OUT.h: where the banks are, and the table of letter kinds. LB is a multiple of 4
import sys
b=open(sys.argv[1],'rb').read(4); n=int.from_bytes(b,'big'); LB=8; nb=(n+16383)//16384; r=(n+65535)//65536; lv=LB+3*nb
kind=[0,2,0x8000,0x8000,0x400,1,0x4000,0x800,0x1000,4,0x800,0x2000,0x80,0x2000,0x10,8,0x4000,0x800,0x20,0x100,0x40,0x200,0x2000,0x4000,0x1000,0x8000,0x1000]
k=[kind[i&31] if (i&31)<27 else 0 for i in range(256)]
f=open(sys.argv[2],'w'); f.write('LB = %d\nNB = %d\nLW = %d\nLV = %d\n'%(LB,nb,LB+4*r,lv)); f.close()
db=lambda x:''.join('\t.db %s\n'%', '.join(map(str,x[i:i+16])) for i in range(0,len(x),16))
from math import comb
t=[0]*256       # twice C(t + i, i + 1), 64 bytes a row
for i in range(4):
    for j in range(27): t[i*64+2*j]=2*comb(j+i,i+1)&255; t[i*64+2*j+1]=2*comb(j+i,i+1)>>8
S=[]            # leaves86.h: for every set of one to four tiles, the sums it belongs to
for m in range(1,128):
    a=[i for i in range(7) if m>>i&1]; n=len(a)
    if n>4: continue
    q=[0xB500+2*n]+[0xB510+2*(n*8+i) for i in a]+[0xB600+2*((n-2)*64+i*8+j) for i in a for j in a if i<j]; S.append(len(q))
    for x in q: S+=[x&255,x>>8]
f=open(sys.argv[3].replace('banks.h','tables.asm'),'w'); f.write('; made by tools/mkinc.py\n\t.module tables\n\t.globl kl, trz, _sumtab\n\t.area _TABLES\nkl:\n'+db([x&255 for x in k])+db([x>>8 for x in k])+'trz:\n'+db(t)+'_sumtab::\n'+db(S)); f.close()
open(sys.argv[3],'w').write('#define LBANK %d\n#define NBANK %d\n#define LVBANK %d\n#define WKBANK %d\n'%(LB,nb,lv,lv+4))
