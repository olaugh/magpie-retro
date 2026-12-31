-- the game itself, with no drawing: bag, plays, scores, clocks, endings
COL="ABCDEFGHIJKLMNO"
function chr1(t) return t==0 and "?" or t>127 and string.char(t-32) or string.char(t+64) end
function newcounts() local r={} for l=0,26 do r[l]=0 end return r end
function count(r) local n=0 for l=0,26 do n=n+r[l] end return n end
function value(r) local n=0 for l=1,26 do n=n+r[l]*VAL[l] end return n end
function letters(r,vowels)
 local s,t="","" for l=1,26 do local x=string.rep(string.char(64+l),r[l]) if vowels and (l==1 or l==5 or l==9 or l==15 or l==21) then t=t..x else s=s..x end end
 return t..s..string.rep("?",r[0]) end
function newgame(minutes,rng)
 local g={B={},R={newcounts(),newcounts()},bag={},score={0,0},turn=1,hist={},zero=0,clock={minutes*60,minutes*60},start=minutes*60,timed=minutes>0,rng=rng}
 for i=0,224 do g.B[i]=0 end
 for l=0,26 do for i=1,DIST[l] do g.bag[#g.bag+1]=l end end
 for i=#g.bag,2,-1 do local j=rng(i) g.bag[i],g.bag[j]=g.bag[j],g.bag[i] end
 return g end
-- one tile each, nearest the front of the alphabet starts, a blank before all; both go back
function drawfirst(g) local a,b
 repeat a=g.bag[g.rng(#g.bag)] b=g.bag[g.rng(#g.bag)] until a~=b
 g.drew={a,b} g.turn=a<b and 1 or 2 g.first=g.turn
 return g.turn end
function refill(g,p) local r=g.R[p] local n=count(r) while n<7 and #g.bag>0 do local l=g.bag[#g.bag] g.bag[#g.bag]=nil r[l]=r[l]+1 n=n+1 end end
-- N: new tiles by square. Returns a play, or nil and why not
function makeplay(g,N)
 local B=g.B local q={} for sq=0,224 do if N[sq] then q[#q+1]=sq end end
 if #q==0 then return nil,"" end
 local r0,c0,r1,c1=q[1]//15,q[1]%15,q[#q]//15,q[#q]%15
 local d
 if #q==1 then
  local lr=(c0>0 and B[q[1]-1]~=0) or (c0<14 and B[q[1]+1]~=0)
  local ud=(r0>0 and B[q[1]-15]~=0) or (r0<14 and B[q[1]+15]~=0)
  d=(ud and not lr) and 1 or 0
 elseif r0==r1 then d=0 elseif c0==c1 then d=1 else return nil,"TILES MUST BE IN ONE LINE" end
 for i=1,#q do if (d==0 and q[i]//15~=r0) or (d==1 and q[i]%15~=c0) then return nil,"TILES MUST BE IN ONE LINE" end end
 local s,o=1,r0*15 if d==1 then s,o=15,c0 end
 local function at(i) return N[o+i*s] or B[o+i*s] end
 local a,z if d==0 then a,z=c0,c1 else a,z=r0,r1 end
 while a>0 and at(a-1)~=0 do a=a-1 end while z<14 and at(z+1)~=0 do z=z+1 end
 local m={r=d==0 and r0 or a,c=d==0 and a or c0,d=d,len=z-a+1,t={},pl=#q}
 local main,mul,crs,touch,wordy=0,1,0,B[112]~=0,{}
 local join=false
 local w={}
 for i=a,z do local sq=o+i*s local t=at(i)
  if t==0 then return nil,"THERE IS A GAP IN THE WORD" end
  w[#w+1]=t&31
  if N[sq] then m.t[i-a]=t
   local v=t<128 and VAL[t] or 0
   main=main+v*LM[sq] mul=mul*WM[sq]
   if sq==112 then join=true end
   local cs,p=d==0 and 15 or 1,d==0 and sq//15 or sq%15
   local x,lo,hi=0,p,p
   while lo>0 and B[sq-(p-lo+1)*cs]~=0 do lo=lo-1 end while hi<14 and B[sq+(hi-p+1)*cs]~=0 do hi=hi+1 end
   if hi>lo then join=true local cw={} for j=lo,hi do local u=j==p and t or B[sq+(j-p)*cs] cw[#cw+1]=u&31 if u<128 then x=x+VAL[u]*(j==p and LM[sq] or 1) end end
    crs=crs+x*WM[sq] wordy[#wordy+1]=cw end
  else m.t[i-a]=0 join=join or B[112]~=0 if t<128 then main=main+VAL[t] end end end
 if not touch and not N[112] then return nil,"THE FIRST WORD MUST COVER THE STAR" end
 if touch and not join then return nil,"THE WORD MUST JOIN THE OTHERS" end
 if m.len<2 then return nil,"A WORD NEEDS TWO LETTERS" end
 m.score=main*mul+crs+(#q==7 and 50 or 0)
 table.insert(wordy,1,w) m.words=wordy
 return m end
function badword(E,m) for i=1,#m.words do local w=m.words[i] if not E.isword(w,#w) then local s="" for j=1,#w do s=s..string.char(64+w[j]) end return s end end end
function coord(m) return m.d==0 and (m.r+1)..sub(COL,m.c+1,m.c+1) or sub(COL,m.c+1,m.c+1)..(m.r+1) end
-- letters already on the board in brackets
function playtext(B,m) local s,open="",false local st=m.d==0 and 1 or 15
 for i=0,m.len-1 do local t=m.t[i] local o=t==0 if o~=open then s=s..(o and "(" or ")") open=o end s=s..chr1(o and B[m.r*15+m.c+i*st] or t) end
 return open and s..")" or s end
local function log(g,h) h.p=h.p or g.turn h.total=g.score[h.p] h.clock=g.clock[h.p] g.hist[#g.hist+1]=h end
local function finish(g)
 g.over=true
 if g.timed then for p=1,2 do if g.clock[p]<0 then local n=(-g.clock[p]+59)//60*10 g.score[p]=g.score[p]-n log(g,{p=p,kind="time",word="TIME",gain=-n}) end end end end
-- plays m for the player on turn
function commit(g,m)
 local p=g.turn local r=g.R[p] local before={} for l=0,26 do before[l]=r[l] end
 local h={kind="play",m=m,rack=before,bag=#g.bag,lead=g.score[p]-g.score[3-p],opp=value(g.R[3-p])}
 if m.pass then h.kind="pass" h.word="PASS" h.gain=0 g.zero=g.zero+1
 elseif m.ex then h.kind="ex" h.gain=0 h.give={} local out={}
  for l=0,26 do h.give[l]=m.give[l] for i=1,m.give[l] do out[#out+1]=l end r[l]=r[l]-m.give[l] end
  h.n=#out refill(g,p)
  for i=1,#out do table.insert(g.bag,g.rng(#g.bag+1),out[i]) end
  g.zero=g.zero+1
 else
  h.at=coord(m) h.word=playtext(g.B,m) h.gain=m.score
  local st=m.d==0 and 1 or 15
  for i=0,m.len-1 do local t=m.t[i] if t~=0 then g.B[m.r*15+m.c+i*st]=t if t>127 then t=0 end r[t]=r[t]-1 end end
  g.score[p]=g.score[p]+m.score g.zero=m.score>0 and 0 or g.zero+1
  refill(g,p) end
 log(g,h)
 if count(r)==0 and #g.bag==0 then
  local o=3-p local v=2*value(g.R[o]) g.score[p]=g.score[p]+v log(g,{p=p,kind="out",word="2x"..letters(g.R[o]),gain=v}) finish(g)
 elseif g.zero>=6 then
  for q=1,2 do local v=value(g.R[q]) g.score[q]=g.score[q]-v log(g,{p=q,kind="out",word=letters(g.R[q]),gain=-v}) end finish(g)
 end
 g.turn=3-p
 return h end
-- the board before history entry n
function boardat(g,n) local B={} for i=0,224 do B[i]=0 end
 for i=1,n-1 do local h=g.hist[i] if h.kind=="play" then local m=h.m local st=m.d==0 and 1 or 15 for j=0,m.len-1 do if m.t[j]~=0 then B[m.r*15+m.c+j*st]=m.t[j] end end end end
 return B end
-- seconds to spend on this turn: an even share of the clock, keeping some for the endgame
function allot(g,p) local c=g.timed and g.clock[p] or NOCLOCK
 local bag=#g.bag
 if bag==0 then return g.timed and min(ENDMAX,c*.4) or NOCLOCK end
 if not g.timed then return NOCLOCK end
 local keep=min(ENDMAX,g.start*.12)
 return max(0,min(TURNMAX,1.4*(c-keep)/((bag+7)/9.5+1))) end
NOCLOCK=30 TURNMAX=120 ENDMAX=90
-- what the computer plays; runs inside a coroutine
-- E.now: seconds; E.sim, E.eg: the 2-ply sim and the endgame solver, either may be missing
function choose(E,g,want)
 local p=g.turn local t0,secs=E.now and E.now() or 0,allot(g,p) E.progress=0 E.how="static"
 local function over() local t=E.now()-t0 E.progress=t/secs return t>=secs end
 local X,V=E.crosses(g.B) local bag,lead=#g.bag,g.score[p]-g.score[3-p]
 local sim=E.sim and bag>0 and secs>=2
 local L=E.search(g.B,X,V,g.R[p],bag,value(g.R[3-p]),lead,sim and max(want or 1,E.sim.max) or want)
 for i=1,#L do L[i].keep=E.kept(L[i]) end
 if sim then L=E.sim.run(g.B,g.R[p],bag,lead,L,g.rng2 or g.rng,over) if E.sim.its>0 then E.how="sim" end
 elseif E.eg and bag==0 and secs>=1 and not L[1].pass then
  local m,v,d,ok=E.eg.solve(g.B,X,V,g.R[p],g.R[3-p],over) E.how=ok and "solved" or "endgame"
  if not m then m={pass=true,eq=L[1].eq,score=0} end
  local j for i=1,#L do local a=L[i] if a.r==m.r and a.c==m.c and a.d==m.d and a.len==m.len and not a.pass and not m.pass then local same=true for k=0,a.len-1 do if a.t[k]~=m.t[k] then same=false end end if same then j=i end end end
  if j then m=table.remove(L,j) else m.eq=E.rate(m) m.keep=E.kept(m) end table.insert(L,1,m) end
 for i=(want or 1)+1,#L do L[i]=nil end
 local m=L[1]
 if m.ex then local k=m.keep m.give={} for l=0,26 do m.give[l]=g.R[p][l]-k[l] end end
 return m,L end
