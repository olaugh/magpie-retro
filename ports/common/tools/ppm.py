# joins .ppm pictures into one doubled PNG: ppm.py OUT COLS IN...
import sys,zlib,struct
def rd(f):
    d=open(f,'rb').read(); a=d.split(b'\n',1); w,h=map(int,a[0].split()[1:3]); p=a[1]; return w,h,[p[y*w*3:(y+1)*w*3] for y in range(h)]
def ch(t,d): q=t+d; return struct.pack('>I',len(d))+q+struct.pack('>I',zlib.crc32(q))
o,c=sys.argv[1],int(sys.argv[2]); p=[rd(f) for f in sys.argv[3:]]; W=max(q[0] for q in p)+4; rows=[]
for k in range(0,len(p),c):
    g=p[k:k+c]
    for y in range(g[0][1]): l=b''.join(q[2][y]+b'\x80\0\x80'*(W-q[0]) for q in g); rows.append(l+bytes(W*3*c-len(l)))
    rows+=[b'\x80\0\x80'*(W*c)]*4
R=[]
for l in rows: R+=[b'\0'+b''.join(l[i:i+3]*2 for i in range(0,len(l),3))]*2
open(o,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',W*c*2,len(R),8,2,0,0,0))+ch(b'IDAT',zlib.compress(b''.join(R)))+ch(b'IEND',b''))
