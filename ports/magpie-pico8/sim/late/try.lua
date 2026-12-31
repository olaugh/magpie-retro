-- try.lua <pos> <parts> <part>: choose() with other settings: which play it takes and the seconds it needs, at several clocks
_init() op={2,4,1,1}
function rdpos(l)
 local p=split(l,"|",false) local R=split(p[2],"/",false) local q=0 b={}
 local i=1 while i<=#p[1] do local c=sub(p[1],i,i) local n=tonum(c) if c=="/" then elseif n then local d=tonum(sub(p[1],i,i+1)) if d and n==1 and sub(p[1],i+1,i+1)~="/" and d>9 then n=d i+=1 end for j=1,n do b[q]=0 q+=1 end else local o=ord(c) b[q]=o>96 and o-64 or o-64 q+=1 end i+=1 end
 local function rk2(s) local r=cp() for j=1,#s do local o=ord(s,j) r[o==63 and 0 or o-64]+=1 end return r end
 rk={rk2(R[1]),rk2(R[2])} bag={} local u=cp(dist) for q=0,224 do local t=b[q] if(t>0)u[t>26 and 0 or t]-=1 end
 for r in all(rk) do for i=0,26 do u[i]-=r[i] end end for i=0,26 do for j=1,u[i] do add(bag,i) end end
 assert(#bag==tonum(p[3]) and q==225,l.." "..#bag.." "..q) sc={tonum(p[6]),tonum(p[7])} tn,zero,over,hist,new=1,0,nil,{},{} ck={120,120}
end
function nam(m) if(not m.t)return (#m.u>0 and "ex " or "pass")..let(m.u) return (m.d==0 and m.r+1 ..chr(65+m.c) or chr(65+m.r)..m.c+1).." "..let(m.t,1) end
function let(t,pl) local s="" for x in all(t) do s..=x==0 and (pl and "." or "?") or x>26 and chr(x+64) or chr(x+64) end return s end
function pt(m) -- the guesses inside a play's rating: defence and win chance
 if(#bag<1)return 0
 if m.t then for i,t in ipairs(m.t) do w[m.c+i-1]=t end return pat(m.d,m.r,m.c,m.c1) end return pat(0,0,1,0) end
if arg[1] then
local T0=0 function tick() el=sim_free(function() return (sim_cost()-T0)/25.5 end) end
-- K plays, P static weight in rounds (times nb), trim: plays kept after the first round, old: the present index rule
function ch(K,P,trim,old)
 local nb,o,s,l,un=#bag,3-tn,st(),bs(K),cp(rk[3-tn])
 for t in all(bag) do un[t]+=1 end
 local pool=tl(un) lim=ck[tn]/4 local ld=sc[tn]-sc[o]
 for j=1,nb>0 and #pool or 1 do
  local n={}
  if nb>0 then
   rk,bag={rk[1],rk[2]},{} rk[o]=cp(un)
   for i=1,nb do local t=pool[old and (i*4+j*5)%#pool+1 or (i+j)*(nb==7 and 5 or 7)%#pool+1] rk[o][t]-=1 add(bag,t) end
  end
  for m in all(l) do
   m.v=(m.v or nb*P*m[1])+ahead(m,nb<1 and 3 or 1)-ld-sgn(ld)*20 m[1]=m.v/(j+nb*P)
   ins(n,m) if(el>lim)break
  end
  set(s) if(j>1 and #n<#l)break
  l=n while(#l>trim)deli(l)
 end
 return l
end
local V=split(arg[4],"/",false) local C=split(arg[5])
local i=0 for l in all(split(sim_read(arg[1]),"\n",false)) do if #l>40 then i+=1 if i%tonum(arg[2])==tonum(arg[3]) then
 rdpos(l) if #bag<9 then local s="T|"..(i-1).."|"..#bag.."|"..nam(bs(1)[1])
 for v in all(V) do local q=split(v) for c in all(C) do rdpos(l) ck={c,c} srand(i) flip() T0=sim_cost() el=0 local m=ch(q[1],q[2],q[3],q[4]==1)[1] s..="|"..v.."@"..c..";"..nam(m)..";"..(sim_cost()-T0)/25.5 end end printh(s) end
end end end end
