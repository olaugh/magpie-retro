-- two-ply sims: the reply and the next play, over racks drawn from the unseen tiles
-- every live candidate meets the same draws; each starts from its static rating and moves off it as evidence grows
function make_sim(E)
 local DIST,VAL=DIST,VAL
 local S={slack=3000,pat=1,slackb=8000,tau=6500,sd0=22000,drop=2,gap=16000,max=10,least=6}
 local PG=PAT.peg
 -- put a play on board b with cross sets x,v; returns what changed
 local function place(b,x,v,m)
  local U={} local n=0 local d=m.d local s,e=1,15 if d==1 then s,e=15,1 end
  local q0=m.r*15+m.c local y0=d==0 and m.r or m.c local i0=d==0 and m.c or m.r
  local function recross(q,k) n=n+1 U[n]={q,k,x[k][q],v[k][q]} if k==0 then x[0][q],v[0][q]=E.cross(b,q,15,q//15) else x[1][q],v[1][q]=E.cross(b,q,1,q%15) end end
  for i=0,m.len-1 do if m.t[i]~=0 then b[q0+i*s]=m.t[i] end end
  if i0>0 then recross(q0-s,1-d) end if i0+m.len<15 then recross(q0+m.len*s,1-d) end
  for i=0,m.len-1 do if m.t[i]~=0 then local a,y=q0+i*s,y0
    while y>0 do a=a-e y=y-1 if b[a]==0 then recross(a,d) break end end
    a,y=q0+i*s,y0 while y<14 do a=a+e y=y+1 if b[a]==0 then recross(a,d) break end end end end
  return U end
 local function lift(b,x,v,m,U)
  for i=#U,1,-1 do local u=U[i] x[u[2]][u[1]]=u[3] v[u[2]][u[1]]=u[4] end
  local s=m.d==0 and 1 or 15 for i=0,m.len-1 do if m.t[i]~=0 then b[m.r*15+m.c+i*s]=0 end end end
 -- is play m, best on one candidate's board, just as good on board c?
 local function holds(m,a,c) if m.ex or m.pass then return false end
  local s=m.d==0 and 1 or 15 local q=m.r*15+m.c local i0=m.d==0 and m.c or m.r
  local ab,cb,ax,cx,av,cv=a.B,c.B,a.X[m.d],c.X[m.d],a.V[m.d],c.V[m.d]
  if i0>0 and cb[q-s]~=0 or i0+m.len<15 and cb[q+m.len*s]~=0 then return false end
  for i=0,m.len-1 do if ab[q]~=cb[q] or m.t[i]~=0 and (ax[q]~=cx[q] or av[q]~=cv[q]) then return false end q=q+s end
  return true end
 -- lines that look the same on both boards: nothing there beats the reply already found
 local function alike(a,c) local T={}
  for d=0,1 do local ab,cb,ax,cx,av,cv=a.B,c.B,a.X[d],c.X[d],a.V[d],c.V[d] local s,e=1,15 if d==1 then s,e=15,1 end
   for l=0,14 do local q,ok=l*e,true for i=0,14 do local t=ab[q] if t~=cb[q] or t==0 and (ax[q]~=cx[q] or av[q]~=cv[q]) then ok=false break end q=q+s end T[d*15+l]=ok end end
  return T end
 -- L: plays with eq, kept (counts left). Returns L reordered by what the sim makes of them
 function S.run(B0,rack,bag,margin,L,rnd,over,maxit)
  local C={} S.its=0 S.rolls=0
  for i=1,min(#L,S.max) do local m=L[i] if L[1].eq-m.eq<=S.gap and not m.pass then local c={m=m,s={},n=0,eq=m.eq}
    local b={} for q=0,224 do b[q]=B0[q] end c.B=b
    if not m.ex then local s=m.d==0 and 1 or 15 for j=0,m.len-1 do if m.t[j]~=0 then b[m.r*15+m.c+j*s]=m.t[j] end end end
    c.X,c.V=E.crosses(b) c.pl=m.ex and 0 or m.pl c.left=0 for l=0,26 do c.left=c.left+m.keep[l] end
    c.bag=bag-c.pl if c.bag<0 then c.bag=0 end C[#C+1]=c end end
  if #C<2 then return L end
  local live={} for i=1,#C do live[i]=C[i] end
  local U={} for l=0,26 do local n=DIST[l]-rack[l] for q=0,224 do local t=B0[q] if (t>127 and 0 or t)==l and t~=0 or l==0 and t>127 then n=n-1 end end for i=1,n do U[#U+1]=l end end
  local nopat,noshift=E.nopat,E.noshift E.nopat=true E.noshift=true E.slack=S.slack
  local done=false
  local function roll(c,O,first)          -- one sample for c; O: the reply's rack
   local m,b=c.m,c.B
   local seed=first and c.bag>0 and first.bag>0 and (c.bag==first.bag or c.bag>12 and first.bag>12) and first.reply and holds(first.reply,first,c) and first.reply or nil
   -- my next rack, drawn from the far end of the bag
   local R,rv={},0 for l=0,26 do R[l]=m.keep[l] end
   local k=c.left local j=#U while k<7 and j>7 do local l=U[j] R[l]=R[l]+1 j=j-1 k=k+1 end
   for l=1,26 do rv=rv+R[l]*VAL[l] end
   if seed then c.same=c.same or {} local z=c.same[first] if not z then z=alike(first,c) c.same[first]=z end E.skip=not S.noskip and z or nil end
   E.slack=O[0]>0 and S.slackb or S.slack
   E.seed=seed local o=E.search(b,c.X,c.V,O,c.bag,rv,0)[1] E.seed=nil E.skip=nil E.slack=R[0]>0 and S.slackb or S.slack
   c.reply=o S.rolls=S.rolls+1
   if over() then done=true end
   local opl=(o.ex or o.pass) and 0 or o.pl
   local b2=c.bag-opl if b2<0 then b2=0 end
   local val=(m.score or 0)*1000-o.eq if opl>0 and c.bag>0 then val=val+(PG[c.bag-opl+7] or 0) end
   local lead=margin+(m.score or 0)-(o.score or 0)
   if c.bag==0 and opl==7 then return val+E.pat.utilat(0,lead-2*rv) end
   local Un if opl>0 then Un=place(b,c.X,c.V,o) end
   local ov=0 if b2==0 then for l=1,26 do ov=ov+O[l]*VAL[l] end if opl>0 then for i=0,o.len-1 do local t=o.t[i] if t<128 then ov=ov-VAL[t] end end end end
   local full=S.pat>0 and b2>0 if full then E.nopat=nopat E.noshift=noshift end
   local z=E.search(b,c.X,c.V,R,b2,ov,lead)[1] S.rolls=S.rolls+1 E.nopat=true E.noshift=true
   if Un then lift(b,c.X,c.V,o,Un) end
   if over() then done=true end
   local zpl=(z.ex or z.pass) and 0 or z.pl local b3=b2-zpl if b3<0 then b3=0 end
   return val+z.eq+(full and 0 or E.pat.utilat(b3,lead+(z.score or 0))) end
  -- mean and variance of c's lead over a, from the static ratings and the samples they share
  local function post(c,a) local n=c.n<a.n and c.n or a.n local d0=c.eq-a.eq if n==0 then return d0,S.tau*S.tau end
   local s,q=0,0 for i=1,n do local d=c.s[i]-a.s[i] s=s+d q=q+d*d end
   local mean=s/n local va=(q-n*mean*mean+4*S.sd0*S.sd0)/(n+3)/n local t=S.tau*S.tau
   return (d0*va+mean*t)/(va+t),va*t/(va+t) end
  S.post=post
  local lead=C[1] local it=0
  while not done and #live>1 and it<(maxit or 1e9) do it=it+1
   for i=#U,2,-1 do local j=rnd(i) U[i],U[j]=U[j],U[i] end
   local O={} for l=0,26 do O[l]=0 end for i=1,min(7,#U) do O[U[i]]=O[U[i]]+1 end
   -- the leader last played first, so a cut-off round still pairs with it
   local prev for i=1,#live do local c=live[i] local x=roll(c,O,prev) if c.reply then prev=c end
    c.n=c.n+1 c.s[c.n]=x if done then break end end
   local best=-1e18 for i=1,#C do local c=C[i] c.d,c.va=post(c,C[1]) if c==C[1] then c.d=0 end end
   for i=1,#live do local c=live[i] if c.d>best then best=c.d lead=c end end
   if it>=S.least and it%2==0 and not done then local keep={lead}
    for i=1,#live do local c=live[i] if c~=lead then local d,va=post(c,lead) if d>-S.drop*va^.5 then keep[#keep+1]=c end end end
    live=keep end
   S.its=it end
  E.nopat=nopat E.noshift=noshift E.slack=0
  S.live=#live S.C=C S.lead=lead
  for i=1,#C do C[i].m.sim=C[i].d end
  -- ratings as the sim leaves them, the choice first
  local e0=C[1].eq for i=1,#C do C[i].m.eq=math.floor(e0+C[i].d+.5) end
  for i=2,#L do local x=L[i] local j=i while j>1 and x~=L[j-1] and L[j-1]~=lead.m and (x==lead.m or L[j-1].eq<x.eq) do L[j]=L[j-1] j=j-1 end L[j]=x end
  return L end
 return S
end
