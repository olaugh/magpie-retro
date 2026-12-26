#!/usr/bin/env python3
"""mkadf.py out.adf -b bootblock.bin [-n NAME] file[=path/on/disk]...: an 880 KB disk that starts by itself, in AmigaDOS's old file system,
the only one that Kickstart 1.2 and 1.3 start from. s/startup-sequence is an ordinary file. A file's blocks lie one after the other."""
import struct,sys,os
N=1760; ROOT=880; BS=512
def upper(c): return c-32 if 97<=c<=122 else c
def hsh(n):
    h=len(n)
    for c in n: h=(h*13+upper(c))&0x7FF
    return h%72
def build(files,boot,name):
    img=[None]*N; used={0,1,ROOT,ROOT+1}
    nextfree=[2]
    def alloc():
        # from the root's track outwards it would be nearer, but one long run is what matters here
        while nextfree[0] in used: nextfree[0]+=1
        if nextfree[0]>=N: raise SystemExit('the disk is full')
        b=nextfree[0]; used.add(b); return b
    def summed(b,at=20):
        struct.pack_into('>I',b,at,0); struct.pack_into('>I',b,at,-sum(struct.unpack('>128I',b))&0xFFFFFFFF); return bytes(b)
    DATE=(17889,1080,0)      # days since 1978, minutes, ticks: 24 December 2026
    def nm(b,o,s): b[o]=len(s); b[o+1:o+1+len(s)]=s
    dirs={(): dict(h=[0]*72,block=ROOT)}; heads={}
    def link(d,n,blk,b):       # into the directory's hash table: a chain where two names meet
        h=hsh(n); struct.pack_into('>I',b,496,d['h'][h]); d['h'][h]=blk
    def mkdir(p):
        if p in dirs: return dirs[p]
        up=mkdir(p[:-1]); blk=alloc(); b=bytearray(BS); struct.pack_into('>II',b,0,2,blk); struct.pack_into('>3I',b,420,*DATE); nm(b,432,p[-1]); struct.pack_into('>II',b,500,up['block'],0); struct.pack_into('>i',b,508,2); link(up,p[-1],blk,b); dirs[p]=dict(h=[0]*72,block=blk,b=b); return dirs[p]
    for path,data in files:
        p=tuple(x.encode() for x in path.split('/')); d=mkdir(p[:-1]); head=alloc(); nb=(len(data)+487)//488; blocks=[]; ext=[]
        for i in range(nb):
            if i and i%72==0: ext.append(alloc())
            blocks.append(alloc())
        for i,k in enumerate(blocks):
            b=bytearray(BS); c=data[i*488:i*488+488]; struct.pack_into('>5I',b,0,8,head,i+1,len(c),blocks[i+1] if i+1<nb else 0); b[24:24+len(c)]=c; img[k]=summed(b)
        chain=[head]+ext
        for j,k in enumerate(chain):
            b=bytearray(BS); part=blocks[j*72:j*72+72]; struct.pack_into('>6I',b,0,2 if j==0 else 16,k,len(part),0,blocks[0] if j==0 and nb else 0,0)
            for i,q in enumerate(part): struct.pack_into('>I',b,24+4*(71-i),q)
            if j==0: struct.pack_into('>I',b,324,len(data)); struct.pack_into('>3I',b,420,*DATE); nm(b,432,p[-1]); link(d,p[-1],k,b)
            struct.pack_into('>II',b,500,d['block'] if j==0 else head,chain[j+1] if j+1<len(chain) else 0); struct.pack_into('>i',b,508,-3); img[k]=summed(b)
    for p,d in dirs.items():
        if p==(): continue
        b=d['b']; struct.pack_into('>72I',b,24,*d['h']); img[d['block']]=summed(b)
    b=bytearray(BS); struct.pack_into('>6I',b,0,2,0,0,72,0,0); struct.pack_into('>72I',b,24,*dirs[()]['h']); struct.pack_into('>iI',b,312,-1,ROOT+1); struct.pack_into('>3I',b,420,*DATE); nm(b,432,name.encode()); struct.pack_into('>3I',b,472,*DATE); struct.pack_into('>3I',b,484,*DATE); struct.pack_into('>I',b,508,1); img[ROOT]=summed(b)
    m=bytearray(BS)
    for k in range(2,N):
        if k not in used: o=4+4*((k-2)//32); struct.pack_into('>I',m,o,struct.unpack_from('>I',m,o)[0]|1<<((k-2)%32))
    struct.pack_into('>I',m,0,-sum(struct.unpack('>128I',m))&0xFFFFFFFF); img[ROOT+1]=bytes(m)
    bb=bytearray(1024); bb[0:4]=b'DOS\0'; struct.pack_into('>I',bb,8,ROOT); bb[12:12+len(boot)]=boot; s=0
    for v in struct.unpack('>256I',bb):
        s+=v
        if s>0xFFFFFFFF: s=(s&0xFFFFFFFF)+1
    struct.pack_into('>I',bb,4,~s&0xFFFFFFFF); img[0]=bytes(bb[:512]); img[1]=bytes(bb[512:])
    return b''.join(x or bytes(BS) for x in img),(N-len(used))*488
if __name__=='__main__':
    a=sys.argv[1:]; boot=b''; name='MAGPIE'
    for o in ('-b','-n'):
        if o in a:
            i=a.index(o); v=a[i+1]; del a[i:i+2]
            if o=='-b': boot=open(v,'rb').read()
            else: name=v
    L=[]
    for q in a[1:]: f,_,n=q.partition('='); L.append((n or os.path.basename(f),open(f,'rb').read()))
    b,free=build(L,boot,name); open(a[0],'wb').write(b); print('%s: %d files, about %d bytes free'%(a[0],len(L),free))
