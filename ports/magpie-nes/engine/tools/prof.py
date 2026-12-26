# prof.py DICT [BANK [LABEL]]: where the cycles of the last build/asmp_* run went, by label; with a label, by instruction there (from the listing)
import sys,struct,re
D=sys.argv[1]; P=struct.unpack('<%dq'%(1<<20),open('build/prof.bin','rb').read()); tot=sum(P)
banks=[int(sys.argv[2])] if len(sys.argv)>2 else [125,123,124,1]
lab=[]
seg={}
for l in open('build/tb_%s.lbl'%D):
    m=re.match(r'al (\w+) \.(\S+)',l); a=int(m[1],16)
    if 0xC000<=a<0xE000: lab.append((a,m[2]))
# a label's bank: by object, from the listings
own={}
for f,b in (('gen',125),('set',123),('e2',124)):
    for l in open('build/%s_%s.lst'%(f,D)):
        m=re.match(r'([0-9A-F]{6})r \d+  .{12}\s*(\w+):',l)
        if m: own.setdefault(b,{})[m[2]]=0xC000+int(m[1],16)
def rom():     # the C of build/engine_*.elf: groups of two banks at $8000, bank 127
    import subprocess,os
    for sec,b0 in ((1,118),(2,120),(3,127)):
        r=[]
        for l in subprocess.run([os.path.expanduser('~/sources/llvm-mos-dl/llvm-mos/bin/llvm-readelf'),'-s','-W','build/engine_%s.elf'%D],capture_output=True,text=True).stdout.splitlines():
            t=l.split()
            if len(t)==8 and t[6]==str(sec) and t[3] in ('FUNC','NOTYPE'): r.append((int(t[1],16),t[7]))
        r=sorted(set(r))+[(0x10000 if sec==3 else 0xC000,'')]; q=[]
        for (a,n),(z,_) in zip(r,r[1:]): q.append((sum(P[(b0+((x>>13)-(4 if sec<3 else 7)))<<13|(x&8191)] for x in range(a,z)),n))
        s=sum(c for c,_ in q); print('C, bank',b0,'%.1f%%'%(100*s/tot)); print('  '+', '.join('%s %.1f%%'%(n,100*c/tot) for c,n in sorted(q,reverse=True)[:16] if c))
for b in banks:
    if b==1: rom(); continue
    L=sorted((a,n) for n,a in own[b].items())+[(0xE000,'')]; r=[]
    for (a,n),(z,_) in zip(L,L[1:]): r.append((sum(P[b<<13|(a&8191):(b<<13|(a&8191))+z-a]),n,a))
    s=sum(P[b<<13:(b+1)<<13]); print('bank',b,'%.1f%% of %.0f M cycles'%(100*s/tot,tot/1e6))
    if len(sys.argv)>3 and b in own:
        a,z=next((a,z) for (a,n),(z,_) in zip(L,L[1:]) if n==sys.argv[3])
        for i in range(a,z):
            if P[b<<13|(i&8191)]: print('%04X %5.2f%%'%(i,100*P[b<<13|(i&8191)]/tot))
    else:
        for c,n,a in sorted(r,reverse=True)[:32]: print('  %-10s %04X %5.1f%%'%(n,a,100*c/tot))
