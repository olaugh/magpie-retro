-- bag-empty endgames: negamax over cached plays by line, greedy play-outs at the leaves
-- a play is two integers: A = tiles used (4 bits a kind), count, face value, key (score+2*value, so bigger is better);
-- T = new tiles in order (6 bits each), then the first new tile's place on the line, then the line
-- a player's tiles only leave the rack, so a line's plays are listed once with the starting rack and filtered after
function make_endgame(E,K,M)
 local VAL,LM,WM=VAL,LM,WM
 local groot=K[1]&0x3fffff
 local G=0x8888888
 local B,X,V,XS0,XS1,XV0,XV1
 local ZL,ZB,HM={},0,{}
 local RT,SH,rk,rv,rc={},{},{},{},{}    -- starting racks, shift of each letter, tiles left packed, their value, count
 local C,held={},0
 local S={nodes=0,outs=0,gens=0}
 local function mix(x) x=x*0x5851f42d4c957f2d x=x~(x>>29) x=x*0x14057b7ef767814f return x~(x>>32) end
 local function he(q,xs,xv) if xv<0 then return 0 end local x=(xs*2048+xv)*256+q x=x*0x5851f42d4c957f2d x=x~(x>>31) return x*0x2545f4914f6cdd1d end
 local HT={} for q=0,15*256+255 do HT[q]=mix(q+77777) end   -- place in line (0..14), tile
 -- every play on line l for player p with the whole starting rack
 local function gen(l,p)
  S.gens=S.gens+1
  local d,row=l//15,l%15 local o,s=row*15,1 if d==1 then o,s=row,15 end
  local xsa,xva=X[d],V[d] local L,XS,XV,lm,wm={},{},{},{},{}
  for i=0,14 do local q=o+i*s local b=B[q] L[i]=b lm[i]=LM[q] wm[i]=WM[q] if b==0 then XS[i]=xsa[q] XV[i]=xva[q] end end
  local R,sh,out,OT,W={},SH[p],{},{},{} for i=0,26 do R[i]=RT[p][i] end
  local n=0 for i=0,26 do n=n+R[i] end
  local anc,lastanc=0,-1
  local n1,ll=0,l<<46
  local function rec(c0,c1,sc,use,uv,pl)
   local t,k,f=0,0,nil for i=c0,c1 do local b=W[i] if b~=0 then t=t|((b&31|(b&128)>>2)<<k) k=k+6 f=f or i end end
   n1=n1+1 out[n1]=use|(pl<<28)|(uv<<31)|((sc+2*uv)<<38) OT[n1]=t|(f<<42)|ll end
  local function right(c,node,main,mul,crs,use,uv,pl,c0,u)
   local b=L[c]
   if b~=0 then local t=b&31 if ((M[node]>>t)&1)==0 then return end
    local nd=K[node] while (nd>>24)~=t do node=node+1 nd=K[node] end
    W[c]=0 if b<128 then main=main+VAL[t] end
    if (nd&0x800000)~=0 and pl>0 and (pl>1 or u) and (c==14 or L[c+1]==0) then rec(c0,c,main*mul+crs+(pl==7 and 50 or 0),use,uv,pl) end
    node=nd&0x3fffff if node~=0 and c<14 and (pl<n or L[c+1]~=0) then return right(c+1,node,main,mul,crs,use,uv,pl,c0,u) end
    return end
   local x=XS[c]&M[node] if x==0 then return end
   local m,w=lm[c],wm[c] local xv=XV[c] mul=mul*w local v0=0
   if xv>=0 then crs=crs+xv*w v0=w else u=true end
   pl=pl+1 local bonus=pl==7 and 50 or 0
   local e=c==14 or L[c+1]==0 local canacc=e and (pl>1 or u) local cango=c<14 and (pl<n or not e)
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 then
     local acc=canacc and (nd&0x800000)~=0 local nx=cango and nd&0x3fffff or 0
     if R[t]>0 then W[c]=t local v=VAL[t] local us,vv=use+(1<<sh[t]),uv+v v=v*m
      if acc then rec(c0,c,(main+v)*mul+crs+v*v0+bonus,us,vv,pl) end
      if nx~=0 then R[t]=R[t]-1 right(c+1,nx,main+v,mul,crs+v*v0,us,vv,pl,c0,u) R[t]=R[t]+1 end end
     if R[0]>0 then W[c]=t+128 local us=use+(1<<sh[0])
      if acc then rec(c0,c,main*mul+crs+bonus,us,uv,pl) end
      if nx~=0 then R[0]=R[0]-1 right(c+1,nx,main,mul,crs,us,uv,pl,c0,u) R[0]=R[0]+1 end end
     x=x&~(1<<t) if x==0 then return end end
    node=node+1 end end
  local function left(c,node,main,mul,crs,use,uv,pl,u)
   local b=L[c] local e=c==0 or L[c-1]==0
   if b~=0 then local t=b&31 if ((M[node]>>t)&1)==0 then return end
    local nd=K[node] while (nd>>24)~=t do node=node+1 nd=K[node] end
    W[c]=0 if b<128 then main=main+VAL[t] end
    if (nd&0x800000)~=0 and e and (anc==14 or L[anc+1]==0) and pl>0 and (pl>1 or u) then rec(c,anc,main*mul+crs+(pl==7 and 50 or 0),use,uv,pl) end
    node=nd&0x3fffff
    if node~=0 then
     if c>0 and c-1~=lastanc and (pl<n or not e) then left(c-1,node,main,mul,crs,use,uv,pl,u) end
     if e and anc<14 and (pl<n or L[anc+1]~=0) then local z=K[node] if (z>>24)==0 then right(anc+1,z&0x3fffff,main,mul,crs,use,uv,pl,c,u) end end end
    return end
   local x=XS[c]&M[node]&0x7fffffe if x==0 then return end
   local m,w=lm[c],wm[c] local xv=XV[c] mul=mul*w local v0=0
   if xv>=0 then crs=crs+xv*w v0=w else u=true end
   pl=pl+1 local bonus=pl==7 and 50 or 0
   local canacc=e and (anc==14 or L[anc+1]==0) and (pl>1 or u)
   local goleft=c>0 and c-1~=lastanc and (pl<n or not e)
   local gosep=e and anc<14 and (pl<n or L[anc+1]~=0)
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 then
     if R[t]>0 or R[0]>0 then
      local acc=canacc and (nd&0x800000)~=0 local nx=nd&0x3fffff local sep=0
      if nx~=0 and gosep then local z=K[nx] if (z>>24)==0 then sep=z&0x3fffff end end
      local gl=goleft and nx~=0
      if R[t]>0 then W[c]=t local v=VAL[t] local us,vv=use+(1<<sh[t]),uv+v v=v*m
       if acc then rec(c,anc,(main+v)*mul+crs+v*v0+bonus,us,vv,pl) end
       R[t]=R[t]-1
       if gl then left(c-1,nx,main+v,mul,crs+v*v0,us,vv,pl,u) end
       if sep~=0 then right(anc+1,sep,main+v,mul,crs+v*v0,us,vv,pl,c,u) end
       R[t]=R[t]+1 end
      if R[0]>0 then W[c]=t+128 local us=use+(1<<sh[0])
       if acc then rec(c,anc,main*mul+crs+bonus,us,uv,pl) end
       R[0]=R[0]-1
       if gl then left(c-1,nx,main,mul,crs,us,uv,pl,u) end
       if sep~=0 then right(anc+1,sep,main,mul,crs,us,uv,pl,c,u) end
       R[0]=R[0]+1 end end
     x=x&~(1<<t) if x==0 then return end end
    node=node+1 end end
  for i=0,14 do if L[i]==0 then
   if XV[i]>=0 or (i>0 and L[i-1]~=0) or (i<14 and L[i+1]~=0) then
    E.tick() anc=i left(i,groot,0,1,0,0,0,0,d==0) lastanc=i end end end
  E.tick()
  for i=2,n1 do local x,y=out[i],OT[i] local j=i while j>1 and out[j-1]<x do out[j]=out[j-1] OT[j]=OT[j-1] j=j-1 end out[j]=x OT[j]=y end
  out.t=OT held=held+n1+6
  return out end
 local function list(l,p) if held>S.maxheld or held>25000 and E.mem and E.mem()>S.maxmem then held=0 for q=1,2 do for i=0,29 do C[q][i]={} end end end
  local t=gen(l,p) C[p][l][ZL[l]]=t return t end
 local UQ,UD2,US,UV,un={},{},{},{},0
 local function recross(q,d)          -- d 0: up and down the column, for rows
  local xs,xv=X[d][q],V[d][q] local l,pos,ns,nv
  if d==0 then l,pos=q//15,q%15 ns,nv=E.cross(B,q,15,l) else l,pos=q%15,q//15 ns,nv=E.cross(B,q,1,l) end
  if ns~=xs or nv~=xv then un=un+1 UQ[un]=q UD2[un]=d US[un]=xs UV[un]=xv X[d][q]=ns V[d][q]=nv
   l=l+d*15 ZL[l]=ZL[l]~he(pos,xs,xv)~he(pos,ns,nv) end end
 local function tileon(q,b) local r,c=q//15,q%15
  ZL[r]=ZL[r]~he(c,X[0][q],V[0][q])~HT[c*256+b] ZL[c+15]=ZL[c+15]~he(r,X[1][q],V[1][q])~HT[r*256+b] ZB=ZB~mix(q*256+b) end
 local NQ,nq={},0             -- squares filled so far
 local function make(A,T,p)
  local mark,l=un,T>>46 local d,s,e,q,y0=0,1,15,l*15,l if l>14 then d,s,e,q,y0=1,15,1,l-15,l-15 end
  local i=(T>>42)&15 q=q+i*s local q0,i0,n0=q,i,nq
  local pl=(A>>28)&7
  for k=0,pl*6-6,6 do while B[q]~=0 do q=q+s i=i+1 end local b=(T>>k)&63 if b>31 then b=b+96 end
   tileon(q,b) B[q]=b nq=nq+1 NQ[nq]=q end
  -- ends of the word, then of the runs across it
  while i0>0 do q0=q0-s i0=i0-1 if B[q0]==0 then recross(q0,1-d) break end end
  while i<14 do q=q+s i=i+1 if B[q]==0 then recross(q,1-d) break end end
  for k=n0+1,nq do local a,y=NQ[k],y0 while y>0 do a=a-e y=y-1 if B[a]==0 then recross(a,d) break end end
   a,y=NQ[k],y0 while y<14 do a=a+e y=y+1 if B[a]==0 then recross(a,d) break end end end
  rk[p]=rk[p]-(A&0xfffffff) rv[p]=rv[p]-((A>>31)&127) rc[p]=rc[p]-pl
  return mark end
 local function unmake(A,p,mark)
  local pl=(A>>28)&7 rk[p]=rk[p]+(A&0xfffffff) rv[p]=rv[p]+((A>>31)&127) rc[p]=rc[p]+pl
  while un>mark do local q,d,xs,xv=UQ[un],UD2[un],US[un],UV[un] local l,pos if d==0 then l,pos=q//15,q%15 else l,pos=q%15,q//15 end l=l+d*15
   ZL[l]=ZL[l]~he(pos,X[d][q],V[d][q])~he(pos,xs,xv) X[d][q]=xs V[d][q]=xv un=un-1 end
  for k=1,pl do local q=NQ[nq] nq=nq-1 tileon(q,B[q]) B[q]=0 end end
 -- the play worth most now: score, tiles got rid of, going out
 local BA
 local function greedy(p)
  local a,cn=rk[p]|G,rc[p] local go=(10+2*rv[3-p])<<38 local best,bt=-1,nil
  for l=0,29 do local t=C[p][l][ZL[l]] or list(l,p) for i=1,#t do local A=t[i] if A+go<=best then break end
    if ((a-A)&G)==G then local k=A if (A>>28)&7==cn then k=k+go end if k>best then best=k bt=t.t[i] BA=A end end end end
  return bt and BA,bt end
 local PA,PK,PP={},{},{}
 local stop,full,out
 -- rest of the game by greedy plays, for the player to move
 local function playout(p)
  S.outs=S.outs+1
  local v,sg,n,q,passes=0,1,0,p,0
  while true do E.tick() local A,T=greedy(q)
   if not A then passes=passes+1 if passes==2 then v=v+sg*(rv[3-q]-rv[q]) break end
   else passes=0 v=v+sg*((A>>38)-2*((A>>31)&127))
    if (A>>28)&7==rc[q] then v=v+sg*2*rv[3-q] break end
    n=n+1 PA[n]=A PP[n]=q PK[n]=make(A,T,q) end
   sg=-sg q=3-q end
  for i=n,1,-1 do unmake(PA[i],PP[i],PK[i]) end
  if out() then stop=true end
  return v end
 local TV,TA,TT,ntt={},{},{},0
 local LA,LT,LN={},{},{} for i=0,40 do LA[i]={} LT[i]={} LN[i]={} end
 -- plays of p at this point: arrays by ply, chained by key
 local function gather(p,ply,ta,tt)
  local a,cn=rk[p]|G,rc[p] local go=2*rv[3-p]+10 local La,Lt,Ln=LA[ply],LT[ply],LN[ply]
  local hd,hi,n={},-1,0
  for l=0,29 do local t=C[p][l][ZL[l]] or list(l,p) local tl=t.t for i=1,#t do local A=t[i]
    if ((a-A)&G)==G then local T=tl[i] if T~=tt then
     local x=A>>38 if (A>>28)&7==cn then x=x+go end
     n=n+1 La[n]=A Lt[n]=T Ln[n]=hd[x] or 0 hd[x]=n if x>hi then hi=x end end end end end
  return hd,hi,n end
 -- most the player to move can still gain on the other, looking depth plays ahead
 local function nega(p,depth,ply,al,be,passed)
  if depth==0 then full=false return playout(p) end
  S.nodes=S.nodes+1 if S.nodes&3==0 then E.tick() if out() then stop=true end end
  if stop then return 0 end
  local key=ZB~mix(rk[1]*4+p+(passed and 2 or 0))~mix(rk[2]*4+77)
  local tv,ta,tt=TV[key],TA[key],TT[key]
  if tv then local v,f,d=(tv&0xffff)-32768,(tv>>16)&3,tv>>18
   if d>=depth then if f==0 or f==1 and v>=be or f==2 and v<=al then if d<99 then full=false end return v end end end
  local was=full full=true
  local a0,best,bA,bT=al,-1e9,nil,nil
  local cn=rc[p] local go=2*rv[3-p]
  local function try(A,T,first) local v=(A>>38)-2*((A>>31)&127)
   if (A>>28)&7==cn then v=v+go
   else local s,k=v,make(A,T,p)
    if first then v=s-nega(3-p,depth-1,ply+1,s-be,s-al) else v=s-nega(3-p,depth-1,ply+1,s-al-1,s-al) if v>al and v<be then v=s-nega(3-p,depth-1,ply+1,s-be,s-al) end end
    unmake(A,p,k) end
   if v>best then best=v bA=A bT=T if v>al then al=v end end end
  local first=true
  if ta then try(ta,tt,true) first=false end
  if al<be and not stop then
   local hd,x,n=gather(p,ply,ta,tt) local La,Lt,Ln=LA[ply],LT[ply],LN[ply] local left=S.width or n
   if n>left then full=false end
   while x>=0 and left>0 and al<be and not stop do local i=hd[x] or 0
    while i>0 do try(La[i],Lt[i],first) first=false left=left-1 if al>=be or stop or left==0 then break end i=Ln[i] end x=x-1 end
   if al<be and not stop then
    local v=passed and rv[3-p]-rv[p] or -nega(3-p,depth-1,ply+1,-be,-al,true)
    if v>best then best=v bA=nil bT=nil end end end
  if stop then return 0 end
  local f=best>=be and 1 or best<=a0 and 2 or 0
  if not tv then ntt=ntt+1 if ntt>S.maxtt then TV,TA,TT,ntt={},{},{},1 end end
  TV[key]=(best+32768)|(f<<16)|((full and 99 or depth)<<18) TA[key]=bA TT[key]=bT
  full=was and full
  return best end
 S.maxtt=12000 S.maxheld=80000 S.maxmem=29<<20 S.most=0
 -- a play as the rest of the game knows it
 function S.play(A,T) local l=T>>46 local d,row=l//15,l%15 local s,o=1,row*15 if d==1 then s,o=15,row end
  local i=(T>>42)&15 local c0=i while c0>0 and B[o+(c0-1)*s]~=0 do c0=c0-1 end
  local t,j,pl={},c0,(A>>28)&7
  for k=0,pl*6-6,6 do while B[o+j*s]~=0 do t[j-c0]=0 j=j+1 end local b=(T>>k)&63 t[j-c0]=b>31 and b+96 or b j=j+1 end
  while j<15 and B[o+j*s]~=0 do t[j-c0]=0 j=j+1 end
  return {score=(A>>38)-2*((A>>31)&127),pl=pl,d=d,r=d==0 and row or c0,c=d==0 and c0 or row,len=j-c0,t=t} end
 -- the best play for rack r1 against r2, bag empty. over() says when time is up.
 -- returns the play (nil: pass), the spread it leads to, depth reached, whether that is proved
 function S.solve(b,x,v,r1,r2,over,maxdepth)
  B,X,V,out=b,x,v,over un=0 nq=0 ZB=0 held=0 TV,TA,TT,ntt={},{},{},0 stop=false
  RT={r1,r2} C={{},{}} S.nodes,S.outs,S.gens=0,0,0
  for p=1,2 do SH[p]={} rk[p]=0 rv[p]=0 rc[p]=0 local j=0 for l=0,26 do local n=RT[p][l] if n>0 then SH[p][l]=j rk[p]=rk[p]|(n<<j) j=j+4 rv[p]=rv[p]+n*VAL[l] rc[p]=rc[p]+n end end
   for l=0,29 do C[p][l]={} end end
  for l=0,29 do ZL[l]=0 end
  for q=0,224 do local r,c=q//15,q%15 local t=B[q]
   if t~=0 then ZL[r]=ZL[r]~HT[c*256+t] ZL[c+15]=ZL[c+15]~HT[r*256+t] ZB=ZB~mix(q*256+t)
   else ZL[r]=ZL[r]~he(c,X[0][q],V[0][q]) ZL[c+15]=ZL[c+15]~he(r,X[1][q],V[1][q]) end end
  local gA,gT=greedy(1) if not gA then S.plays=0 return nil,0,0,true end
  local bA,bT,bestv,dep,proved=gA,gT,nil,0,false
  local cn,go=rc[1],2*rv[2]
  local hd,hi,n=gather(1,0) S.plays=n
  local RA,RTT={},{} local k=0
  for y=hi,0,-1 do local i=hd[y] or 0 while i>0 do k=k+1 RA[k]=LA[0][i] RTT[k]=LT[0][i] i=LN[0][i] end end
  k=k+1 RA[k]=0 RTT[k]=0 n=k
  -- a narrow look first, then every play
  local depth,narrow=1,n>S.cut
  while depth<=(maxdepth or 25) do local al,bi=-1e9,1 full=true
   S.width=narrow and S.cut or nil
   for i=1,narrow and S.cut or n do local A,T=RA[i],RTT[i] local v
    if A==0 then v=-nega(2,depth-1,1,-1e9,-al,true)
    else v=(A>>38)-2*((A>>31)&127)
     if (A>>28)&7==cn then v=v+go
     else local s,m=v,make(A,T,1)
      if i==1 then v=s-nega(2,depth-1,1,-1e9,1e9) else v=s-nega(2,depth-1,1,s-al-1,s-al) if v>al and not stop then v=s-nega(2,depth-1,1,-1e9,s-al) end end
      unmake(A,1,m) end end
    if stop then break end
    if v>al then al=v bi=i bA=A bT=T bestv=v end end
   if bi>1 then local A,T=RA[bi],RTT[bi] for j=bi,2,-1 do RA[j]=RA[j-1] RTT[j]=RTT[j-1] end RA[1]=A RTT[1]=T end
   if stop then break end
   dep=depth
   if full and not narrow then proved=true break end
   if narrow and (depth==3 or full) then narrow=false depth=2 TV,TA,TT,ntt={},{},{},0 else depth=depth+1 end end
  S.width=nil if held>S.most then S.most=held end
  local m=bA~=0 and S.play(bA,bT) or nil
  C={{},{}} TV,TA,TT={},{},{}
  return m,bestv or 0,dep,proved end
 S.cut=30
 return S
end
