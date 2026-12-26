import sys,zlib,struct
f=open(sys.argv[1],'rb').read(); h=f.split(b'\n',3); w,hh=map(int,h[1].split()); d=h[3]; k=int(sys.argv[3]) if len(sys.argv)>3 else 3
raw=b''.join((b'\0'+b''.join(d[(y*w+x)*3:(y*w+x)*3+3]*k for x in range(w)))*k for y in range(hh)); c=lambda t,b:struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b))
open(sys.argv[2],'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w*k,hh*k,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw))+c(b'IEND',b''))
