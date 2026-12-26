#!/usr/bin/env python3
"""Play one complete game through Crab's own curses screen on the VAX.
The human side is driven with Crab's own keys: ~ (suggest move) then . (make move),
or = (pass) when it has no suggestion. usage: play_game.py [LIST] [SEED] [BINARY] [OUTNAME] [EXTRAFLAGS]
With CRAB_MACHINE=ss5 or CRAB_MACHINE=sunrun the Sun-4 build is played instead, see ../sun4/sun4con.py."""
import sys,os,json
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vaxcon import *
a=sys.argv[1:]+['']*5
L=a[0] or 'web2'; SEED=a[1] or '1989'; BIN=a[2] or f'/usr/crab/{L}/crab'; NAME=a[3] or f'vax43-{L}-seed{SEED}'; FL=a[4]
D=os.environ.get('CRAB_VAX_DIR',ROOT+'/disk-images/crab/vax43'); GR=ROOT+'/game-records/crab'; SS=ROOT+'/screenshots/crab'
M=os.environ.get('CRAB_MACHINE','vax'); WHERE='4.3BSD, emulated VAX-11/780'
if M=='vax':
    v=Vax(D,log=D+'/game.log'); v.login()
    v.cmd('stty dec 9600'); v.cmd('TERM=vt100; export TERM')
    v.scr=Screen(); v.send(f'{BIN} {FL} -s {SEED}\r')
else:
    sys.path.insert(0,HERE+'/../sun4'); from sun4con import Sun
    WHERE={'ss5':"an emulated SPARCstation 5 (SunOS 4 program; the kernel is NetBSD's with SunOS emulation)",'sunrun':'the SPARC interpreter sunrun'}[M]
    BIN='crab'; NAME=a[3] or f'{M}-{L}-seed{SEED}'; D=os.environ.get('CRAB_LOG_DIR',ROOT+'/emulators/build/crab/sun4')
    v=Sun(M,L,FL.split()+['-s',SEED],log=f'{D}/{NAME}.log')
for _ in range(100):
    v.quiet(1.5,60)
    if 'Your score' in v.scr.text() and 'Get More Help' in v.scr.text(): break
def board():
    c=v.scr.c; return [[c[3+y][23+2*x][0] if c[3+y][23+2*x][0].isalpha() else '' for x in range(1,16)] for y in range(1,16)]
def scores():
    t=v.scr.text(); return tuple(int(re.search(p,t).group(1)) for p in (r"Your score:\s*(-?\d+)",r"CRAB's score:\s*(-?\d+)"))
def rack():
    # row Y=18, col 3..17: letters separated by blanks
    return ''.join(ch for ch,_ in v.scr.c[18][3:18] if ch!=' ').replace('#','?')
def move(o,n):
    new=[(y,x) for y in range(15) for x in range(15) if n[y][x] and not o[y][x]]
    if not new: return None
    ys={y for y,_ in new}; xs={x for _,x in new}
    y,x=new[0]
    if len(new)==1: down=not((x and n[y][x-1]) or (x<14 and n[y][x+1]))
    else: down=len(xs)==1
    dy,dx=(1,0) if down else (0,1)
    while y-dy>=0 and x-dx>=0 and n[y-dy][x-dx]: y-=dy; x-=dx
    w='';yy,xx=y,x
    while yy<15 and xx<15 and n[yy][xx]: w+=n[yy][xx]; yy+=dy; xx+=dx
    return (f'{chr(65+x)}{y+1}' if down else f'{y+1}{chr(65+x)}')+' '+w
def wait(p,t=240):
    "until p is on lines 20-21 of the screen and nothing has changed for a while"
    end=time.time()+t
    while time.time()<end:
        v.quiet(1.0,t)
        if re.search(p,'\n'.join(v.scr.text().split('\n')[20:22])): return
    raise TimeoutError(v.scr.text())
rec=[]; scr=[]
def snap(t): scr.append((t,v.scr.text(),v.scr.dump()))
snap('start'); n=0; over=False
while not over and n<60:
    n+=1; b0=board(); s0=scores(); r=rack()
    v.out=''; v.send('~'); wait(r'\(for -?\d+ points\)|any moves for you')
    snap(f'turn {n}: after ~ (suggested move on the board)')
    if "can't think" in v.scr.text(): v.send('=')
    else: v.send('.')
    wait(r'I get \d+ points|your turn|Play again')
    t=v.scr.text(); snap(f'turn {n}: after the reply')
    over='Play again?' in t
    b1=board(); s1=scores()
    # the suggested move is on the first snapshot of this turn
    c=scr[-2][2]; bs=[[c[3+y][23+2*x][0] if c[3+y][23+2*x][0].isalpha() else '' for x in range(1,16)] for y in range(1,16)]
    m=move(b0,bs); pts=re.search(r'\(for (-?\d+) points\)',scr[-2][1])
    rec.append(('You',r,m or 'pass',int(pts.group(1)) if pts and m else 0))
    m2=move(bs if m else b0,b1); rec.append(('CRAB','',m2 or ('-' if over else 'pass'),None))
    rec.append(('scores',s1))
snap('end'); v.send('n'); v.quiet(1,10); v.halt()
with open(f'{GR}/{NAME}.screens.txt','w') as f:
    for t,x,_ in scr: f.write(f'---- {t}\n{x}\n')
with open(f'{GR}/{NAME}.txt','w') as f:
    f.write(f'Crab on {WHERE}, build {L}, word list {'words' if L=='words' else 'web2'}, command: {BIN} {FL} -s {SEED}\nBoth sides are Crab: the player side uses the keys ~ and . (suggest, make move).\n\n')
    k=0
    for q in rec:
        if q[0]=='You': k+=1; line=f'{k:2d}. You {q[1]:7s} {q[2]:20s} {q[3]:3d}'
        elif q[0]=='CRAB': line+=f'   CRAB {q[2]:20s}'
        else: f.write(line+f'  {q[1][0]}-{q[1][1]}\n')
    f.write('\n'+scr[-1][1]+'\n')
json.dump(rec,open(f'{D}/{NAME}.rec.json','w'))
for tag,i in (('start',0),('suggest',7 if len(scr)>8 else 1),('mid',len(scr)//2),('end',-1))+tuple(('pass',i) for i,q in enumerate(scr) if 'good move -- your turn' in q[1])[:1]:
    j=f'{D}/{NAME}-{tag}.json'; json.dump(scr[i][2],open(j,'w')); subprocess_out=os.system(f"swift '{ROOT}/automation/crab/render.swift' '{j}' '{SS}/{NAME}-{tag}.png'")
    open(f'{SS}/{NAME}-{tag}.txt','w').write(scr[i][1]+'\n')
print(open(f'{GR}/{NAME}.txt').read())
