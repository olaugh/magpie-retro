# peak.py <p8 folder> <out> <LEX>: a computer v computer cartridge that notes the memory in use at its fullest moments.
# seed and games come from the driver; also runs in real PICO-8 (SEED, GAMES in the environment here)
import sys,os; D,O,LEX=sys.argv[1:4]; os.environ['LEX']=LEX; sys.path.insert(0,D); os.chdir(D)
from cart import *
s=source()
for a,b in(('mv={} -- 200 kb','PB(1) mv={}'),('function ahead(m,k)\n','function ahead(m,k)\n PB(2)\n'),("lost,L=l[1][1]-m[1],l","PB(3) lost,L=l[1][1]-m[1],l")): assert s.count(a)==1,a; s=s.replace(a,b)
s=s.replace('dget(i)','1').replace('magpie_%s23'%LEX[:3].lower(),'magpie_test')
i=s.index('-- drawing'); j=s.index('-- input'); s=s[:i]+'function paint() end function is(s) return count(split(s),md)>0 end hs={}\n'+s[j:]   # no pictures: tokens for the probe
s='PK={0,0,0} PW={} function PB(i) if i~=2 or rnd(40)<1 then local m=stat(0) if(m>PK[i])PK[i]=m PW[i]=#bag.." "..#hist.." "..(rk[tn] and #tl(rk[tn]) or 0) end end\n'+s
s+='''
for g=%s,%s do srand(g) _init() op={2,4,1,1} pz=nil newgame() wt=0 local n=0
while md~="over" and n<20000 do n+=1 if(md=="show" or md=="first")wt=0
 _update() flip() end
review(#hist) while(co)_update() flip()
printh("seed "..g.." "..sc[1].."-"..sc[2].." search "..PK[1].." at "..(PW[1] or "").." | ahead "..PK[2].." at "..(PW[2] or "").." | review "..PK[3]) PK={0,0,0} end
printh"DONE"
'''%(os.environ.get('SEED','1'),int(os.environ.get('SEED','1'))+int(os.environ.get('GAMES','1'))-1)
make(O,s); print(__import__('tokens').count(s),'tokens')
