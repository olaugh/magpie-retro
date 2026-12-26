# mklv8.py FULL.lvs OUT.lv8: the 5150's leaves: those of 1 to 4 tiles, half points in a byte (src/leaves86.h has the larger ones' weights)
import sys,struct
l=open(sys.argv[1],'rb').read()[:62928]; q=lambda v: max(-128,min(127,-((2-v)>>2) if v<0 else (v+2)>>2)); open(sys.argv[2],'wb').write(struct.pack('31464b',*map(q,struct.unpack('>31464h',l))))
