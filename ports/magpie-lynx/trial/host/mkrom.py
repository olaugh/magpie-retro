# mkrom.py CC65.lnx WORDS.lyw OUT.lnx [EXTRA BLOCK]...: the words behind the program, 256 blocks of 2048 bytes; the header says 2048 bytes a block
import sys
a=open(sys.argv[1],'rb').read(); w=open(sys.argv[2],'rb').read(); D=40
cart=bytearray(b'\xff'*524288); p=a[64:]; assert len(p)<=(D-1)*2048, len(p); cart[:len(p)]=p
cart[(D-1)*2048:(D-1)*2048+len(w)]=w
for f,b in zip(sys.argv[4::2],sys.argv[5::2]):
    d=open(f,'rb').read(); b=int(b)*2048; assert b>=len(p) and b+len(d)<=(D-1)*2048, f; cart[b:b+len(d)]=d
h=bytearray(a[:64]); h[4]=0; h[5]=8; h[60]=1    # 2048 bytes; an EEPROM 93C46
open(sys.argv[3],'wb').write(bytes(h)+bytes(cart)); print('program',len(p),'bytes; words from block',D,'to',D+len(w)//2048-2)
