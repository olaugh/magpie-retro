# mkwords.py WORDS.dwg OUTDIR FULL.lvs PLAYS.pos HOST.plays GAME[/EVERY]...: the floppies' files for bench.c. Regions to W0.DAT, W1.DAT (u16 arcs, letters, children);
# leaves of 1 to 4 tiles to L4.DAT; TURNS.DAT: for each game its number, then each turn's play and the host's; a play with 0x80 in len is not timed
import sys,struct
d=open(sys.argv[1],'rb').read(); o=sys.argv[2]+'/'; r,=struct.unpack_from('<H',d); p=2
if sys.argv[1].endswith('.pdw'): r=0; cut=350000; open(o+'W0.DAT','wb').write(d[:cut]); open(o+'W1.DAT','wb').write(d[cut:])    # packed: just cut in two; and byte leaves
for i in range(r):
    n,=struct.unpack_from('<H',d,p); n=n or 65536; open(o+'W%d.DAT'%i,'wb').write(d[p:p+2+3*n]); p+=2+3*n
l=open(sys.argv[3],'rb').read()[:62928]; open(o+'L4.DAT','wb').write(b''.join(l[i+1:i+2]+l[i:i+1] for i in range(0,len(l),2)))
if sys.argv[1].endswith('.pdw'):
    q=lambda v: max(-128,min(127,-((2-v)>>2) if v<0 else (v+2)>>2)); open(o+'L4.DAT','wb').write(struct.pack('31464b',*map(q,struct.unpack('>31464h',l))))
P=open(sys.argv[4],'rb').read(); H=open(sys.argv[5],'rb').read(); Z=struct.calcsize('<hhBBBB16s'); games=[]; import ctypes
starts=[int(x) for x in open(sys.argv[4]+'.games')]
f=open(o+'TURNS.DAT','wb'); n=0
for a in sys.argv[6:]:
    g,_,e=a.partition('/'); g=int(g); e=int(e or 1); f.write(struct.pack('<h',g))
    for t in range(starts[g],starts[g+1]):
        x=bytearray(P[t*Z:t*Z+Z]); 
        if (t-starts[g])%e: x[6]|=0x80
        else: n+=1
        f.write(bytes(x)+H[t*Z:t*Z+Z])
f.write(struct.pack('<h',-1)); print(n,'turns timed')
