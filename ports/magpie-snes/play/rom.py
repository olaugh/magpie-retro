# hw.bin at $C0:8000, the word graph from $C1, the leaves at $F6, the C data at $FC:8000, its code at $FD:0100
import sys
r=lambda f:open(f,'rb').read(); hw,img,dat,lex,lvs=map(r,sys.argv[1:6]); wk=r(sys.argv[5][:-8]+'wk'); ex=len(lex)>0x350000
d=bytearray(b'\xff'*(0x600000 if ex else 0x400000))
def put(a,b,end): assert a+len(b)<=end,'does not fit: %x + %x'%(a,len(b)); d[a:a+len(b)]=b
put(0x8000,hw,0x10000); put(0x3C8000,dat.ljust(0x7800,b"\0"),0x3CF800); put(0x3D0100,img,0x3E0000)
h=0
if ex:  # 6 MB, ExHiROM: banks $C0-$FF are the first 4 MB, $40-$5F the rest; the CPU starts in the rest, so the code there is a copy
    h=0x400000; put(0x10000,lex[:0x3B0000],0x3C0000); put(0x410000,lex[0x3B0000:],0x4A0000); put(0x4A0000,lvs,0x510000); put(0x510000,wk,0x600000); put(0x408000,hw,0x410000)
    for a in (0xFFD5,0x40FFD5): d[a]=0x35; d[a+2]=0x0D
else: put(0x10000,lex,0x360000); put(0x360000,lvs,0x3C8000); put(0x3E0000,wk,0x400000)
for a in {0xFFDC,h+0xFFDC}: d[a:a+4]=b'\xff\xff\0\0'
s=sum(d)+(sum(d[0x400000:]) if ex else 0); s&=0xFFFF
for a in {0xFFDC,h+0xFFDC}: d[a:a+4]=(s^0xFFFF).to_bytes(2,'little')+s.to_bytes(2,'little')
open(sys.argv[6],'wb').write(d); print('code',len(img),'data',len(dat))
