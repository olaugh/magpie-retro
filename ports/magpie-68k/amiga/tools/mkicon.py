#!/usr/bin/env python3
"""mkicon.py DIR: tool.info, disk.info and drawer.info, as the Workbench of 1.2 and later reads them (struct DiskObject, planar images). The picture is a tile with an M.
Written from the published structures; Workbench's four colors: 0 blue, 1 white, 2 black, 3 orange"""
import struct,sys
W,H=48,24
def picture(hi):
    p=[[0]*W for _ in range(H)]; edge,face,ink=2,1 if not hi else 3,2
    for y in range(1,H-1):
        for x in range(4,W-4): p[y][x]=face if 2<=y<H-2 and 6<=x<W-6 else edge
    M=['####......####','#####....#####','######..######','####.####.####','####..##..####','####......####','####......####','####......####','####......####']
    for y,r in enumerate(M):
        for x,c in enumerate(r):
            if c=='#': p[5+y][11+x]=ink
    for y,r in enumerate(['.###.','#...#','...#.','#...#','.###.']):
        for x,c in enumerate(r):
            if c=='#': p[15+y][32+x]=ink
    return p
def planes(p):
    o=b''
    for b in range(2):
        for r in p:
            v=0
            for c in r: v=v<<1|(c>>b&1)
            o+=v.to_bytes(W//8,'big')
    return o
def image(p): return struct.pack('>4hhIBBI',0,0,W,H,2,1,3,0,0)+planes(p)
def info(kind,tool=None,drawer=False,stack=8192):
    NO=-2147483648
    g=struct.pack('>I4hHHHIIIiIHI',0,0,0,W,H+1,6,3,1,1,1,0,0,0,0,1)       # Gadget: GADGIMAGE|GADGHIMAGE, RELVERIFY|IMMEDIATE, BOOLGADGET; UserData: version 1
    o=struct.pack('>HH',0xE310,1)+g+struct.pack('>BxIIiiIIi',kind,1 if tool else 0,0,NO,NO,1 if drawer else 0,0,stack)
    if drawer: o+=struct.pack('>4hBBIIIIIIIhhHHH',50,40,400,100,255,255,0,0x0240027F,0,0,0,0,0,90,40,65535,65535,1)+struct.pack('>ii',0,0)
    o+=image(picture(0))+image(picture(1))
    if tool: t=tool.encode()+b'\0'; o+=struct.pack('>I',len(t))+t
    return o
d=sys.argv[1]+'/'
open(d+'tool.info','wb').write(info(3)); open(d+'disk.info','wb').write(info(1,'SYS:System/DiskCopy',True)); open(d+'drawer.info','wb').write(info(2,None,True))
