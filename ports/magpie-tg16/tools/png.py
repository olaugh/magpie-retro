# png.py IN.ppm OUT.png [scale]
import sys,zlib,struct
b=open(sys.argv[1],'rb').read().split(b'\n',3); w,h=map(int,b[1].split()); d=b[3]; k=int(sys.argv[3]) if len(sys.argv)>3 else 1; o=b''
for y in range(h):
    r=d[y*w*3:(y+1)*w*3]
    if k>1: r=b''.join(r[i:i+3]*k for i in range(0,len(r),3))
    o+=(b'\0'+r)*k
def c(t,x): return struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w*k,h*k,8,2,0,0,0))+c(b'IDAT',zlib.compress(o,9))+c(b'IEND',b''))
