"""cgp2pos.py IN.cgp OUT.pos [N]: positions as wtest.c reads them"""
import sys,re
dist=[2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1]
o=bytearray(); n=0
for l in open(sys.argv[1]):
    f=l.split(); b=[]
    for r in f[0].split('/'):
        for t in re.findall(r'\d+|[A-Za-z]',r): b+=[0]*int(t) if t.isdigit() else [ord(t)&31|(128 if t.islower() else 0)]
    assert len(b)==225; k=[[0]*27,[0]*27]
    for i,s in enumerate(f[1].split('/')):
        for t in s: k[i][0 if t=='?' else ord(t)&31]+=1
    o+=bytes(b)+bytes(k[0])+bytes(k[1])+bytes([sum(dist)-sum(x>0 for x in b)-sum(k[0])-sum(k[1])]); n+=1
    if len(sys.argv)>3 and n==int(sys.argv[3]): break
open(sys.argv[2],'wb').write(o)
