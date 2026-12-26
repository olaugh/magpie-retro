# pngeq.py A B: points that differ, and how many pairs of colors they make (two emulators turn the same palette into slightly different ones: then every color of A goes with one of B)
import sys,zlib,struct
def rd(f):
    d=open(f,'rb').read(); w,h=struct.unpack('>II',d[16:24]); i=8; z=b''
    while i<len(d):
        n=struct.unpack('>I',d[i:i+4])[0]; z+=d[i+8:i+8+n] if d[i+4:i+8]==b'IDAT' else b''; i+=n+12
    r=zlib.decompress(z); s=w*3+1; return w,h,[r[y*s+1+x*3:y*s+4+x*3] for y in range(h) for x in range(w)]
a,b=rd(sys.argv[1]),rd(sys.argv[2]); m={}
for x,y in zip(a[2],b[2]): m.setdefault(x,set()).add(y)
print(a[:2],b[:2],len(m),'colors; same picture:',a[:2]==b[:2] and all(len(v)==1 for v in m.values()))
