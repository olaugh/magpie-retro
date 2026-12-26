# mkram.py DICT GAME OUT [SETTINGS [BEST KEPT]]: battery RAM (64 KB) as the cartridge leaves it, with a game in it: ../screen/build/g0.bin .. g3.bin are the sample game's (screen/demo/scene.c).
# SETTINGS: eight digits, level first nolabels light nopoints vowels clk plies. CLOCK=seconds: a timed game with so much left on both clocks
import sys,os,struct
D,g,o=sys.argv[1:4]; YOU=int(os.environ.get('YOU','0')); st=bytes(int(c) for c in (sys.argv[4] if len(sys.argv)>4 else '00000002')); M=0x4E33 if D=='CSW24' else 0x4E32; r=bytearray(65536); G=bytearray(open(g,'rb').read()); assert len(G)==2754
if os.environ.get('CLOCK'): a=100+1+54+4+4+4+60*35; t=int(os.environ['CLOCK']); G[a:a+7]=struct.pack('<hhBBB',t,t,0,0,5)
b=struct.pack('<HH',M,1)+st+struct.pack('<H',77)+bytes(G); x=y=c=0
for v in b: x+=v+c; c=x>>8; x&=255; y+=x+c; c=y>>8; y&=255
s=(x|y<<8)^M; r[2*8192:2*8192+2+len(b)]=struct.pack('<H',s or 1)+b
if len(sys.argv)>5:
    B=open(sys.argv[5],'rb').read(); r[8192:8192+len(B)]=B; K=bytearray(open(sys.argv[6],'rb').read())
    for i in range(0,60,2):     # the plays simulated, as common/review.c's looks() sums them up
        for i in (i,i+1):
            t=bytes(G[167+35*i:][:24]); k=(i>>1)*88
            if i>=G[162] or not K[k+84]|K[k+85]: continue
            a=[B[121*i+1+24*j:][:24] for j in range(B[121*i])]; key=lambda q:(q[5],q[4],q[2:4],q[8:8+(q[6] if q[5]<2 else q[7])])
            if t not in a and key(t) not in map(key,a): a.append(t)
            h=len(a); s16=lambda q,o:struct.unpack_from('<h',q,o)[0]
            for q in a:
                for v in (q[5],q[4],s16(q,2),s16(q,0),*q[8:8+min(q[6] if q[5]<2 else q[7],15)]): h=(h*31+v)&65535
            if YOU==(i&1): K[k+87]=(h^h>>8)&255
    r[2*8192+5540:2*8192+5540+len(K)]=K; r[8192+0x1D00:8192+0x1D00+30]=b'\xa5'*30
open(o,'wb').write(r)
