-- MAGPIE's static move search: score, shifted leave, pre-endgame table, PAT.
-- K word graph; M letters below each node, SU letters anywhere below; LV leaves by rank
VAL={[0]=0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10}
local VAL=VAL
LAY={"=  '   =   '  ="," -   \"   \"   - ","  -   ' '   -  ","'  -   '   -  '","    -     -    "," \"   \"   \"   \" ","  '   ' '   '  ","=  '   -   '  ="}
LM,WM={},{}
for r=0,14 do local s=LAY[(r<8 and r or 14-r)+1] for c=0,14 do local ch=string.sub(s,c+1,c+1)
 LM[r*15+c]=(ch=="'" and 2) or (ch=='"' and 3) or 1
 WM[r*15+c]=(ch=="-" and 2) or (ch=="=" and 3) or 1 end end
DIST={[0]=2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}
function make_engine(K,LV,M,SU,RTC,RTS,UT)
 local DIST=DIST
 -- RI[k][l]: what a (k+1)th tile l adds to a leave's rank
 local RI={} do local st=1 for k=0,7 do RI[k]={} local tot=0
  for l=0,26 do local c=1 for i=1,k+1 do c=c*(l+i-1)//i end RI[k][l]=c end
  local n=1 for i=1,k do n=n*(26+i)//i end for l=0,26 do RI[k][l]=RI[k][l]+n end end end
 local LM,WM=LM,WM
 local groot=K[1]&0x3fffff
 local TRIV=0x7ffffff
 local E={}
 local function step(node,l)
  if node==0 then return 0,false end
  while true do local nd=K[node]
   if (nd>>24)==l then return nd&0x3fffff,(nd&0x800000)~=0 end
   if (nd&0x400000)~=0 then return 0,false end
   node=node+1 end
 end
 -- cross set of empty square sq, perpendicular step d, coordinate p along it
 function E.cross(B,sq,d,p)
  local up=p>0 and B[sq-d]~=0
  local dn=p<14 and B[sq+d]~=0
  if not up and not dn then return TRIV,-1 end
  local s=0
  if dn then
   local q,e=p+1,sq+d
   while q<14 and B[e+d]~=0 do q=q+1 e=e+d end
   local n=groot
   local x=e
   while x>sq do local b=B[x] s=s+VAL[b&31&(b>127 and 0 or 31)] n=step(n,b&31) x=x-d end
   local m=0
   if up then
    local y,q=sq-d,p-1
    while true do local b=B[y] if b<128 then s=s+VAL[b] end if q==0 or B[y-d]==0 then break end q=q-1 y=y-d end
    if n~=0 then local i=n while true do local nd=K[i] local t=nd>>24
     if t>0 then local a=nd&0x3fffff local ok=false x=sq-d
      while true do a,ok=step(a,B[x]&31) if x==y or a==0 and x~=y then if x~=y then ok=false end break end x=x-d end
      if ok then m=m|(1<<t) end end
     if (nd&0x400000)~=0 then break end i=i+1 end end
   elseif n~=0 then local i=n while true do local nd=K[i]
     if (nd&0x800000)~=0 then m=m|(1<<(nd>>24)) end
     if (nd&0x400000)~=0 then break end i=i+1 end end
   return m,s
  end
  local n,x,q=groot,sq-d,p-1
  while true do local b=B[x] if b<128 then s=s+VAL[b] end n=step(n,b&31) if q==0 or B[x-d]==0 then break end q=q-1 x=x-d end
  n=step(n,0)
  local m=0
  if n~=0 then while true do local nd=K[n]
   if (nd&0x800000)~=0 then m=m|(1<<(nd>>24)) end
   if (nd&0x400000)~=0 then break end n=n+1 end end
  return m,s
 end
 -- B: board 0..224 (0 empty, 1..26, blank +128). XS[dir],XV[dir]: cross sets/scores
 function E.crosses(B)
  local X,V={[0]={},{}},{[0]={},{}}
  for r=0,14 do E.tick() for c=0,14 do local sq=r*15+c if B[sq]==0 then
   X[0][sq],V[0][sq]=E.cross(B,sq,15,r) X[1][sq],V[1][sq]=E.cross(B,sq,1,c) end end end
  return X,V
 end
 local P=make_pat(K,M,RTC,RTS,UT,E.cross)
 E.pat=P
 -- margin: mover's lead; want: how many plays to list. Returns them best first
 function E.search(B,X,V,rack,bag,opp,margin,want)
  want=want or 1
  local usepat=bag>0 and not E.nopat
  local R,n,rm={},0,0
  local ST,types,tot={},{},1
  for l=0,26 do R[l]=rack[l] n=n+R[l] ST[l]=0
   if R[l]>0 then types[#types+1]=l ST[l]=tot tot=tot*(R[l]+1) rm=rm|(1<<l) end end
  local rm0=rm&~1 if R[0]>0 then rm=TRIV end
  local LT,BL={},{} for i=0,23 do BL[i]=-1e9 end
  local empty=true
  for i=0,224 do if B[i]~=0 then empty=false break end end
  if usepat then P.load(B,X,V,R,margin,bag) end
  local xbe,xi,xk=-2e9,0,0       -- best exchange
  local PW                       -- pool shift weights
  if n==7 and bag>=7 and not E.noshift then PW={} local U,un={},0
   for l=0,26 do U[l]=DIST[l]-R[l] end for i=0,224 do local t=B[i] if t~=0 then if t>127 then t=0 end U[t]=U[t]-1 end end
   for l=0,26 do un=un+U[l] end
   local den=100000*un
   for l=0,26 do local x=(U[l]*100-DIST[l]*un)*20132659200
    PW[l]=x>=0 and (x+den//2)//den or -((den//2-x)//den) end end
  local PG,OP=E.nopeg and {} or PAT.peg,PAT.opening
  local a,rb,ra,nb={},{[0]=0},{},0
  local nl=0 local XT={}
  local function fill(i,idx,k,val)
   if i>#types then local v
     nl=nl+1 if nl&7==0 then E.tick() end
     if bag>0 then
      v=k>0 and k<7 and LV[rb[k]] or 0
      if PW and k<6 then
       ra[k]=0 for j=k-1,0,-1 do ra[j]=ra[j+1]+RI[j+1][a[j]] end
       local s,t0=0,0
       for p=0,k do local t1=p<k and a[p]-1 or 26 local b,rp=rb[p]+ra[p],RI[p]
        for t=t0,t1 do s=s+PW[t]*LV[b+rp[t]] end t0=t1+1 end
       s=s*(7-k) v=v+(s>=0 and (s+8388608)//16777216 or -((8388608-s)//16777216))
      end
      XT[idx]=v
      if k<n then
       if bag>=7 and (v>xbe or v==xbe and k>xk) then xbe,xi,xk=v,idx,k end
       v=v+(PG[bag-n+k+7] or 0) if empty and usepat then v=v+OP[n-k] end end
     elseif k==0 then v=2000*opp else v=-2000*val-10000 end
     LT[idx]=v for b=nb,2 do if v>BL[b*8+k] then BL[b*8+k]=v end end return end
   local l=types[i]
   fill(i+1,idx,k,val)
   for c=1,R[l] do if l==0 then nb=c end a[k+c-1]=l rb[k+c]=rb[k+c-1]+RI[k+c-1][l] fill(i+1,idx+c*ST[l],k+c,val+c*VAL[l]) end
   if l==0 then nb=0 end
  end
  fill(1,0,0,0)
  local rackval=0 for l=1,26 do rackval=rackval+R[l]*VAL[l] end
  local ts={} for l=26,0,-1 do for c=1,R[l] do ts[#ts+1]=VAL[l] end end
  for i=2,#ts do local x,j=ts[i],i while j>1 and ts[j-1]<x do ts[j]=ts[j-1] j=j-1 end ts[j]=x end
  -- plays so far, best first; be: equity to beat, bl: the same less what the line can still gain
  local TOP={}
  local pen0=usepat and P.pre+P.util(0,0) or 0
  local slack,skip=E.slack or 0,E.skip
  local be,bl,gain=-2e9,-2e9,-slack
  if bag>=7 then be=xbe+pen0 TOP[1]={eq=be,score=0,ex=true,idx=xi} if want>1 then be=-2e9 end bl=be end
  if E.seed and E.seed.eq>be then be=E.seed.eq bl=be+slack TOP[1]=E.seed end
  local W={}           -- strip being built, by column
  local LINEB=0         -- most PAT can be on this line
  local L,XS,XV,lm,wm={},{},{},{},{}
  local row,dir,anc,lastanc=0,0,0,-1
  local function before(m,eq,sc,r,c,pl,len,c0)    -- the new play goes before m
   if eq~=m.eq then return eq>m.eq end
   if m.ex then return true end
   if sc~=m.score then return sc>m.score end
   if r~=m.r then return r<m.r end
   if c~=m.c then return c<m.c end
   if dir~=m.d then return dir<m.d end
   if pl~=m.pl then return pl<m.pl end
   if len~=m.len then return len<m.len end
   for i=0,len-1 do local a,b=W[c0+i],m.t[i] if a~=b then return a<b end end
   return nil end
  local function rec(c0,c1,sc,idx,pl)
   local eq=sc*1000+LT[idx]
   if usepat then eq=eq+P.util(pl,sc) if eq+LINEB<be then return end
    eq=eq+P.term(dir,row,c0,c1,W,be-eq)
   elseif empty then for i=c0,c0+pl-1 do local t=W[i]&31
     if t==1 or t==5 or t==9 or t==15 or t==21 then eq=eq-700*(LM[90+i]-1)-700*(WM[90+i]-1) end end end
   if eq<be then return end
   local r,c=row,c0 if dir==1 then r,c=c0,row end
   local len=c1-c0+1
   local i=#TOP
   if i>=want then local b=before(TOP[i],eq,sc,r,c,pl,len,c0) if not b then return end end
   while i>0 do local b=before(TOP[i],eq,sc,r,c,pl,len,c0) if b==nil then return end if not b then break end i=i-1 end
   local t={} for j=0,len-1 do t[j]=W[c0+j] end
   for j=#TOP,i+1,-1 do TOP[j+1]=TOP[j] end
   TOP[i+1]={eq=eq,score=sc,r=r,c=c,d=dir,pl=pl,len=len,t=t}
   TOP[want+1]=nil
   if #TOP>=want then be=TOP[want].eq bl=be-gain end
  end
  local left,right
  local tk=0
  local PW,PA,PC,PN={},{},{},{}  -- by column*8+j: word mult, main points, cross points of the next j tiles
  local SK={}                    -- by tiles played: best board points at this anchor
  local pline=-1
  local function prep()
   if pline==dir*15+row then return end
   pline=dir*15+row
   for c=14,1,-1 do if L[c]==0 then
    local w,pts,cr,j,d=1,0,0,0,c
    local e1,e2={},{}
    while d<15 do
     local b=L[d]
     if b~=0 then if b<128 then pts=pts+VAL[b] end
     else if j==n or (XS[d]&rm)==0 then break end
      j=j+1 w=w*wm[d]
      local e=lm[d] local i=j while i>1 and e1[i-1]<e do e1[i]=e1[i-1] i=i-1 end e1[i]=e
      e=0 if XV[d]>=0 then cr=cr+XV[d]*wm[d] e=lm[d]*wm[d] end
      i=j while i>1 and e2[i-1]<e do e2[i]=e2[i-1] i=i-1 end e2[i]=e end
     if d==14 or L[d+1]==0 then local m,x=pts,cr for i=1,j do m=m+e1[i]*ts[i] x=x+e2[i]*ts[i] end
      local z=c*8+j PW[z],PA[z],PC[z]=w,m,x end
     d=d+1
    end
    PN[c]=j
   end end
  end
  -- nm: mask of natural letters left; r0: blanks left; rem: tiles left
  function right(c,node,main,mul,crs,idx,pl,c0,u,nm,r0)
   tk=tk-1 if tk<0 then tk=60 E.tick() end
   local b=L[c]
   if b~=0 then
    local l=b&31
    if ((M[node]>>l)&1)==0 then return end
    local nd=K[node]
    while (nd>>24)~=l do node=node+1 nd=K[node] end
    W[c]=0
    if b<128 then main=main+VAL[l] end
    if (nd&0x800000)~=0 and pl>0 and (pl>1 or u) and (c==14 or L[c+1]==0) then rec(c0,c,main*mul+crs+(pl==7 and 50 or 0),idx,pl) end
    node=nd&0x3fffff
    if node~=0 and c<14 and (pl<n or L[c+1]~=0) then return right(c+1,node,main,mul,crs,idx,pl,c0,u,nm,r0) end
    return
   end
   local endhere=c==14 or L[c+1]==0
   local rem=n-pl
   local x=XS[c] if r0==0 then x=x&nm end
   x=x&M[node]
   if x==0 then return end
   if rem>1 then
    local ok=false
    local z=c*8 local lb=r0*8+rem
    local j1=PN[c] if j1>=rem then j1=rem if nm&~SU[node]~=0 then j1=rem-1 end end
    for j=j1,1,-1 do
     if ((main+PA[z+j])*mul*PW[z+j]+crs+PC[z+j]+(pl+j==7 and 50 or 0))*1000+BL[lb-j]>=bl then ok=true break end
    end
    if not ok then return end
   end
   local m,w=lm[c],wm[c]
   local xv=XV[c]
   mul=mul*w
   local v0=0
   if xv>=0 then crs=crs+xv*w v0=w else u=true end
   pl=pl+1
   local bonus=pl==7 and 50 or 0
   local canacc=endhere and (pl>1 or u)
   local cango=c<14 and (rem>1 or not endhere)
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 then
     local acc=canacc and (nd&0x800000)~=0
     local nx=cango and nd&0x3fffff or 0
     local k=R[t]
     if k>0 then
      W[c]=t
      local v=VAL[t]*m
      local id=idx-ST[t]
      if acc then rec(c0,c,(main+v)*mul+crs+v*v0+bonus,id,pl) end
      if nx~=0 then R[t]=k-1 right(c+1,nx,main+v,mul,crs+v*v0,id,pl,c0,u,k==1 and nm~(1<<t) or nm,r0) R[t]=k end
     end
     if r0>0 then
      W[c]=t+128
      local id=idx-ST[0]
      if acc then rec(c0,c,main*mul+crs+bonus,id,pl) end
      if nx~=0 then right(c+1,nx,main,mul,crs,id,pl,c0,u,nm,r0-1) end
     end
     x=x&~(1<<t)
     if x==0 then return end
    end
    node=node+1 end
  end
  function left(c,node,main,mul,crs,idx,pl,u,nm,r0)
   tk=tk-1 if tk<0 then tk=60 E.tick() end
   local b=L[c]
   local endhere=c==0 or L[c-1]==0
   if b~=0 then
    local l=b&31
    if ((M[node]>>l)&1)==0 then return end
    local nd=K[node]
    while (nd>>24)~=l do node=node+1 nd=K[node] end
    W[c]=0
    if b<128 then main=main+VAL[l] end
    if (nd&0x800000)~=0 and endhere and (anc==14 or L[anc+1]==0) and pl>0 and (pl>1 or u) then rec(c,anc,main*mul+crs+(pl==7 and 50 or 0),idx,pl) end
    node=nd&0x3fffff
    if node~=0 then
     if c>0 and c-1~=lastanc and (pl<n or not endhere) then left(c-1,node,main,mul,crs,idx,pl,u,nm,r0) end
     if endhere and anc<14 and (pl<n or L[anc+1]~=0) then local z=K[node] if (z>>24)==0 then right(anc+1,z&0x3fffff,main,mul,crs,idx,pl,c,u,nm,r0) end end
    end
    return
   end
   local x=XS[c]&M[node] if r0==0 then x=x&nm end
   x=x&0x7fffffe
   if x==0 then return end
   local rem=n-pl
   if rem>1 then
    local ok=false
    local lb=r0*8+n local c8=c*8
    for k=nm&~SU[node]~=0 and n-1 or n,pl+1,-1 do if SK[c8+k]+BL[lb-k]>=bl then ok=true break end end
    if not ok then return end
   end
   local m,w=lm[c],wm[c]
   local xv=XV[c]
   mul=mul*w
   local v0=0
   if xv>=0 then crs=crs+xv*w v0=w else u=true end
   pl=pl+1
   local bonus=pl==7 and 50 or 0
   local canacc=endhere and (anc==14 or L[anc+1]==0) and (pl>1 or u)
   local goleft=c>0 and c-1~=lastanc and (rem>1 or not endhere)
   local gosep=endhere and anc<14 and (rem>1 or L[anc+1]~=0)
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 then
     local acc=canacc and (nd&0x800000)~=0
     local nx=nd&0x3fffff
     local sep=0
     if nx~=0 and gosep then local z=K[nx] if (z>>24)==0 then sep=z&0x3fffff end end
     local gl=goleft and nx~=0
     local k=R[t]
     if k>0 then
      W[c]=t
      local v=VAL[t]*m
      local id=idx-ST[t]
      if acc then rec(c,anc,(main+v)*mul+crs+v*v0+bonus,id,pl) end
      if gl or sep~=0 then
       R[t]=k-1
       local nm2=k==1 and nm~(1<<t) or nm
       if gl then left(c-1,nx,main+v,mul,crs+v*v0,id,pl,u,nm2,r0) end
       if sep~=0 then right(anc+1,sep,main+v,mul,crs+v*v0,id,pl,c,u,nm2,r0) end
       R[t]=k end
     end
     if r0>0 then
      W[c]=t+128
      local id=idx-ST[0]
      if acc then rec(c,anc,main*mul+crs+bonus,id,pl) end
      if gl then left(c-1,nx,main,mul,crs,id,pl,u,nm,r0-1) end
      if sep~=0 then right(anc+1,sep,main,mul,crs,id,pl,c,u,nm,r0-1) end
     end
     x=x&~(1<<t)
     if x==0 then return end
    end
    node=node+1 end
  end
  -- upper bound for one anchor over every span reachable from it
  local em={}
  local mxs=0
  local function bound(a)
   local best=-2e9 for k=0,a*8+7 do SK[k]=-2e9 end
   local lpts,lw,lc,lk=0,1,0,0   -- left part: board points, word mult, cross points, tiles
   local lsq={}
   local c=a
   while true do
    if c<0 or c==lastanc then break end
    if L[c]~=0 then if L[c]<128 then lpts=lpts+VAL[L[c]] end
    else
     if lk==n or (XS[c]&rm)==0 then break end
     lk=lk+1 lsq[lk]=c lw=lw*wm[c] if XV[c]>=0 then lc=lc+XV[c]*wm[c] end
    end
    if c==0 or L[c-1]==0 then
     local pts,w,cr,k=lpts,lw,lc,lk
     local d=a
     while true do
      if d==14 or L[d+1]==0 then if k>0 then
       -- pair the largest multipliers with the largest tiles
       local s=pts*w+cr
       for i=1,k do local q=lsq[i] local e=lm[q]*w if XV[q]>=0 then e=e+lm[q]*wm[q] end
        local j=i while j>1 and em[j-1]<e do em[j]=em[j-1] j=j-1 end em[j]=e end
       for i=1,k do s=s+em[i]*ts[i] end
       if k==7 then s=s+50 end
       s=s*1000 local z=c*8+k if s>SK[z] then SK[z]=s end if s>mxs then mxs=s end s=s+BL[R[0]*8+n-k]
       if s>best then best=s end
      end end
      d=d+1 if d>14 then break end
      local b=L[d]
      if b~=0 then if b<128 then pts=pts+VAL[b] end
      else if k==n or (XS[d]&rm)==0 then break end
       k=k+1 lsq[k]=d w=w*wm[d] if XV[d]>=0 then cr=cr+XV[d]*wm[d] end end
     end
    end
    c=c-1
   end
   return best,mxs
  end
  local A={}
  local function setline(dr,rw)
   dir,row=dr,rw
   local o,s=rw*15,1 if dr==1 then o,s=rw,15 end
   local xs,xv=X[dr],V[dr]
   for i=0,14 do local q=o+i*s local b=B[q] L[i]=b lm[i]=LM[q] wm[i]=WM[q] if b==0 then XS[i]=xs[q] XV[i]=xv[q] end end
  end
  for dr=0,empty and 0 or 1 do for rw=0,14 do
   local any=empty and rw==7
   local o,s=rw*15,1 if dr==1 then o,s=rw,15 end
   if not any and not empty then local xv=V[dr] for i=0,14 do local q=o+i*s if B[q]~=0 or xv[q]>=0 then any=true break end end end
   if any and not (skip and skip[dr*15+rw]) then setline(dr,rw)
    lastanc=-1
    for i=0,14 do
     local isa
     if empty then isa=i==7
     elseif L[i]==0 then isa=XV[i]>=0 or ((i==14 or L[i+1]==0) and i>0 and L[i-1]~=0) or (i<14 and L[i+1]~=0)
     end
     if isa then
      E.tick() local z=bound(i)
      if z>-1e9 then if usepat then z=z+P.bound[dr][rw] end A[#A+1]={z,dr,rw,i,lastanc} end
      lastanc=i end
    end end end end
  local um=0
  if usepat then um=-1e9 for pl=1,n do local u=P.utilmax(pl,mxs//1000) if u>um then um=u end
   for b=0,16,8 do BL[b+n-pl]=BL[b+n-pl]+u end end end
  for i=2,#A do local x=A[i] local j=i while j>1 and A[j-1][1]<x[1] do A[j]=A[j-1] j=j-1 end A[j]=x end
  local done=0
  E.anchors=#A
  for i=1,#A do local a=A[i]
   if a[1]+um<be+slack then break end
   E.done=i-1
   setline(a[2],a[3]) anc,lastanc=a[4],a[5] prep()
   if usepat then LINEB=P.bound[dir][row] gain=LINEB end bl=be-gain
   if bound(anc)>=bl then done=done+1
    for z=8,anc*8+7 do local v=SK[z-8] if v>SK[z] then SK[z]=v end end
    left(anc,groot,0,1,0,tot-1,0,dir==0,rm0,R[0]) end
  end
  E.done=#A E.worked=done
  -- equity of any play of this rack, in the order of the list
  function E.rate(m)
   if m.pass then return (XT[tot-1] or -2000*rackval-10000)+pen0 end
   if m.ex then return XT[m.idx]+pen0 end
   local id=tot-1 dir=m.d row=m.d==0 and m.r or m.c local c0=m.d==0 and m.c or m.r
   for i=0,m.len-1 do local t=m.t[i] W[c0+i]=t if t~=0 then id=id-ST[t>127 and 0 or t] end end
   local eq=m.score*1000+LT[id]
   if usepat then eq=eq+P.util(m.pl,m.score)+P.term(dir,row,c0,c0+m.len-1,W,-2e9) end
   return eq end
  function E.rateex(give) local id=0 for i=1,#types do local l=types[i] id=id+(R[l]-give[l])*ST[l] end return XT[id]+pen0 end
  -- tiles kept, as counts, for a list entry
  function E.kept(m) local k={} for l=0,26 do k[l]=0 end
   if m.ex then local x=m.idx for i=#types,1,-1 do local l=types[i] k[l]=x//ST[l] x=x%ST[l] end return k end
   for l=0,26 do k[l]=R[l] end if not m.pass then for i=0,m.len-1 do local t=m.t[i] if t~=0 then if t>127 then t=0 end k[t]=k[t]-1 end end end return k end
  if #TOP==0 then TOP[1]={eq=0,score=0,pass=true} end
  return TOP
 end
 function E.tick() end
 -- letters 1..26 in t[1..n]
 function E.isword(t,n)
  local nd,ok=groot,false
  for i=n,1,-1 do nd,ok=step(nd,t[i]&31) if nd==0 and i>1 then return false end end
  return ok end
 return E
end
