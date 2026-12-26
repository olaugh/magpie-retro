# fat.py OUT.img FILE...: a 1.44 MB FAT12 floppy image holding the files (8.3 names), written from scratch
import sys,os
out,files=sys.argv[1],sys.argv[2:]
img=bytearray(1474560)
b=bytearray(512); b[0:3]=b'\xeb\x3c\x90'; b[3:11]=b'MSDOS5.0'
b[11:13]=(512).to_bytes(2,'little'); b[13]=1; b[14]=1; b[16]=2; b[17:19]=(224).to_bytes(2,'little')
b[19:21]=(2880).to_bytes(2,'little'); b[21]=0xF0; b[22]=9; b[24]=18; b[26]=2
b[38]=0x29; b[39:43]=b'\1\2\3\4'; b[43:54]=b'TSP        '; b[54:62]=b'FAT12   '; b[510:512]=b'\x55\xaa'
img[0:512]=b
fat=[0xFF0,0xFFF]; root=bytearray(); data=33*512
for f in files:
    d=open(f,'rb').read(); n,_,e=os.path.basename(f).upper().partition('.')
    assert len(n)<=8 and len(e)<=3,f
    c=(len(d)+511)//512; first=len(fat) if c else 0
    assert len(fat)+c<=2849,'full'
    off=data+(len(fat)-2)*512; img[off:off+len(d)]=d
    fat+=[len(fat)+i+1 for i in range(c-1)]+([0xFFF] if c else [])
    root+=n.ljust(8).encode()+e.ljust(3).encode()+b'\x20'+bytes(10)+(0x6000).to_bytes(2,'little')+(((1995-1980)<<9)|(6<<5)|3).to_bytes(2,'little')+first.to_bytes(2,'little')+len(d).to_bytes(4,'little')
t=bytearray(9*512)
for i,v in enumerate(fat):
    o=i*3//2
    if i&1: t[o]|=(v&15)<<4; t[o+1]=v>>4
    else: t[o]=v&255; t[o+1]|=v>>8
img[512:512+len(t)]=t; img[512*10:512*10+len(t)]=t; img[19*512:19*512+len(root)]=root
open(out,'wb').write(img); print(len(files),'files',2849-len(fat),'sectors free')
