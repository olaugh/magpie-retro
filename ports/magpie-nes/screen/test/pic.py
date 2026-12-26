# pic.py IN.raw OUT.png [TIMES [tv]]: a picture of palette numbers, in Mesen's colors, enlarged. tv: as a television shows it: the outer 8 lines cut, points 8:7 wide, and
# the signal made and taken apart again as composite video does (the NTSC square wave of each color, luma and chroma low-passed), so the colored fringes of thin letters are there
import sys,zlib,struct,math
PAL=[int(x,16) for x in '666666 002A88 1412A7 3B00A4 5C007E 6E0040 6C0600 561D00 333500 0B4800 005200 004F08 00404D 000000 000000 000000 ADADAD 155FD9 4240FF 7527FE A01ACC B71E7B B53120 994E00 6B6D00 388700 0C9300 008F32 007C8D 000000 000000 000000 FFFEFF 64B0FF 9290FF C676FF F36AFF FE6ECC FE8170 EA9E22 BCBE00 88D800 5CE430 45E082 48CDDE 4F4F4F 000000 000000 FFFEFF C0DFFF D3D2FF E8C8FF FBC2FF FEC4EA FECCC5 F7D8A5 E4E594 CFEF96 BDF4AB B3F3CC B5EBF2 B8B8B8 000000 000000'.split()]
def png(fn,w,h,raw): c=lambda t,b:struct.pack('>I',len(b))+t+b+struct.pack('>I',zlib.crc32(t+b)); open(fn,'wb').write(b'\x89PNG\r\n\x1a\n'+c(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+c(b'IDAT',zlib.compress(raw,6))+c(b'IEND',b''))
d=open(sys.argv[1],'rb').read(); k=int(sys.argv[3]) if len(sys.argv)>3 else 3
if len(sys.argv)<5:
    png(sys.argv[2],256*k,240*k,b''.join((b'\0'+b''.join(PAL[p&63].to_bytes(3,'big')*k for p in d[y*256:y*256+256]))*k for y in range(240))); sys.exit()
LO=[0.350,0.518,0.962,1.550]; HI=[1.094,1.506,1.962,1.962]; BL,WH=0.518,1.962
def wave(p,ph):     # the level of color p at twelfth ph of the carrier
    c,l=p&15,p>>4&3
    if c>13: l=1
    lo,hi=LO[l],HI[l]
    if c==0: lo=hi
    if c>12: hi=lo
    return ((hi if (c+ph)%12<6 else lo)-BL)/(WH-BL)
W=[[wave(p,ph) for ph in range(12)] for p in range(64)]; rows=[]; C=[math.cos(math.pi*(ph+3.9)/6) for ph in range(12)]; S=[math.sin(math.pi*(ph+3.9)/6) for ph in range(12)]
OW=256*k*8//7
for y in range(8,232):
    off=(y*4)%12; sig=[W[d[y*256+x]&63][(x*8+i+off)%12] for x in range(256) for i in range(8)]; N=len(sig); acc=[0.0]; ai=[0.0]; aq=[0.0]
    for n,s in enumerate(sig): ph=(n+off)%12; acc.append(acc[-1]+s); ai.append(ai[-1]+s*C[ph]); aq.append(aq[-1]+s*S[ph])
    row=bytearray()
    for o in range(OW):
        n=(o+0.5)*N/OW
        def box(a,w): u,v=max(0,int(n-w/2)),min(N,int(n+w/2)); return (a[v]-a[u])/max(1,v-u)
        Y=box(acc,12); I=box(ai,24)*2*1.0; Q=box(aq,24)*2*1.0
        for v in (Y+0.956*I+0.621*Q,Y-0.272*I-0.647*Q,Y-1.106*I+1.703*Q): row.append(max(0,min(255,int(255*max(0,v)**1.0))))
    rows.append((b'\0'+bytes(row))*k)
png(sys.argv[2],OW,224*k,b''.join(rows))
