# shape.py IN.png OUT.png sms|gg: the picture in the screen's own shape: SMS points 8 wide to 7 high (NTSC), GG 6 to 5 (160 x 144 on a 4 to 3 screen). Needs only zlib
import sys,zlib,struct
def rd(f):
    d=open(f,'rb').read(); w,h=struct.unpack('>II',d[16:24]); i=8; z=b''
    while i<len(d):
        n=struct.unpack('>I',d[i:i+4])[0]
        if d[i+4:i+8]==b'IDAT': z+=d[i+8:i+8+n]
        i+=n+12
    r=zlib.decompress(z); s=w*3+1; return w,h,[r[y*s+1:y*s+s] for y in range(h)]
w,h,R=rd(sys.argv[1]); a,b=(8,7) if sys.argv[3]=='sms' else (6,5)
if sys.argv[3]=='sms': a,b=4,3.5
out=b''; H=int(h*b)
for y in range(H):
    r=R[int(y/b)]; out+=b'\0'+b''.join(r[x*3:x*3+3]*a for x in range(w))
c=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w*a,H,8,2,0,0,0))+c(b'IDAT',zlib.compress(out,9))+c(b'IEND',b''))
