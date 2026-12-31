# mem.py: what PICO-8 counts for each kind of thing kept in memory (bytes each, 400 kept at once); then the same in p8sim
import subprocess,sys
T=[('nil slot','nil'),('empty','{}'),('ar1','{1}'),('ar2','{1,2}'),('ar3','{1,2,3}'),('ar4','{1,2,3,4}'),('ar8','{1,2,3,4,5,6,7,8}'),('h1','{x=1}'),('h2','{x=1,y=2}'),('h3','{x=1,y=2,z=3}'),('h5','{x=1,y=2,z=3,a=1,b=2}'),('fill5','fill(1,5)'),('fill9','fill(1,9)'),('fill0_26','fill(0,26)'),('fill0_224','fill(0,224)'),('str1000','tostr(i)..rep(1000)'),('str8','tostr(1000+i)..rep(4)'),('clos0','function() end'),('clos1','function() return i end'),('clos3','function() return i,u,v end'),('coro','cocreate(fill)'),('add5','adds(5)'),('add9','adds(9)'),('add17','adds(17)')]
s='function rep(n) local s="" for i=1,n do s..="a" end return s end function fill(a,b) local t={} for i=a,b do t[i]=i end return t end function adds(n) local t={} for i=1,n do add(t,i) end return t end\n'
for n,c in T: s+='do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=%s end local b=stat(0) printh("%s|"..(b-a)*2.56) end\n'%(c.replace('%','%%'),n)
s+='local g={} local a,a9=stat(0),stat(99) for i=1,3000 do local x={1,2,3} end printh("garbage stat0 "..stat(0)-a.." stat99 "..stat(99)-a9) printh("base "..stat(0)) printh"DONE"\n'
open('mem.p8','w').write('pico-8 cartridge // http://www.pico-8.com\nversion 41\n__lua__\n'+s)
R=[dict(l.split('|') if '|' in l else (l,'') for l in subprocess.run(c,capture_output=True,text=True).stdout.split('\n')) for c in([sys.executable,'runp8.py','mem.p8','50'],['./p8sim','mem.p8'])]
for k in R[0]: print(k,R[0][k],R[1].get(k,'-'))
print([k for k in R[1] if k not in R[0]])
