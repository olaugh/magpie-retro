-- gen.lua <pos> <parts> <part> <plays> <samples>: the cartridge's own search on real positions; for every play and sampled hidden tiles, what each reply is worth and what it costs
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
local i=0 for l in all(split(sim_read(arg[1]),"\n",false)) do if #l>200 or #l>40 then i+=1 if i%tonum(arg[2])==tonum(arg[3]) then
 rdpos(l) flip() local c0=sim_cost() local L=bs(tonum(arg[4])) local cs=sim_cost()-c0 local s="P|"..(i-1).."|"..#bag.."|"..cs for m in all(L) do s..="|"..nam(m)..";"..m[1]..";"..(m.sc or 0)..";"..pt(m) end printh(s)
 local S0=st()
 for j=1,tonum(arg[5]) do
  local pool={unpack(bag)} for t in all(tl(rk[2])) do add(pool,t) end
  srand(i*64+j) local o=cp() for k=1,#tl(rk[2]) do o[del(pool,rnd(pool))]+=1 end
  local s="S|"..j
  for m in all(L) do
   b,rk,sc,bag,hist=cp(S0[1],224),{cp(S0[2][1]),cp(o)},{unpack(S0[3])},{unpack(pool)},{} srand(i*64+j+.5) flip()
   local c0=sim_cost() commit(m) local a=over and {0} or bs(1)[1] local e1,s1=a[1],a.sc or 0 local c1=sim_cost() local p1=over and 0 or pt(a) local c2,e2=0,0 local x0=sim_cost()
   if(not over)commit(a) if(not over)e2=bs(1)[1][1] c2=sim_cost()-x0
   s..="|"..(sc[1]-sc[2])-(S0[3][1]-S0[3][2])..";"..e1..";"..s1..";"..p1..";"..e2..";"..(over and 1 or 0)..";"..c1-c0..";"..c2
   set(S0)
  end printh(s) end
end end end end
