# pads the ROM to 4 MB and fills in the header's checksum
import sys
f=sys.argv[1]; d=bytearray(open(f,'rb').read()); assert len(d)<=1<<22, 'too big for a plain 4 MB cartridge: %d'%len(d); d+=b'\xff'*((1<<22)-len(d))
s=sum(d[0x200::2])*256+sum(d[0x201::2]); d[0x18E:0x190]=(s&0xFFFF).to_bytes(2,'big'); open(f,'wb').write(d)
