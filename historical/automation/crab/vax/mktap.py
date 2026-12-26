#!/usr/bin/env python3
"""SIMH tape images. mktap.py make IN.tar OUT.tap | mktap.py extract IN.tap OUTPREFIX"""
import sys,struct
def make(i,o,b=10240):
    d=open(i,'rb').read()
    with open(o,'wb') as f:
        for k in range(0,len(d),b):
            r=d[k:k+b].ljust(b,b'\0'); f.write(struct.pack('<I',b)+r+struct.pack('<I',b))
        f.write(struct.pack('<II',0,0))
def extract(i,o):
    d=open(i,'rb').read(); p=0; n=0; cur=b''
    while p+4<=len(d):
        l,=struct.unpack_from('<I',d,p); p+=4
        if l==0xffffffff: break
        if l==0:
            if not cur: break
            open(f'{o}{n}','wb').write(cur); n+=1; cur=b''; continue
        l&=0xffffff; cur+=d[p:p+l]; p+=l+(l&1)+4
    if cur: open(f'{o}{n}','wb').write(cur)
if __name__=='__main__': {'make':make,'extract':extract}[sys.argv[1]](*sys.argv[2:4])
