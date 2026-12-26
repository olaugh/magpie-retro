
F55=font('font.c','font55'); X0,Y0=16,24
fill(X0-1,Y0-1,121,121,0)
for r in range(15):
    for c in range(15):
        x=X0+8*c; y=Y0+8*r; q=P[r if r<8 else 14-r][c]; ch=BD[r][c]
        if ch=='.': fill(x,y,7,7,2 if q!='.' else 3,HU.get(q))
        else:
            t=ord(ch.upper())-64; fill(x,y,7,7,1); glyph(x+1,y+1,F55[t*5:t*5+5],*((2,RED) if ch.islower() else (0,None)))
for i in range(15):
    text(X0+8*i+2,Y0-8,chr(65+i),QU); s=str(i+1)
    if i<9: text(X0-6,Y0+8*i+1,s,QU)
    else:
        for j in range(5): dot(X0-7,Y0+8*i+1+j,QU)
        text(X0-5,Y0+8*i+1,s[1],QU)
PX=144
def right(x,y,s,v,hh=None): text(x-4*len(s)+1,y,s,v,hh)
text(PX,16,'YOU 199   MAGPIE 312',TX); text(PX,26,'TURN 24 OF 24',TX); right(247,26,'250 ITERS',QU); fill(PX,34,103,1,QU)
text(PX,37,'PLAY',QU); right(207,37,'PTS',QU); right(227,37,'WIN%',QU); right(247,37,'EQ',QU)
for i,(k,w,p,a,e) in enumerate([('12D','(A)WK','36','18.4','+4.9'),('3C','WELKT','33','17.0','+4.0'),('10A','D(I)SKEPT','30','16.2','+3.8'),('6J','(F)UTZED','28','15.1','+3.5'),('N10','TUP','21','14.8','+3.5')]):
    y=46+9*i; text(PX,y,k,TX); text(PX+16,y,w,TX); right(207,y,p,QU); right(227,y,a,TX); right(247,y,e,TX)
text(16,152,'THE PLAY OF THIS TURN: 12D (A)WK  36',TX)
for i,(b,w) in enumerate([('LEFT/RIGHT','OTHER TURNS'),('A','SHOW ON THE BOARD'),('SEL','SIMULATE'),('START','MENU')]):
    x=16+(i&1)*112; yy=209+(i>>1)*9; x=text(x,yy,b,2,CYAN); text(x+4,yy,w,QU)
