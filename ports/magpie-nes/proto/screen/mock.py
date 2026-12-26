# the screen as the NES would hold it: 960 cells of 8x8, 2 bits a pixel, one of four palettes a cell. Checks that rule, writes scr.bin for demo.s
import re,sys
D='/Users/john/sources/dec24-consoles/'
light=len(sys.argv)>1 and sys.argv[1]=='light'; scene=int(sys.argv[2]) if len(sys.argv)>2 else 0
def font(f,n):
    s=open(D+'common/'+f).read(); i=s.index(n+'['); a=s.index('{',i); b=s.index('}',a); return [int(x) for x in re.findall(r'\d+',s[a:b])]
F46=font('font.c','font46'); FT=font('tilefont.c','fonttile'); FP=font('tilefont.c','fontpts'); FR=font('rackfont11.c','fontrack11')
S=open(D+'samplepos/samplepos.h').read()
BD=re.findall(r'\{((?:"[^"]{15}", ){14}"[^"]{15}")\}',S)[scene]; BD=re.findall(r'"([^"]{15})"',BD)
LAST=[(10,c) for c in range(5,12)] if scene==0 else [(11,11),(11,12),(11,13)] if scene==1 else [(5,c) for c in range(5,9)]
RACK=[[4,5,11,16,20,21,0],[0,1,5,13,0,0,0],[1,5,5,5,8,13,24]][scene]
P=['4..1...4...1..4','.3...2...2...3.','..3...1.1...3..','1..3...1...3..1','....3.....3....','.2...2...2...2.','..1...1.1...1..','4..1...3...1..4']
PTS=[0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10]
W,H=256,240; px=[[0]*W for _ in range(H)]; hue=[[None]*W for _ in range(H)]
# values: 0 dark (grid, ink, page), 1 ivory, 2 the cell's hue, 3 slate (empty squares, quiet text)
BG=3 if light else 0; TX=0 if light else 1; QU=2 if light else 3; QH=2
TXT=[0]
def dot(x,y,v,h=None):
    if v==2 and h is None: h=QH
    if light and v==2 and h==CYAN and TXT[0]: h=BLUE
    px[y][x]=v; hue[y][x]=h if v==2 else None
def fill(x,y,w,h,v,hh=None):
    for j in range(y,y+h):
        for i in range(x,x+w): dot(i,j,v,hh)
def glyph(x,y,rows,v,hh=None,n=8):
    for j,r in enumerate(rows):
        for i in range(n):
            if r>>(n-1-i)&1: dot(x+i,y+j,v,hh)
def text(x,y,s,v,hh=None):
    TXT[0]=1
    for ch in s:
        if '[' <= ch <= '`': pass
        glyph(x,y,F46[(ord(ch)-32)*6:(ord(ch)-32)*6+6],v,hh); x+=4+(2 if '['<=ch<='`' else 0)
    TXT[0]=0
    return x
def narrow(r):   # 6 wide to 5
    return r if not r&4 else ((r&0xE0)|((r&0x0C)<<1)) if False else (r&0xC0)|((r&0x1C)<<1)
fill(0,0,W,H,BG)
X0,Y0=16,16; RED,PINK,BLUE,CYAN=0,1,2,3; HU={'4':RED,'3':PINK,'2':BLUE,'1':CYAN}
sp=[]
if len(sys.argv)>3: exec(open('scr/study.py').read())
else:
    exec(open('scr/play.py').read())
# cells
bad=0; pal=[0]*960; pix=bytearray()
for k in range(960):
    cx,cy=k%32*8,k//32*8; hs={}
    for j in range(8):
        for i in range(8):
            h=hue[cy+j][cx+i]
            if h is not None: hs[h]=hs.get(h,0)+1
    if len(hs)>1:
        bad+=1; keep=max(hs,key=hs.get)
        for j in range(8):
            for i in range(8):
                h=hue[cy+j][cx+i]
                if h is not None and h!=keep: px[cy+j][cx+i]=3
        hs={keep:1}
    pal[k]=next(iter(hs)) if hs else 0
    a=bytearray(16)
    for j in range(8):
        for i in range(8):
            v=px[cy+j][cx+i]; a[j]|=(v&1)<<(7-i); a[j+8]|=(v>>1)<<(7-i)
    pix+=a
print('cells with two hues:',bad)
DK=[0x0F,0x37,None,0x00]; LT=[0x0F,0x20,None,0x10]
hc=[0x16,0x25,0x12,0x2C] if not light else [0x16,0x35,0x11,0x2C]
pb=bytearray()
for h in range(4): pb+=bytes([(DK,LT)[light][0],(DK,LT)[light][1],hc[h],(DK,LT)[light][3]])
pb+=bytes([0x0F,0x28,0x28,0x28]+[0x0F,0x21,0x21,0x21]+[0x0F,0x16,0x16,0x16]+[0x0F]*4)
# last play: an amber sprite of 8 x 11 over the middle of each tile, its letter cut out: two 8x8 sprites each. In the pattern page after the picture
oam=bytearray(); spt=bytearray(16)
for x,y in sp:
    for part in range(2):
        a=bytearray(16)
        for j in range(8):
            for i in range(8):
                yy=y+part*8+j; xx=x+i+2
                if yy<y+11 and px[yy][xx]==1: a[j]|=128>>i
        oam+=bytes([y+part*8-1,len(spt)//16,0,x+2]); spt+=a
oam=oam.ljust(256,b'\xff'); spt=spt.ljust(4096,b'\0')
open('scr/scr.bin','wb').write(bytes(pix).ljust(16384,b'\0')+spt)   # 20480
open('scr/att.bin','wb').write(bytes((k>>8)|pal[k]<<6 for k in range(960)).ljust(1024,b'\0')+bytes(pb)+oam)
