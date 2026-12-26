"""Drive a SIMH VAX-11/780 console through a pty, without a window (stdlib only),
and keep a VT100 screen of what the VAX sends."""
import os,pty,select,time,signal,re,struct,fcntl,termios
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.abspath(HERE+'/../../..')
class Screen:
    """The part of a VT100 that 4.3BSD termcap entry vt100 uses."""
    def __init__(s,rows=24,cols=80): s.R,s.C=rows,cols; s.clear(); s.y=s.x=0; s.rev=False; s.buf=''; s.top,s.bot=0,rows-1
    def clear(s): s.c=[[(' ',False)]*s.C for _ in range(s.R)]
    def feed(s,t):
        s.buf+=t
        while s.buf:
            b=s.buf; ch=b[0]
            if ch=='\x1b':
                if len(b)<2: return
                if b[1]=='[':
                    m=re.match(r'\x1b\[(\??)([\d;]*)([A-Za-z])',b)
                    if not m:
                        if len(b)<20: return
                        s.buf=b[1:]; continue
                    s.buf=b[m.end():]; s.csi(m.group(2),m.group(3))
                elif b[1] in '()':
                    if len(b)<3: return
                    s.buf=b[3:]
                else:
                    s.buf=b[2:]
                    if b[1]=='M':
                        if s.y==s.top: s.c.insert(s.top,[(' ',False)]*s.C); del s.c[s.bot+1]
                        else: s.y-=1
                continue
            s.buf=b[1:]
            if ch=='\r': s.x=0
            elif ch=='\n': s.lf()
            elif ch=='\b': s.x=max(0,s.x-1)
            elif ch=='\t': s.x=min(s.C-1,(s.x//8+1)*8)
            elif ch>=' ' and ch<'\x7f':
                if s.x>=s.C: s.x=0; s.lf()
                s.c[s.y][s.x]=(ch,s.rev); s.x+=1
    def lf(s):
        if s.y==s.bot: del s.c[s.top]; s.c.insert(s.bot,[(' ',False)]*s.C)
        else: s.y=min(s.R-1,s.y+1)
    def csi(s,p,k):
        n=[int(x or 0) for x in p.split(';')]; a=max(1,n[0])
        if k in 'Hf': s.y=min(s.R,a)-1; s.x=min(s.C,max(1,n[1] if len(n)>1 else 1))-1
        elif k=='A': s.y=max(0,s.y-a)
        elif k=='B': s.y=min(s.R-1,s.y+a)
        elif k=='C': s.x=min(s.C-1,s.x+a)
        elif k=='D': s.x=max(0,s.x-a)
        elif k=='J':
            if n[0]==2: s.clear()
            else:
                s.c[s.y][s.x:]=[(' ',False)]*(s.C-s.x)
                for r in range(s.y+1,s.R): s.c[r]=[(' ',False)]*s.C
        elif k=='K': s.c[s.y][s.x:]=[(' ',False)]*(s.C-s.x)
        elif k=='m':
            for v in n:
                if v==0: s.rev=False
                elif v==7: s.rev=True
        elif k=='r': s.top=a-1; s.bot=(n[1] if len(n)>1 and n[1] else s.R)-1; s.y=s.x=0
    def text(s): return '\n'.join(''.join(ch for ch,_ in r).rstrip() for r in s.c)
    def dump(s): return [[list(q) for q in r] for r in s.c]
class Vax:
    def __init__(s,disk,tape='-',single=False,log=None,extra=None,sim=None):
        s.log=open(log,'w') if log else None; s.out=''; s.scr=Screen()
        sim=sim or ROOT+'/emulators/build/crab/vax780'
        ini=os.path.join(HERE,'boot.ini')
        pid,fd=pty.fork()
        if pid==0:
            os.chdir(disk); os.nice(5); os.execv(sim,[sim,ini,tape,'2' if single else '0'])
        s.pid,s.fd=pid,fd
    def pump(s,t=0.05):
        r,_,_=select.select([s.fd],[],[],t)
        if not r: return False
        try: d=os.read(s.fd,65536).decode('latin1')
        except OSError: return False
        d=''.join(chr(ord(c)&127) for c in d)
        s.out+=d; s.scr.feed(d)
        if s.log: s.log.write(d); s.log.flush()
        return bool(d)
    def expect(s,pat,timeout=60):
        end=time.time()+timeout; rx=re.compile(pat)
        while True:
            m=rx.search(s.out)
            if m: r=s.out[:m.end()]; s.out=s.out[m.end():]; return r
            if time.time()>end: raise TimeoutError(f'{pat!r} not seen; tail {s.out[-300:]!r}')
            s.pump()
    def send(s,t,slow=0):
        for ch in t:
            os.write(s.fd,ch.encode('latin1'))
            if slow: s.pump(slow)
    def cmd(s,c,timeout=60):
        s.type(c+'\r'); r=s.expect(r'\nVAX> ',timeout)
        return r.rsplit('\nVAX> ',1)[0].partition('\n')[2].replace('\r','')
    def type(s,t):
        "type a line, waiting for the echo of every character: none are lost on a busy Mac"
        s.out=''
        for i,ch in enumerate(t):
            os.write(s.fd,ch.encode()); end=time.time()+20
            while len(s.out)<=i and time.time()<end: s.pump()
    def quiet(s,t=0.4,maxt=30):
        end=time.time()+maxt; last=time.time()
        while time.time()<end:
            if s.pump(0.05): last=time.time()
            elif time.time()-last>t: return
    def login(s,date='8908091000'):
        s.expect(r'login: ',500); s.quiet(1); s.type('root\r')
        s.expect(r'# ',60); s.quiet(1); s.type('exec /bin/sh\r'); s.expect(r'\n# ',60)
        s.type("PS1='VAX> '; PATH=.:/usr/ucb:/bin:/usr/bin:/etc:/usr/games; export PATH\r"); s.expect(r'\nVAX> ',60)
        if date: s.cmd('date '+date)
    def halt(s):
        s.send('sync;sync;sync\r'); s.quiet(1,10); s.send('\x05')
        try: s.expect('sim>',10); s.send('q\r'); s.quiet(0.5,3)
        except Exception: pass
        try: os.kill(s.pid,signal.SIGKILL)
        except ProcessLookupError: pass
        os.waitpid(s.pid,0)
