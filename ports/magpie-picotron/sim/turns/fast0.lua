-- portable MAGPIE static move search. K,LK,LC,LV: 0-based integer arrays
VAL={[0]=0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10}
local VAL=VAL
LAY={"=  '   =   '  ="," -   \"   \"   - ","  -   ' '   -  ","'  -   '   -  '","    -     -    "," \"   \"   \"   \" ","  '   ' '   '  ","=  '   -   '  ="}
LM,WM={},{}
for r=0,14 do local s=LAY[(r<8 and r or 14-r)+1] for c=0,14 do local ch=string.sub(s,c+1,c+1)
 LM[r*15+c]=(ch=="'" and 2) or (ch=='"' and 3) or 1
 WM[r*15+c]=(ch=="-" and 2) or (ch=="=" and 3) or 1 end end
function make_engine(K,LK,LC,LV,M,AM,SU,LN)
 local LM,WM=LM,WM
 local groot,lroot=K[1]&0x3fffff,LK[0]&0x3fffff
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
  for r=0,14 do for c=0,14 do local sq=r*15+c if B[sq]==0 then
   X[0][sq],V[0][sq]=E.cross(B,sq,15,r) X[1][sq],V[1][sq]=E.cross(B,sq,1,c) end end end
  return X,V
 end
 function E.leave(cnt,total)
  if total==0 then return 0 end
  local node,idx,l,left=lroot,0,0,total
  local k=cnt[0]
  while k==0 do l=l+1 k=cnt[l] end
  while node~=0 do
   while true do local nd=LK[node]
    if (nd>>24)==l then break end
    if (nd&0x400000)~=0 then return 0 end
    idx=idx+LC[node]-LC[node+1] node=node+1 end
   k=k-1 left=left-1
   if left==0 then return LV[idx] end
   while k==0 do l=l+1 k=cnt[l] end
   idx=idx+1 node=LK[node]&0x3fffff
  end
  return 0
 end
 -- rack: counts 0..26; bag: tiles in bag; opp: opponent rack value (bag empty only)
 function E.fast(B,X,V,rack,bag,opp,prune)
  local R,n,rm={},0,0
  local ST,types,tot={},{},1
  for l=0,26 do R[l]=rack[l] n=n+R[l] ST[l]=0
   if R[l]>0 then types[#types+1]=l ST[l]=tot tot=tot*(R[l]+1) rm=rm|(1<<l) end end
  if R[0]>0 then rm=TRIV end
  local LT,bl={},{[0]=-1e9,-1e9,-1e9,-1e9,-1e9,-1e9,-1e9,-1e9}
  local cnt={} for l=0,26 do cnt[l]=0 end
  local function fill(i,idx,k,val)
   if i>#types then local v
     if bag>0 then v=E.leave(cnt,k) elseif k==0 then v=2000*opp else v=-2000*val-10000 end
     LT[idx]=v if v>bl[k] then bl[k]=v end return end
   local l=types[i]
   for c=0,R[l] do cnt[l]=c fill(i+1,idx+c*ST[l],k+c,val+c*VAL[l]) end
   cnt[l]=0
  end
  fill(1,0,0,0)
  E.leaves=LT
  local ts={} for l=26,0,-1 do for c=1,R[l] do ts[#ts+1]=VAL[l] end end
  for i=2,#ts do local x,j=ts[i],i while j>1 and ts[j-1]<x do ts[j]=ts[j-1] j=j-1 end ts[j]=x end
  -- best so far
  local be,bs,br,bc,bd,bp,bn=-2e9,0,0,0,0,0,0
  local bt={}
  local W={}           -- strip being built, by column
  local L,XS,XV,lm,wm={},{},{},{},{}
  local row,dir,anc,lastanc,op=0,0,0,-1,nil
  local nodes=0
  local empty=true
  for i=0,224 do if B[i]~=0 then empty=false break end end
  local function rec(c0,c1,sc,idx,pl)
   local eq=sc*1000+LT[idx]
   if empty then for i=c0,c0+pl-1 do local t=W[i]&31
     if t==1 or t==5 or t==9 or t==15 or t==21 then eq=eq-350*(LM[90+i]-1) *2 -350*(WM[90+i]-1)*2 end end end
   if eq<be then return end
   local len=c1-c0+1
   local r,c=row,c0 if dir==1 then r,c=c0,row end
   if eq==be then
    if sc~=bs then if sc<bs then return end
    elseif r~=br then if r>br then return end
    elseif c~=bc then if c>bc then return end
    elseif dir~=bd then if dir>bd then return end
    elseif pl~=bp then if pl>bp then return end
    elseif len~=bn then if len>bn then return end
    else local less=false for i=0,len-1 do local a=W[c0+i] local b=bt[i] if a~=b then less=a<b break end end
     if not less then return end end
   end
   be,bs,br,bc,bd,bp,bn=eq,sc,r,c,dir,pl,len
   for i=0,len-1 do bt[i]=W[c0+i] end
  end
  local left,right
  -- main: main word points, mul: word multiplier, crs: cross points; u: may be recorded with one tile
  function right(c,node,main,mul,crs,idx,pl,c0,u)
   local b=L[c]
   if b~=0 then
    local l=b&31
    while true do local nd=K[node] local t=nd>>24
     if t==l then
      W[c]=0
      if b<128 then main=main+VAL[l] end
      if (nd&0x800000)~=0 and pl>0 and (pl>1 or u) and (c==14 or L[c+1]==0) then rec(c0,c,main*mul+crs+(pl==7 and 50 or 0),idx,pl) end
      node=nd&0x3fffff
      if node~=0 and c<14 then return right(c+1,node,main,mul,crs,idx,pl,c0,u) end
      return end
     if (nd&0x400000)~=0 then return end
     node=node+1 end
   end
   if pl==n then return end
   local x=XS[c]&rm
   if x==0 then return end
   local endhere=c==14 or L[c+1]==0
   local m,w=lm[c],wm[c]
   local xv=XV[c]
   local mul2=mul*w
   if xv>=0 then crs=crs+xv*w end
   pl=pl+1
   local bonus=pl==7 and 50 or 0
   local uu=u or xv<0
   local r0=R[0]
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 and t>0 then
     local acc=(nd&0x800000)~=0 and endhere and (pl>1 or uu)
     local nx=nd&0x3fffff
     local go=nx~=0 and c<14
     if acc or go then
     local k=R[t]
     if k>0 then
      R[t]=k-1 W[c]=t
      local v=VAL[t]*m
      local cr=crs if xv>=0 then cr=crs+v*w end
      local id=idx-ST[t]
      if acc then rec(c0,c,(main+v)*mul2+cr+bonus,id,pl) end
      if go then right(c+1,nx,main+v,mul2,cr,id,pl,c0,uu) end
      R[t]=k end
     if r0>0 then
      R[0]=r0-1 W[c]=t+128
      local id=idx-ST[0]
      if acc then rec(c0,c,main*mul2+crs+bonus,id,pl) end
      if go then right(c+1,nx,main,mul2,crs,id,pl,c0,uu) end
      R[0]=r0 end
     end
    end
    if (nd&0x400000)~=0 then return end
    node=node+1 end
  end
  function left(c,node,main,mul,crs,idx,pl,u)
   local b=L[c]
   local endhere=c==0 or L[c-1]==0
   if b~=0 then
    local l=b&31
    while true do local nd=K[node] local t=nd>>24
     if t==l then
      W[c]=0
      if b<128 then main=main+VAL[l] end
      if (nd&0x800000)~=0 and endhere and (anc==14 or L[anc+1]==0) and pl>0 and (pl>1 or u) then rec(c,anc,main*mul+crs+(pl==7 and 50 or 0),idx,pl) end
      node=nd&0x3fffff
      if node~=0 then
       if c>0 and c-1~=lastanc then left(c-1,node,main,mul,crs,idx,pl,u) end
       if endhere and anc<14 and (K[node]>>24)==0 then right(anc+1,K[node]&0x3fffff,main,mul,crs,idx,pl,c,u) end
      end
      return end
     if (nd&0x400000)~=0 then return end
     node=node+1 end
   end
   if pl==n then return end
   local x=XS[c]&rm
   if x==0 then return end
   local m,w=lm[c],wm[c]
   local xv=XV[c]
   local mul2=mul*w
   if xv>=0 then crs=crs+xv*w end
   pl=pl+1
   local bonus=pl==7 and 50 or 0
   local uu=u or xv<0
   local r0=R[0]
   local ancend=anc==14 or L[anc+1]==0
   local goleft=c>0 and c-1~=lastanc
   while true do local nd=K[node] local t=nd>>24
    if ((x>>t)&1)~=0 and t>0 then
     local k=R[t]
     if k>0 or r0>0 then
     local acc=(nd&0x800000)~=0 and endhere and ancend and (pl>1 or uu)
     local nx=nd&0x3fffff
     local sep=0
     if nx~=0 and endhere and anc<14 then local z=K[nx] if (z>>24)==0 then sep=z&0x3fffff end end
     if k>0 then
      R[t]=k-1 W[c]=t
      local v=VAL[t]*m
      local cr=crs if xv>=0 then cr=crs+v*w end
      local id=idx-ST[t]
      if acc then rec(c,anc,(main+v)*mul2+cr+bonus,id,pl) end
      if nx~=0 and goleft then left(c-1,nx,main+v,mul2,cr,id,pl,uu) end
      if sep~=0 then right(anc+1,sep,main+v,mul2,cr,id,pl,c,uu) end
      R[t]=k end
     if r0>0 then
      R[0]=r0-1 W[c]=t+128
      local id=idx-ST[0]
      if acc then rec(c,anc,main*mul2+crs+bonus,id,pl) end
      if nx~=0 and goleft then left(c-1,nx,main,mul2,crs,id,pl,uu) end
      if sep~=0 then right(anc+1,sep,main,mul2,crs,id,pl,c,uu) end
      R[0]=r0 end
     end
    end
    if (nd&0x400000)~=0 then return end
    node=node+1 end
  end
  -- upper bound for one anchor over every span reachable from it
  local em={}
  local function bound(a)
   local best=-2e9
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
       s=s*1000+bl[n-k]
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
   return best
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
   if any then setline(dr,rw)
    lastanc=-1
    for i=0,14 do
     local isa
     if empty then isa=i==7
     elseif L[i]==0 then isa=XV[i]>=0 or ((i==14 or L[i+1]==0) and i>0 and L[i-1]~=0) or (i<14 and L[i+1]~=0)
     end
     if isa then
      local z=prune and bound(i) or 0
      if z>-1e9 then A[#A+1]={z,dr,rw,i,lastanc} end
      lastanc=i end
    end end end end
  if prune then for i=2,#A do local x=A[i] local j=i while j>1 and A[j-1][1]<x[1] do A[j]=A[j-1] j=j-1 end A[j]=x end end
  local xe=-2e9
  if bag>=7 then for i=0,tot-2 do if LT[i]>xe then xe=LT[i] end end end
  local done=0
  for i=1,#A do local a=A[i]
   if prune and a[1]<be then break end
   setline(a[2],a[3]) anc,lastanc=a[4],a[5] done=done+1
   left(anc,groot,0,1,0,tot-1,0,dir==0)
   if E.tick then E.tick() end
  end
  E.anchors,E.done=#A,done
  if xe>be then return {eq=xe,ex=true} end
  if be<-1e9 then return {eq=0,pass=true} end
  return {eq=be,score=bs,r=br,c=bc,d=bd,pl=bp,len=bn,t=bt}
 end
 function E.fast(B,X,V,rack,bag,opp,prune)
  local R,n,rm={},0,0
  local ST,types,tot={},{},1
  for l=0,26 do R[l]=rack[l] n=n+R[l] ST[l]=0
   if R[l]>0 then types[#types+1]=l ST[l]=tot tot=tot*(R[l]+1) rm=rm|(1<<l) end end
  local rm0=rm&~1 if R[0]>0 then rm=TRIV end
  local LT,BL={},{} for i=0,23 do BL[i]=-1e9 end
  local cnt={} for l=0,26 do cnt[l]=0 end
  local function fill(i,idx,k,val)
   if i>#types then local v
     if bag>0 then v=E.leave(cnt,k) elseif k==0 then v=2000*opp else v=-2000*val-10000 end
     LT[idx]=v for b=cnt[0],2 do if v>BL[b*8+k] then BL[b*8+k]=v end end return end
   local l=types[i]
   for c=0,R[l] do cnt[l]=c fill(i+1,idx+c*ST[l],k+c,val+c*VAL[l]) end
   cnt[l]=0
  end
  fill(1,0,0,0)
  E.leaves=LT
  local ts={} for l=26,0,-1 do for c=1,R[l] do ts[#ts+1]=VAL[l] end end
  for i=2,#ts do local x,j=ts[i],i while j>1 and ts[j-1]<x do ts[j]=ts[j-1] j=j-1 end ts[j]=x end
  -- best so far
  local be,bs,br,bc,bd,bp,bn=-2e9,0,99,0,0,0,0
  if bag>=7 then for i=0,tot-2 do if LT[i]>be then be=LT[i] end end end
  local bt={}
  local W={}           -- strip being built, by column
  local L,XS,XV,lm,wm={},{},{},{},{}
  local row,dir,anc,lastanc,op=0,0,0,-1,nil
  local nodes=0
  local empty=true
  for i=0,224 do if B[i]~=0 then empty=false break end end
  local function rec(c0,c1,sc,idx,pl)
   local eq=sc*1000+LT[idx]
   if empty then for i=c0,c0+pl-1 do local t=W[i]&31
     if t==1 or t==5 or t==9 or t==15 or t==21 then eq=eq-350*(LM[90+i]-1) *2 -350*(WM[90+i]-1)*2 end end end
   if eq<be then return end
   local len=c1-c0+1
   local r,c=row,c0 if dir==1 then r,c=c0,row end
   if eq==be then
    if sc~=bs then if sc<bs then return end
    elseif r~=br then if r>br then return end
    elseif c~=bc then if c>bc then return end
    elseif dir~=bd then if dir>bd then return end
    elseif pl~=bp then if pl>bp then return end
    elseif len~=bn then if len>bn then return end
    else local less=false for i=0,len-1 do local a=W[c0+i] local b=bt[i] if a~=b then less=a<b break end end
     if not less then return end end
   end
   be,bs,br,bc,bd,bp,bn=eq,sc,r,c,dir,pl,len
   for i=0,len-1 do bt[i]=W[c0+i] end
  end
  local left,right
  local PW,PA,PC,PN,PL={},{},{},{},{}  -- by column*8+j: word mult, main points, cross points of the next j tiles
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
      local z=c*8+j PW[z],PA[z],PC[z],PL[z]=w,m,x,d-c+1 end
     d=d+1
    end
    PN[c]=j
   end end
  end
  -- nm: mask of natural letters left; r0: blanks left; rem: tiles left
  function right(c,node,main,mul,crs,idx,pl,c0,u,nm,r0)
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
   if rem==1 and endhere then x=x&AM[node] else x=x&M[node] end
   if x==0 then return end
   if rem>1 then
    local ok=false
    local z=c*8 local lb=r0*8+rem local ln=LN[node]
    local j1=PN[c] if j1>=rem then j1=rem if nm&~SU[node]~=0 then j1=rem-1 end end
    for j=j1,1,-1 do
     if ((ln>>PL[z+j])&1)~=0 and ((main+PA[z+j])*mul*PW[z+j]+crs+PC[z+j]+(pl+j==7 and 50 or 0))*1000+BL[lb-j]>=be then ok=true break end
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
    for k=nm&~SU[node]~=0 and n-1 or n,pl+1,-1 do if SK[c8+k]+BL[lb-k]>=be then ok=true break end end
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
       s=s*1000 local z=c*8+k if s>SK[z] then SK[z]=s end s=s+BL[R[0]*8+n-k]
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
   return best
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
   if any then setline(dr,rw)
    lastanc=-1
    for i=0,14 do
     local isa
     if empty then isa=i==7
     elseif L[i]==0 then isa=XV[i]>=0 or ((i==14 or L[i+1]==0) and i>0 and L[i-1]~=0) or (i<14 and L[i+1]~=0)
     end
     if isa then
      local z=prune and bound(i) or 0
      if z>-1e9 then A[#A+1]={z,dr,rw,i,lastanc} end
      lastanc=i end
    end end end end
  if prune then for i=2,#A do local x=A[i] local j=i while j>1 and A[j-1][1]<x[1] do A[j]=A[j-1] j=j-1 end A[j]=x end end
  local done=0
  for i=1,#A do local a=A[i]
   if prune and a[1]<be then break end
   setline(a[2],a[3]) anc,lastanc=a[4],a[5] done=done+1 prep() bound(anc) for z=8,anc*8+7 do local v=SK[z-8] if v>SK[z] then SK[z]=v end end
   left(anc,groot,0,1,0,tot-1,0,dir==0,rm0,R[0])
   if E.tick then E.tick() end
  end
  E.anchors,E.done=#A,done
  if bn==0 and bag>=7 then return {eq=be,ex=true} end
  if be<-1e9 then return {eq=0,pass=true} end
  return {eq=be,score=bs,r=br,c=bc,d=bd,pl=bp,len=bn,t=bt}
 end
 return E
end

local function rd(f) local s=fetch("/"..f..".bin") local n=#s\4 local u=userdata("i32",n)
 for i=0,n-1,1024 do local c=min(1024,n-i) u:set(i,string.unpack("<"..string.rep("i4",c),s,i*4+1)) end return u end
local E=make_engine(rd"kwg",rd"lk",rd"lc",rd"lv",rd"m",rd"am",rd"su",rd"ln")
printh("mem "..stat(0))
local w0=stat(86) local tot=0
for _,p in ipairs{{"FEW1VIGIL6/1DECAF9/4U10/3ANTIQUED4/4T5UT3/4eXED2ME3/2M1R2HAP1L3/DHAL2JOY2L3/2G2NOW3I3/2I1ZEE4E3/2CRAG5S3/2i12/2A12/2N12/15","ENOPRTT",23},
{"G2BRAWN7/L2R1HOUND5/O2OF10/A1oKA10/TARED10/1JO12/SIMpLEX8/T1EH1FIE7/U1TI11/D1E1QI9/I1RUIN9/E2N11/R1EW11/S1MO11/2EN11","ACEIIIO",24},
{"15/15/8MYOPE2/11I3/11Q3/11U3/11E3/7OOTID3/7V7/7E7/7R7/7W7/7e7/7T7/7S7","AEEHITT",65},
{"15/15/2W5A6/2A5R6/2U5E6/2G3O1n6/2HAO1U1O6/3WHORTS6/6I1E6/6ER7/7AT6/7MU6/7AX6/7T7/7E7","ADEGINS",54},
{"10GROVE/5XU6e1/5EH6R1/2CORD3TINTS1/1LUBE3FIN2AN/2mISGAVE4NE/6MOW4TE/3AERIE6P/1GUINEA8/4C10/4L10/3HO10/1WRIST9/1AIYEE9/ZEDAS10","AANPTTY",12},
{"7I7/1M5N7/1I5S2Y4/1N5T1NOG3/1I2J2A1ERE3/1BAAED1b1WET3/PAX1E2LAB5/OR1AZOTED6/I2REI2I6/8EH5/4OPAQUER4/4MODI1I5/9R5/3NONkINS5/OFFA11","CEGHSUW",14},
{"15/15/15/5z9/5I3ER4/5B3HO4/5E4I4/3GALLIOtS4/5I4T4/5N3HE4/4OE3ART3/4X4R1W3/4O4E1I3/9M1N3/7QIS1Y3","EEGLNRT",47},
{"15/15/12V2/12E2/10S1R2/10P1I2/10I1T2/7PUNCHY2/10U4/3FUNEREAL4/4MAW3E4/7BOWsED2/2LYSOGeN6/4OX1GOODIES1/9KAF3","AIILRTZ",34},
{"7U7/7N7/7M7/7U7/7T7/3Q1WEE7/2BUOY9/3A1EFF7/2GI3A7/7r5P1/4GESNERIA1I1/7E3DITZ/7S5H1/6VOLVA2Y1/7L7","AEEILOR",41},
{"11QADI/9V1U3/8JETON2/9R1D3/6ZLOTYS3/4UNAI1E5/9B5/7THREW3/9A5/5LAREE3W1/4TAXI5A1/7FEMINIST/2GAUCHED4P1/6AL5S1/6OY7","DEGMOOO",23},
{"15/15/15/6G4FIND/6R2AMA3/V2F1WITCHY4/R2U2L8/O2JOULE7/W1XI2E8/SKI3R8/1O4YA7/1L5U7/1O5R7/6TUATERAS1/7M7","ABCEINN",36},
{"7B7/7I7/7f7/7O3LEVY/7CERVIX2/5A1A7/2F2N1L7/2EQUIDS7/2Z2M9/5A9/5T9/5O9/5R9/15/15","AFIINSU",55}} do
 local B={} for i=0,224 do B[i]=0 end
 local i,k=0,1 local s=p[1]
 while k<=#s do local ch=string.byte(s,k)
  if ch==47 then k=k+1 elseif ch<58 then local n=tonumber(string.match(s,"^%d+",k)) i=i+n k=k+#tostring(n)
  else B[i]=ch>96 and ch-96+128 or ch-64 i=i+1 k=k+1 end end
 local R={} for l=0,26 do R[l]=0 end for j=1,#p[2] do local c=string.byte(p[2],j) c=c==63 and 0 or c-64 R[c]=R[c]+1 end
 flip() local a=stat(1) local X,V=E.crosses(B) local b=stat(1)
 flip() local c=stat(1) local m=E.fast(B,X,V,R,p[3],0,true) local d=stat(1)
 flip() tot=tot+(b-a)+(d-c)
 printh(string.format("%s cross %.2f fr  search %.2f fr = %.2fs  anchors %d/%d  best %s eq %s",p[2],b-a,d-c,(d-c)/60,E.done,E.anchors,tostring(m.score),tostring(m.eq)))
end
printh(string.format("total %.1f frames = %.2fs; wall %ds; mem %s",tot,tot/60,stat(86)-w0,tostring(stat(0))))
printh("DONE") exit()
