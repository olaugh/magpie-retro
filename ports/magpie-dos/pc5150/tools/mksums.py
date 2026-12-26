#!/usr/bin/env python3
"""mksums.py TABLES OUT.H: what load86.c's sum comes to over NWL23's and CSW24's leaves and words: each table in pieces of 16 KB, whole paragraphs of a piece, words of 16 bits added with the carry"""
import sys,struct
def add(b,s):
    for i in range(0,len(b),16384):
        p=b[i:i+16384]; p=p[:len(p)//16*16]; c=0
        for w in struct.unpack('<%dH'%(len(p)//2),p): s+=w+c; c=s>>16; s&=0xFFFF
        s=(s+c)&0xFFFF
    return s
o='/* made by tools/mksums.py */\n'
for l in ('NWL23','CSW24'):
    s=add(open(f'{sys.argv[1]}/{l}.lv8','rb').read()[:31464],0); b=open(f'{sys.argv[1]}/{l}.pdw','rb').read(); m,nf,npop,_,delta,one=struct.unpack_from('<IIHHHH',b); at=16+4*npop; i=m>>4
    s=add(b[at:at+2*m],s); at+=2*m; assert i<16384; s=add(b[at:at+i],s); at+=i; s=add(b[at:at+nf],s); at+=nf; s=add(b[at:at+(nf+3)//4],s); o+=f'#define SUM_{l} 0x{s:04X}\n'
open(sys.argv[2],'w').write(o)
