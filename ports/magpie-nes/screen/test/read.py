# read.py: reads the pictures back, letter by letter, and compares with the game itself (../../samplepos/game.gcg played through here), which knows nothing of the cartridge
import re,os
D=os.path.dirname(os.path.abspath(__file__))+'/'; F=open(D+'../fonts.c').read()
def arr(n): return [int(x) for x in re.search(r'const u8 '+n+r'\[\d+\] = \{(.*?)\}',F,re.S).group(1).replace('\n','').split(',') if x.strip()]
f7,w7,ftl,fpt,frk,fbig=[arr(n) for n in ('font7','font7w','fonttl','fontpt','fontrk','fontbig')]
PTS=dict(zip('ABCDEFGHIJKLMNOPQRSTUVWXYZ',[1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10])); PTS['?']=0
PREM='''=..'...=...'..=|.-..."..."...-.|..-...'.'...-..|'..-...'...-..'|....-.....-....|."..."..."...".|..'...'.'...'..|=..'...-...'..='''.split('|'); PREM+=PREM[6::-1]
plays=[]; B={}; states=[]; sc={'p1':0,'p2':0}
for l in open(D+'../../../samplepos/game.gcg'):
    m=re.match(r'>(p\d): (\S+) (\S+) (\S+) \+(\d+) (\d+)',l)
    e=re.match(r'>(p\d): (\S+) -(\S*) \+0',l)
    if not m and not e: continue
    who=(m or e).group(1); rack=(m or e).group(2)
    states.append((dict(B),dict(sc),who,rack,len(plays)))
    if e: plays.append((who,'ex',e.group(3),0)); continue
    c,w,s=m.group(3),m.group(4),int(m.group(5)); down=c[0].isalpha(); r=int(re.sub(r'\D','',c))-1; k=ord(re.sub(r'\d','',c))-65; full=''
    for ch in w:
        if ch=='.': ch=B[r,k]
        B[r,k]=ch; full+=ch
        if down: r+=1
        else: k+=1
    sc[who]+=s; plays.append((who,'play',full,s))
end=(dict(B),{'p1':437,'p2':348},None,None,len(plays))
def bits(rows,w=8): return {(x,y) for y,b in enumerate(rows) for x in range(w) if b<<x&128}
def digits(n,x,y): s=bits([v for v in fpt[n%10*5:n%10*5+5]]); s={(a+x,b+y) for a,b in s}; return s|({(a+x-3,b+y) for a,b in bits(fpt[5:10])} if n>=10 else set())
bad=0; seen=0
def eq(what,a,b):
    global bad,seen; seen+=1
    if a!=b: bad+=1; print('  %s: read %r, should be %r'%(what,a,b))
def line(at,x,y,xe):       # a line of text from x on, to a gap of more than 12 points
    s=''; gap=0
    while x<xe:
        best=None
        for i in range(1,91):
            w=w7[i]
            if not w: continue
            g=bits(f7[i*8:i*8+8])
            if not g: continue
            if all(((a,b) in g)==at(x+a,y+b) for a in range(w) for b in range(8)) and (best is None or w>best[1]): best=(i,w)
        if best: s+=(' ' if gap>=2 and s else '')+(chr(32+best[0]) if best[0]<59 or best[0]>=65 else str(best[0]-59+10)); x+=best[1]; gap=0
        else:
            x+=1; gap+=1
    return s
def check(fn,st,you):
    p=open(D+'../build/'+fn+'.raw','rb').read(); B,sc,who,rack,n=st; at=lambda x,y: p[y*256+x]; print(fn)
    page=0x10 if fn[0]=='H' else 0x0F; ink=0x0F; col={'=':0x16,'-':0x35 if fn[0]=='H' else 0x25,'"':0x01 if fn[0]=='H' else 0x12,"'":0x2C}
    for r in range(15):
        for c in range(15):
            x,y=16+12*c,20+12*r; got=''
            dark={(a,b) for a in range(1,11) for b in range(1,11) if at(x+a,y+b) in (0x0F,0x16)}; red=any(at(x+a,y+b)==0x16 for a in range(1,11) for b in range(1,11))
            if (r,c) in B or any(at(x+a,y+b) in (0x37,0x20) for a,b in ((9,2),(10,9))):
                for ch in PTS:
                    if ch=='?': continue
                    for bl in (0,1):
                        g={(a+1,b+1) for a,b in bits(ftl[(ord(ch)-64)*9:(ord(ch)-63)*9])}|digits(0 if bl else PTS[ch],7,5)
                        if g==dark and red==bool(bl): got=ch.lower() if bl else ch
                eq('square %s%d'%(chr(65+c),r+1),got,B.get((r,c),''))
            else: k=at(x+10,y+10); eq('premium %s%d'%(chr(65+c),r+1),next((q for q in col if col[q]==k),'.'),PREM[r][c])
    big=lambda y: [i for x in (237-6*k for k in range(-1,3)) for i in ()]
    for name,y in (('you',13),('other',35)):
        w=you if name=='you' else ('p1' if you=='p2' else 'p2'); s=''; bg=at(247,y); x=None
        for x in (232-6,232,238-0,): pass
        s=''
        for k in range(3):
            x=248+2-6*(k+1); hit=[d for d in range(10) if all(((a,b) in bits(fbig[d*9:d*9+9]))==(at(x+a,y+5+b)!=bg) for a in range(5) for b in range(9))]
            if not hit: break
            s=str(hit[0])+s
        eq('score of '+w,s,str(sc[w]))
    txt=lambda x,y: at(x,y)!=page if x<250 else False
    rows=[]; y=13+44
    lines=[]
    for yy in range(56,200):
        l=line(txt,200,yy,249)
        if len(l)>2: lines.append(l)
    want=[]
    for w,k,s,v in plays[:n]: want.append((s if k=='play' else 'ex '+(s if w==you or who is None else str(len(s))))+' '+str(v))
    got=[l for l in lines if re.match(r"^(ex )?[A-Za-z0-9]+ \d+$",l) and not re.match(r'^[A-Z] ',l)]
    eq('the list of plays',got,want[-len(got):]); print('  %d plays read: %s ... %s; other lines %s'%(len(got),got[0],got[-1],[l for l in lines if l not in got]))
    if rack:
        s=''
        for i in range(7):
            x=16+17*i; hit=[ch for ch in PTS if all(((a,b) in bits(frk[(0 if ch=='?' else ord(ch)-64)*13:][:13]))==(at(x+2+a,213+b)==ink) for a in range(8) for b in range(8))]; s+=hit[0] if hit else '_'
        eq('rack',s,''.join(sorted(rack.replace('?','')))+'?'*rack.count('?'))
for P in 'GH':
    for fn,st,you in (('pos1',states[15],'p2'),('pos2',states[22],'p1'),('pos3',states[4],'p1'),('over',end,'p1')): check(P+'-'+fn,st,you)
print('%d things read, %d wrong'%(seen,bad)); raise SystemExit(bad!=0)
