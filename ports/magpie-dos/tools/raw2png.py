#!/usr/bin/env python3
"""vtest's raw pictures as PNG, each pixel spread to its shape on a 4:3 monitor (nearest pixel, 1280 x 960 or more): raw2png.py OUTDIR FILE.RAW..."""
import sys,os,zlib,struct
SZ=[(320,200),(640,200),(720,348),(640,350),(640,480),(640,480),(800,600),(1024,768)]
ck=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
for f in sys.argv[2:]:
    d=open(f,'rb').read(); m=int(os.path.basename(f)[1]); w,h=SZ[m]; p=[d[i*3:i*3+3] for i in range(256)]; d=d[768:]; assert len(d)==w*h,(f,len(d))
    W,H=(1280,960) if m<6 else (1600,1200) if m==6 else (2048,1536); mx=[x*w//W for x in range(W)]; rows=[]; last=-1
    for y in range(H):
        s=y*h//H
        if s!=last: r=[p[c] for c in d[s*w:s*w+w]]; l=b'\0'+b''.join([r[x] for x in mx]); last=s
        rows.append(l)
    o=sys.argv[1]+'/'+os.path.basename(f)[:-4].lower()+'.png'; open(o,'wb').write(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',struct.pack('>IIBBBBB',W,H,8,2,0,0,0))+ck(b'IDAT',zlib.compress(b''.join(rows),6))+ck(b'IEND',b''))
