# mkrom.py IN.ihx LEX.d68 LEX.lv4 WK|- OUT gg|sms: code from the hex file (bank << 16 | address), then the words, one plane after another, the leaves (words turned round), the rated players' table; header and checksum
import sys
rom=bytearray(b'\xff'*(1<<20)); hi=0; top={}
for l in open(sys.argv[1]):
    b=bytes.fromhex(l[1:].strip()); n,a,t=b[0],b[1]<<8|b[2],b[3]
    if t==4: hi=b[4]<<8|b[5]
    elif t==0 and n:
        p=(hi*16384+(a&16383)) if hi else a; assert hi or a+n<=0x4000,'bank 0 too full: %x'%(a+n); assert not hi or 0x4000<=a and a+n<=0x8000,'bank %d too full: %x'%(hi,a+n)
        rom[p:p+n]=b[4:4+n]; top[hi]=max(top.get(hi,0),(a&16383)+n)
d=open(sys.argv[2],'rb').read(); n=int.from_bytes(d[:4],'big'); nb=(n+16383)//16384; L=d[4:4+n]; q=4+n+(n&1); C=d[q:q+2*n]; LB=8*16384
def put(at,x,what):
    assert all(v==255 for v in rom[at:at+len(x)]),what; rom[at:at+len(x)]=x
put(LB,L,'letters'); put(LB+nb*16384,C[1::2],'low'); put(LB+2*nb*16384,C[0::2],'high'); lv=LB+3*nb*16384; v=open(sys.argv[3],'rb').read(); t=bytearray(len(v)); t[0::2]=v[1::2]; t[1::2]=v[0::2]; put(lv,t,'leaves'); end=lv+4*16384
if sys.argv[4]!='-': w=open(sys.argv[4],'rb').read(); put(end,w,'rated'); end+=len(w)
used=end//16384
# the header: checksum over the first 32 KB only (size C), which every BIOS accepts; region 4 Master System export, 7 Game Gear international
h=0x7FF0; rom[h:h+16]=b'TMR SEGA\0\0\0\0\0\0\0'+bytes([(0x70 if sys.argv[6]=='gg' else 0x40)|0xC]); s=sum(rom[0:h])&0xFFFF; rom[h+10]=s&255; rom[h+11]=s>>8
open(sys.argv[5],'wb').write(rom); print(sys.argv[5],'code',{k:v for k,v in sorted(top.items())},'banks used',used,'of 64')
