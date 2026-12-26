"""sheet.py OUT.png W-scale H-scale FILE.ppm... [-c X]: pictures side by side; -c X: only what is right of X (the panel)"""
import sys,zlib,struct
a=sys.argv[1:]; cut=0
if '-c' in a: i=a.index('-c'); cut=int(a[i+1]); del a[i:i+2]
out,sx,sy=a[0],int(a[1]),int(a[2]); P=[]
for f in a[3:]:
    b=open(f,'rb').read(); h,d=b.split(b'\n',1); _,w,g,_=h.split(); w,g=int(w),int(g); P.append([d[3*(w*y+cut):3*w*(y+1)] for y in range(g)])
H=max(map(len,P)); rows=[]
for y in range(H):
    r=b'\x80'*24
    for p in P:
        l=p[y] if y<len(p) else b'\x80'*len(p[0]); r+=b''.join(l[i:i+3]*sx for i in range(0,len(l),3))+b'\x80'*24
    rows+=[b'\0'+r]*sy
W=(len(rows[0])-1)//3; ck=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
open(out,'wb').write(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',struct.pack('>IIBBBBB',W,len(rows),8,2,0,0,0))+ck(b'IDAT',zlib.compress(b''.join(rows)))+ck(b'IEND',b''))
