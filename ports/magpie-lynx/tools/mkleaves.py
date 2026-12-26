# mkleaves.py IN.lv4 OUT.lyl OUT.q4: the leaves of 1 to 4 tiles as a byte each, a number in a table of 256 values; none is off by more than an eighth of a point.
#  .lyl: 31464 numbers in the order of the table, then the 256 values (low bytes, high bytes), then ten weights for the leaves of 5 and 6 tiles, low byte first. 16 blocks of the card
#  .q4: the same values as an .lv4 again, for the engine on the Mac that the tests compare with
import sys,struct
b=open(sys.argv[1],'rb').read(); v=struct.unpack('>31474h',b); w=v[:10]; v=v[10:]
s=sorted(set(v)); T=[]; at={}; i=0
from collections import Counter
n=Counter(v)
while i<len(s):
    j=i
    while j<len(s) and s[j]<=s[i]+2: j+=1
    g=s[i:j]; c=min(range(g[0],g[-1]+1),key=lambda x:(max(abs(x-y) for y in g),sum(n[y]*abs(x-y) for y in g)))
    for y in g: at[y]=len(T)
    T.append(c); i=j
assert len(T)<=256; e=max(abs(T[at[x]]-x) for x in v); print(sys.argv[2],len(T),'values, at most',e,'eighths off, mean %.3f'%(sum(abs(T[at[x]]-x) for x in v)/len(v)))
T+=[0]*(256-len(T)); o=bytes(at[x] for x in v)+bytes(x&255 for x in T)+bytes(x>>8&255 for x in T)+b''.join(struct.pack('<h',x) for x in w); o+=b'\xff'*(16*2048-len(o)); assert len(o)==32768
open(sys.argv[2],'wb').write(o); open(sys.argv[3],'wb').write(struct.pack('>31474h',*w,*[T[at[x]] for x in v]))
