# sums.py: how often two different cells at the same place have the same sum, over the gallery's pictures: which sum hw.s should use
import glob,random
def cells(f):
    p=open(f,'rb').read(); L=f.split('/')[-1][0]=='H'; pal={0x0F:0,0x37:1,0x00:3} if not L else {0x0F:0,0x20:1,0x10:3}; o=[]
    for k in range(928):
        b=[0]*16
        for y in range(8):
            for x in range(8):
                v=pal.get(p[(k//32*8+y)*256+k%32*8+x],2)
                if v&1:b[y]|=128>>x
                if v&2:b[y+8]|=128>>x
        o.append(tuple(b))
    return o
S=[[cells(f) for f in sorted(glob.glob('build/%s-*.raw'%c))] for c in 'GH']
def rol(b):
    a=c=0
    for v in b: a^=v; a,c=((a<<1)|c)&255,a>>7
    return (a+c)&255
def crc(poly):
    def f(b):
        a=0
        for v in b: a=((a<<1)&255)^(poly if a&128 else 0)^v
        return a
    return f
def crcadd(b):
    a=0
    for v in b: a=((a<<1)&255)^(0x1D if a&128 else 0); a=(a+v)&255
    return a
random.seed(1); T=list(range(256)); random.shuffle(T)
def pearson(b):
    a=0
    for v in b: a=T[a^v]
    return a
for n,f in (('eor, rol',rol),('crc 1D',crc(0x1D)),('crc 07',crc(7)),('crc 4D',crc(0x4D)),('crc A9',crc(0xA9)),('crc 1D, adc',crcadd),('table',pearson)):
    t=e=0; memo={}
    for P in S:
        for k in range(928):
            l=[X[k] for X in P]; s=[memo.setdefault(c,f(c)) if c not in memo else memo[c] for c in l]
            for i in range(len(l)):
                for j in range(i):
                    if l[i]!=l[j]: t+=1; e+=s[i]==s[j]
    print('%-12s one in %.0f'%(n,t/max(e,1)))
