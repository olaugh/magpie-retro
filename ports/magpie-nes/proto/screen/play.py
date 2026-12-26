fill(X0-1,Y0-1,182,182,0)
sp=[]
for r in range(15):
    for c in range(15):
        x=X0+12*c; y=Y0+12*r; q=P[r if r<8 else 14-r][c]; ch=BD[r][c]
        if ch=='.':
            if q=='.': fill(x,y,11,11,3)
            else:
                fill(x,y,11,11,2,HU[q]); w=['','DL','TL','DW','TW'][int(q)]
                text(x+2,y+3,w,0 if light else 1)
        else:
            t=ord(ch.upper())-64; bl=ch.islower(); g=[narrow(b) for b in FT[t*8:t*8+8]]
            if t in(17,26): pass
            fill(x,y,11,11,1); v=(2,RED) if bl else (0,None); glyph(x+1,y+1,g,*v)
            n=0 if bl else PTS[t]
            if n>=10: glyph(x+6,y+5,[0x80]*5,*v); n-=10
            glyph(x+7,y+5,FP[n*5:n*5+5],*v)
            if (r,c) in LAST: sp.append((x,y))
for i in range(15):
    text(X0+12*i+4,Y0-8,chr(65+i),QU)
    s=str(i+1)
    if i<9: text(X0-8,Y0+12*i+3,s,QU)
    else:
        for j in range(5): dot(X0-9,Y0+12*i+3+j,QU)
        glyph(X0-7,Y0+12*i+3,F46[(ord(s[1])-32)*6:(ord(s[1])-32)*6+6],QU)
# the panel: 200..251
PX=199
def right(y,s,v,hh=None): text(248-4*len(s)+1,y,s,v,hh)
rows=[]
text(PX,16,'YOU',TX); right(16,'199',TX); text(PX,24,'9:41',TX)
text(PX,34,'MAGPIE',QU); right(34,'312',QU); text(PX,42,'8:15',QU)
fill(PX,51,49,1,QU); text(PX,54,'21 IN BAG',QU)
H_=[('ZOEcIA','36',0),('TITAN','17',1),('AX','38',0),('DICOT','24',1),('OILSTONE','70',0),('INION','27',1),('OESTRIN','81',0)]
y=64
for w,s,p in H_: text(PX,y,w,TX if p==0 else QU); right(y,s,TX if p==0 else QU); y+=8
fill(PX,y,49,1,QU); y+=3
text(PX,y,'250 ITERS',TX); y+=8
for w,s in [('WELK','4.9'),('TWP','4.0'),('AWK','3.8'),('TUP','3.5'),('DUP','3.5')]: text(PX,y,w,TX); right(y,s,2,CYAN); y+=8
text(16,199,'12D (A)WK  36',TX)
for i,t in enumerate(RACK):
    x=16+17*i; fill(x,208,16,16,1)
    g=FR[t*22:t*22+11]; glyph(x+1,y0:=210,g,0)
    n=PTS[t]
    if n>=10: glyph(x+10,218,[0x80]*5,0); n-=10
    glyph(x+12,218,FP[n*5:n*5+5],0)
for i,(b,w) in enumerate([('A','TILE'),('B','UNDO'),('SEL','TURN'),('START','PLAY')]):
    x=140+(i&1)*56; yy=209+(i>>1)*9; x=text(x,yy,b,2,CYAN); text(x+4,yy,w,QU)
