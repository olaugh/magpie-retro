# cart.py: builds the game cartridge out of the sources, with its font
import re,os
HERE=os.path.dirname(os.path.abspath(__file__))
from data import p8
def font():
    F=bytearray(2048); F[0:6]=bytes([5,5,7,0,0,1]); adj=[0]*256
    def put(c,rows,w):
        for y,r in enumerate(rows): F[c*8+y]=sum(1<<i for i,ch in enumerate(r) if ch in'1#')
        adj[c]=(w-5)&7
    big=dict((a,b[:35]) for a,b in re.findall(r'\["?(\?)"?\]="([01]+)"',open(HERE+'/../magpie-picotron/game/ui.lua').read())+re.findall(r'\b([A-Z])="([01]{40})"',open(HERE+'/../magpie-picotron/game/ui.lua').read()))
    big['Q']="01100100101001010010100101011001110"
    small=dict(re.findall(r'\b([a-z])="([01]{15,25})"',open(HERE+'/font/draw8.lua').read().split('\n')[0])); small['?']='111001010000010'
    for c in 'ABCDEFGHIJKLMNOPQRSTUVWXYZ?':
        g=big[c]; k=64 if c=='?' else ord(c); put(k,[g[i:i+5] for i in range(0,35,5)],6)
        g=small[c.lower()]; w=len(g)//5; R=[g[i:i+w] for i in range(0,len(g),w)]; k=32 if c!='?' else 0
        put(96 if c=='?' else ord(c)+32,R,w+1); put(160 if c=='?' else ord(c)+96,['']+[('' if w==5 else '0')+r for r in R],7)
    dg={'0':"111101101101111",'1':"11111",'2':"111001111100111",'3':"111001111001111",'4':"101101111001001",'5':"111100111001111",'6':"111100111101111",'7':"111001001001001",'8':"111101111101111",'9':"111101111001111"}
    for c,g in dg.items(): w=len(g)//5; put(ord(c),[g[i:i+w] for i in range(0,len(g),w)],w+1)
    put(159,['0000001']*6+['1111111'],7); put(ord('>'),['1','11','1'],4); put(ord('<'),['111','01'],4)
    put(ord('!'),['1','11','111','1111','11111','111'],6)
    for c in range(16,256): F[c//2]|=adj[c]<<(4*(c&1))
    return bytes(F)
PRE=os.environ.get('LEX','NWL23')[:3].lower()
def lexed(t):  # the sources are written for NWL23; CSW24's own values go in here
    if PRE=='nwl': return t
    for a,b in(('"nwl"','"csw"'),('-23.125','-28.375'),('-46.8125','-45.1875'),('1.875*','2.5625*'),('-153 ','-157.1875 ')): assert t.count(a)==1,a; t=t.replace(a,b)
    return t.replace('nwl23"','csw24"').replace('magpie_nwl23','magpie_csw24')
def engine(): return open(HERE+'/consts_%s.lua'%PRE).read()+lexed(open(HERE+'/engine.lua').read())
def source():
    g=open(HERE+'/game.lua').read()
    return engine()+(g if PRE=='nwl' else g.replace('nwl23"','csw24"').replace('magpie_nwl23','magpie_csw24'))
def make(name,code):
    open(HERE+'/build/%s.p8'%name,'w').write(p8(font()).replace('-- data\n',code))
if __name__=='__main__': make('magpie_'+PRE,source())
