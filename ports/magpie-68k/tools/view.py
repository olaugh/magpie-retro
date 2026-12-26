#!/usr/bin/env python3
"""view.py A in.png out.png [HEIGHT]: a robot's picture as the monitor shows it: A is a pixel's width over its height (draw/mkfonts.py). Each pixel becomes a block
of whole output pixels, as near to that shape as whole numbers come within 5 percent (or the best up to 12 high), so nothing is blurred. For looking only."""
import sys,zlib,struct
def read(f):
    b=open(f,'rb').read(); p=8; z=b''
    while p<len(b):
        n,=struct.unpack('>I',b[p:p+4]); t=b[p+4:p+8]
        if t==b'IHDR': w,h=struct.unpack('>II',b[p+8:p+16]); assert b[p+16:p+18]==b'\x08\x02'
        if t==b'IDAT': z+=b[p+8:p+8+n]
        p+=12+n
    r=zlib.decompress(z); return w,h,[r[y*(w*3+1)+1:(y+1)*(w*3+1)] for y in range(h)]
def write(f,w,rows):
    c=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d)); open(f,'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,len(rows),8,2,0,0,0))+c(b'IDAT',zlib.compress(b''.join(b'\0'+r for r in rows),6))+c(b'IEND',b''))
def shape(a,mx=12):
    best=None
    for v in range(1,mx+1):
        u=max(1,round(v*a)); e=abs(u/v/a-1)
        if best is None or e<best[0]-1e-9: best=(e,u,v)
        if e<.05: return u,v
    return best[1:]
if __name__=='__main__':
    a=float(sys.argv[1]); w,h,R=read(sys.argv[2]); u,v=shape(a); out=[]
    for r in R:
        q=b''.join(r[3*x:3*x+3]*u for x in range(w)); out+=[q]*v
    write(sys.argv[3],w*u,out); print(sys.argv[3],w*u,len(out),'blocks %dx%d for %.3f'%(u,v,a))
