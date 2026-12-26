# mkplain.py IN.ihx OUT gg|sms: a 32 KB ROM without data
import sys
rom=bytearray(b'\xff'*32768); m=0
for l in open(sys.argv[1]):
    b=bytes.fromhex(l[1:].strip()); n,a,t=b[0],b[1]<<8|b[2],b[3]
    if t==0 and n: assert a+n<=0x7FF0; rom[a:a+n]=b[4:4+n]; m=max(m,a+n)
h=0x7FF0; rom[h:h+16]=b'TMR SEGA\0\0\0\0\0\0\0'+bytes([(0x70 if sys.argv[3]=='gg' else 0x40)|0xC]); s=sum(rom[0:h])&0xFFFF; rom[h+10]=s&255; rom[h+11]=s>>8
open(sys.argv[2],'wb').write(rom); print(sys.argv[2],'to',hex(m))
