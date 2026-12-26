#!/usr/bin/env python3
"""mkst.py out.st [-s SIDES] file[=NAME/ON/DISK]...: a 720 KB (2 sides, 80 tracks, 9 sectors) disk image for the ST, FAT12 as TOS writes it.
A program in AUTO/ starts by itself. Files are laid one after the other without gaps."""
import struct,sys,os,zlib
def build(files,sides=2,label=None):
    SEC=80*sides*9; SPC=2; FATS=5; ROOT=7; first=1+2*FATS+ROOT; ncl=(SEC-first)//SPC; img=bytearray(SEC*512); fat=[0xFF9 if sides==2 else 0xFF8,0xFFF]+[0]*ncl; nxt=2
    img[0:0x1E]=struct.pack('<H6s3sHBHBHHBHHHH',0,b'MAGPIE',b'\x68\x4b\x01',512,SPC,1,2,112,SEC,0xF9 if sides==2 else 0xF8,FATS,9,sides,0)
    def put(d):
        nonlocal nxt
        n=(len(d)+1023)//1024
        if nxt+n>ncl+2: raise SystemExit('the disk is full')
        a=nxt; o=(first+(a-2)*SPC)*512; img[o:o+len(d)]=d
        for i in range(n): fat[a+i]=a+i+1 if i<n-1 else 0xFFF
        nxt+=n; return a if n else 0
    tree={}
    for name,d in files:
        p=name.upper().split('/'); t=tree
        for q in p[:-1]: t=t.setdefault(q,{})
        t[p[-1]]=d
    DATE=((2026-1980)<<9)|(12<<5)|24
    def ent(n,at,cl,size): b,_,e=n.partition('.'); assert len(b)<=8 and len(e)<=3,n; return (b.ljust(8)+e.ljust(3)).encode() if n not in('.','..') else n.ljust(11).encode(),at,cl,size
    pack=lambda e: struct.pack('<11sB10sHHHI',e[0],e[1],b'',0x6000,DATE,e[2],e[3])
    def folder(t,up):
        nonlocal nxt
        me=nxt; n=len(t)+2; k=(n*32+1023)//1024; nxt+=k; L=[ent('.',16,me,0),ent('..',16,up,0)]+items(t,me); o=(first+(me-2)*SPC)*512; b=b''.join(map(pack,L)); img[o:o+len(b)]=b
        for i in range(k): fat[me+i]=me+i+1 if i<k-1 else 0xFFF
        return me
    def items(t,me): return [ent(n,16,folder(v,me),0) if isinstance(v,dict) else ent(n,0,put(v),len(v)) for n,v in t.items()]
    r=b''.join(map(pack,items(tree,0))); assert len(r)<=ROOT*512; img[(1+2*FATS)*512:(1+2*FATS)*512+len(r)]=r
    f=bytearray(FATS*512)
    for i,v in enumerate(fat):
        o=i*3//2
        if i&1: f[o]|=(v&15)<<4; f[o+1]=v>>4
        else: f[o]=v&255; f[o+1]|=v>>8
    img[512:512+len(f)]=f; img[512+len(f):512+2*len(f)]=f
    # the volume's serial number, by which TOS tells that another disk is in the drive: made of what is on it, so no two disks share one. The sector's sum must not be 0x1234, or TOS would run it
    s=zlib.crc32(img)&0xFFFFFF
    while 1:
        img[8:11]=s.to_bytes(3,'little')
        if s and sum(struct.unpack('>256H',img[:512]))&0xFFFF!=0x1234: break
        s=(s+1)&0xFFFFFF
    return bytes(img),(ncl+2-nxt)*1024
if __name__=='__main__':
    a=sys.argv[1:]; s=2
    if '-s' in a: i=a.index('-s'); s=int(a[i+1]); del a[i:i+2]
    L=[]
    for q in a[1:]: f,_,n=q.partition('='); L.append((n or os.path.basename(f),open(f,'rb').read()))
    b,free=build(L,s); open(a[0],'wb').write(b); print('%s: %d files, %d bytes free'%(a[0],len(L),free))
