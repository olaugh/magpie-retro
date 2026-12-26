# hot.py md|sn|gb PCLOG[-LESS] [N] (LESS: another log to take away, as of the same game without the long simulation): what the processor was doing, by function, and whether that is C or assembly. Waiting for a button is left out
import sys,re,bisect,collections,os
R=os.path.dirname(os.path.abspath(__file__))+'/../../'; w=sys.argv[1]; S={}
def add(a,n,asm): S.setdefault(a,(n,asm))
if w=='md':
    asm=set(re.findall(r'^\s*\.glob\w*\s+(\w+)',''.join(open(R+'magpie-retro/play/'+f).read() for f in ('gen68k.s','shadow68.s','boot.s')),re.M)); al=set(re.findall(r'^(\w+):',''.join(open(R+'magpie-retro/play/'+f).read() for f in ('gen68k.s','shadow68.s','boot.s')),re.M))
    for l in open(R+'common/build/md.sym'):
        x=l.split()
        if len(x)==2 and not x[0].startswith('.'): add(int(x[1],16),x[0],x[0] in al)
elif w=='sn':
    for l in open(R+'magpie-snes/play/build/magpie.map'):
        x=l.split()
        if len(x)==5 and re.match(r'^[A-Za-z_]\w*$',x[4]) and re.match('^[0-9a-f]+$',x[0]) and 0x100<=int(x[0],16)<0x10000: add(0xFD0000|int(x[0],16),x[4],False)
    for l in open(R+'common/build/hw.lbl'):
        x=l.split()
        if not x[2].startswith(('.@','.LOCAL-')): add(0xC00000|int(x[1],16)&0xFFFF,x[2][1:],True)
else:
    G={}
    for l in open(R+'magpie-gameboy/play/build/magpie.tmp.noi'):
        m=re.match(r'DEF (\S+) 0x([0-9A-F]+)',l)
        if m: G[m[1]]=int(m[2],16)
    B=R+'magpie-gameboy/play/build/'
    for f in os.listdir(B):
        if not f.endswith('.lst'): continue
        L=[];area=''
        for l in open(B+f,errors='replace'):
            m=re.search(r'\.area\s+(\S+)',l); area=m[1] if m else area
            m=re.match(r'\s+([0-9A-F]{6,8})\s+\d+\s+([A-Za-z_.]\w*)::?',l)
            if m and re.match('_CODE|_HOME',area): L.append((int(m[1],16),m[2],area))
        for ar in {x[2] for x in L}:
            b=[G[n]-a for a,n,r in L if r==ar and n in G and (G[n]<0x8000 or 0x10000<=G[n]<0x80000)]
            if b:
                for a,n,r in L:
                    if r==ar: add(a+b[0],n,f in('gengb.lst','shadowgb.lst'))
    for n,a in G.items():
        if (a<0x8000 or 0x10000<=a<0x80000) and not re.match('[sl]__|\\.',n): add(a,n,True)      # the compiler's own library is assembly
K=sorted(S); c=collections.Counter(); wait=0; t=0; IDLE=re.compile('waitkey|v_wait|vsync|v_pad|wait_vbl|joypad|hALT|person|v_ticks|look|isr|int_|^send$|^nmi$|^irq$')
def count(f,sign):
    global wait,t
    for l in open(f):
        x=int(l,16); i=bisect.bisect_right(K,x)-1; n=S[K[i]] if i>=0 and x-K[i]<0x4000 else ('RAM or unknown',False)
        if IDLE.search(n[0]): wait+=sign; continue
        c[n]+=sign; t+=sign
        if n[0]=='RAM or unknown': odd[x&~15]+=sign
odd=collections.Counter(); F=sys.argv[2].split('-less='); count(F[0],1)
if len(F)>1: count(F[1],-1)
print('%s: %d frames working, %d waiting or in the pad; C %.1f%%'%(w,t,wait,100*sum(k for (n,a),k in c.items() if not a)/max(1,t)))
for (n,a),k in c.most_common(int(sys.argv[3]) if len(sys.argv)>3 else 16): print('  %5.1f%% %s %s'%(100*k/t,'asm' if a else 'C  ',n))
if odd: print('  unknown:',[(hex(a),k) for a,k in odd.most_common(4)])
