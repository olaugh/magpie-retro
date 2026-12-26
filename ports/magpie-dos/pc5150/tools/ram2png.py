#!/usr/bin/env python3
"""ram2png.py DIR PREFIX: the pictures of a test run (SHOTxx.RAM, the card's memory, named in OUT.TXT) as PNG files, each pixel spread to its shape on a 4:3 monitor, 1280 x 960:
PREFIX-MODE-WHAT-dark.png. The Hercules' picture is left black and white; EGA and VGA colors are those ../../screen/video.c sets, given as PAL, 16 lines of r g b, or else the card's first ones"""
import sys,re,os,zlib,struct
d,pre=sys.argv[1:3]; N=['CGA320','CGA640','HERC','EGA','VGA']; S=[(320,200),(640,200),(720,348),(640,350),(640,480)]
ck=lambda t,x: struct.pack('>I',len(x))+t+x+struct.pack('>I',zlib.crc32(t+x))
std=[tuple((255 if v&8 else 170) if v>>(2-i)&1 else (85 if v&8 else 0) for i in range(3)) for v in range(16)]; pals={}
for m in re.finditer(r'PAL (\d) (\w+) ([\d ]+)',open(d+'/OUT.TXT',errors='replace').read()): v=[int(x) for x in m[3].split()]; pals[m[1],m[2]]=[tuple(v[i:i+3]) for i in range(0,48,3)]
for m in re.finditer(r'SHOT (\w\w) (\d) (\w+) (\w+)',open(d+'/OUT.TXT',errors='replace').read()):
    n,mode,look,what=m[1],int(m[2]),m[3],m[4]; f=f'{d}/SHOT{n.upper()}.RAM'
    if not os.path.exists(f): continue
    b=open(f,'rb').read(); w,h=S[mode]; W,H=1280,960; mx=[x*w//W for x in range(W)]; rows=[]; last=-1; pal=pals.get((m[2],look),std)
    if mode==0: pal=[(0,0,0),(85,255,255),(255,85,85),(255,255,255)]
    if mode in(1,2): pal=[(0,0,0),(255,255,255)]
    for Y in range(H):
        y=Y*h//H
        if y!=last:
            last=y
            if mode==0: o=(y&1)*8192+(y>>1)*80; r=[b[o+(x>>2)]>>(6-2*(x&3))&3 for x in range(w)]
            elif mode==1: o=(y&1)*8192+(y>>1)*80; r=[b[o+(x>>3)]>>(7-(x&7))&1 for x in range(w)]
            elif mode==2: o=(y&3)*8192+(y>>2)*90; r=[b[o+(x>>3)]>>(7-(x&7))&1 for x in range(w)]
            else: r=[sum((b[p*h*80+y*80+(x>>3)]>>(7-(x&7))&1)<<p for p in range(4)) for x in range(w)]
            c=[bytes(pal[v]) for v in r]; l=b'\0'+b''.join([c[x] for x in mx])
        rows.append(l)
    open(f'{pre}-{N[mode]}-{what.lower()}-{look}.png','wb').write(b'\x89PNG\r\n\x1a\n'+ck(b'IHDR',struct.pack('>IIBBBBB',W,H,8,2,0,0,0))+ck(b'IDAT',zlib.compress(b''.join(rows),6))+ck(b'IEND',b''))
