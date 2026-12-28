-- whole games through rules.lua, checking them as they go: games.lua <seed> <games>
dofile((arg[0]:match("^(.*/)") or "./").."lib.lua") sub=string.sub inc"rules.lua"
local E=newengine() math.randomseed(tonumber(arg[1])) local turns,ex,worst,late=0,0,0,0
E.tick=function() local s=stat(1) if s>worst then worst=s end if s>.8 then flip() end end E.pat.tick=E.tick
local think,long,sum,phony,ov=0,0,0,0,0
for n=1,tonumber(arg[2]) do local g=newgame(25,math.random) drawfirst(g) refill(g,1) refill(g,2) flip()
 while not g.over do
  local w=sim_wall() local m=choose(E,g) flip() w=sim_wall()-w think=think+w if w>long then long=w end turns=turns+1
  if m.ex then ex=ex+1 elseif not m.pass then
   local N={} local st=m.d==0 and 1 or 15 for i=0,m.len-1 do if m.t[i]~=0 then N[m.r*15+m.c+i*st]=m.t[i] end end
   local k,why=makeplay(g,N) assert(k,why) assert(k.score==m.score and k.pl==m.pl,"score "..k.score.." "..m.score) assert(not badword(E,k),badword(E,k))
   assert(mv(k)==mv(m) or m.pl==1,mv(k).." "..mv(m)) end
  local top=E.rate(m) assert(top==m.eq or m.pass,"rate "..top.." "..m.eq.." "..mv(m))
  commit(g,m)
  local c=#g.bag+count(g.R[1])+count(g.R[2]) for i=0,224 do if g.B[i]~=0 then c=c+1 end end assert(c==100,"tiles "..c)
 end
 local s={0,0} for i=1,#g.hist do local h=g.hist[i] s[h.p]=s[h.p]+h.gain end assert(s[1]==g.score[1] and s[2]==g.score[2]) sum=sum+s[1]+s[2]
end
print(string.format("seed %s games %s turns %d exchanges %d mean score %.1f; thinking %.2f s a player a game, longest turn %.2f s, most of a frame before a yield %.2f",arg[1],arg[2],turns,ex,sum/arg[2]/2,think/arg[2]/2,long,worst))
