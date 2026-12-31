-- word graph: k[page][offset], 16.16: offset in the fraction, letter in bits 0-4,
-- 32 ends a word, page in bits 6-8, sign bit ends a list
function nx() rn+=1 reload(0,0,0x4300,"nwl"..rn..".p8") ra,rs=0,0 end
function rdc() -- next 4 bytes of the strategy carts
 if(ra==0x4300)nx()
 ra+=4
 return $(ra-4)
end
function gb(n) -- next n bits
 local x=$ra>>>rs<<16&(1<<n)-1
 rs+=n
 ra+=rs\8
 rs%=8
 return x
end
function loaddata()
 rn,k,l4,root,un,lay,va,bit,lm,wm,dist,ri,sn=-1,{},{},0x.0001,{},{},{},{},{},{},{},{{}},{[0]=0,1>>16}
 local p,o,qp,qo,y=0,0,0,0,-1
 for i=0,5 do k[i]={} end
 nx()
 while true do
  if(ra>0x42fb)nx()
  local x=gb(9)
  if(x&31==0)break
  if y<0 then
   if(o>32673)o=0 p+=1
   -- a new list: it belongs to the next node that waits for one
   if p+o>0 then
    repeat
     qo+=1
     if(not k[qp][qo])qp+=1 qo=1
     y=k[qp][qo]
    until y&0x2000>0
    k[qp][qo]=y&0xdfff|p<<6|o+1>>16
   end
  end
  o+=1
  y=x&63|(x&64)<<9|(x&128)<<6
  if(x&256>0)y|=gb(15)>>16|gb(3)<<6
  k[p][o]=y
 end
 ra=0x4300
 -- the upper half of the leaves goes to 0x8000: memory is tight with csw24
 for i=0,15732 do local v=rdc() if(i>8192)poke4(i*4-4,v)else l4[i]=v end
 -- pat: one unit for each premium square on each line, and for two word premiums in reach
 for i=1,146 do rdc() add(un,{peek(ra-4,4)}) end
 for i=0,224 do
  -- 1 triple word 2 double word 3 triple letter 4 double letter
  local g=rdc()<<16
  lay[i],lm[i],wm[i]=g,split"1,1,1,3,2"[g+1],split"1,3,2,1,1"[g+1]
  va[i],bit[i],dist[i]=split"0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10"[i+1] or 0,i<31 and 0x.0001<<i or 0,split"2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1"[i+1]
 end
 -- ri[i][l]: what the (i+1)th smallest tile l adds to a leave's rank
 for l=0,27 do ri[1][l]=l>>16 end
 for i=2,6 do
  ri[i]={[0]=0}
  sn[i]=sn[i-1]+ri[i-1][27]
  for l=1,27 do ri[i][l]=ri[i][l-1]+ri[i-1][l] end
 end
 nx() -- the last cart is the utility table; it stays at 0: one byte for each margin and bag
end
function ins(t,v) -- keeps a list biggest first; each entry starts with its number
 local i=#t
 while(i>0 and t[i][1]<v[1])i-=1
 add(t,v,i+1)
end
function step(e,l)
 local o,pg=e<<16,k[e>>6&7]
 if(o==0)return 0
 while true do
  local x=pg[o]
  if(x&31==l)return x
  if(x<0)return 0
  o+=1
 end
end
-- letters that fit an empty square, and the points beside it. d: step, p: place along it
function cross(q,d,p)
 local a,n,e,s,m,t=q,p,root,0,0,{}
 while n>0 and b[a-d]>0 do a-=d n-=1 end
 while a~=q do e=step(e,b[a]&31) s+=va[b[a]] a+=d end
 while p<14 and b[a+d]>0 do p+=1 a+=d add(t,b[a]&31) s+=va[b[a]] end
 if(#t<1 and e==root)return 0xffff.ffff,-1
 local o,pg=e<<16,k[e>>6&7]
 if o>0 then
  repeat
   local x=pg[o]
   local y=x
   for l in all(t) do y=step(y,l) if(y==0)break end
   if(y&32>0)m|=bit[x&31]
   o+=1
  until x<0
 end
 return m,s
end
function crosses()
 xx,vv={[0]={},{}},{[0]={},{}}
 for q=0,224 do
  if b[q]==0 then
   xx[0][q],vv[0][q]=cross(q,15,q\15)
   xx[1][q],vv[1][q]=cross(q,1,q%15)
  end
  tick()
 end
end
-- value of a sorted leave; then the sum of the leaves one tile smaller, and that sum's own sum.
-- 5 and 6 tiles are worked out from their smaller parts
function lv(a)
 local n,d,e,f,r=#a,0,0,0,sn[#a]
 for i=1,n do r+=ri[i][a[i]] end
 if not mv[r] then
 if n>2 then
  for i=1,n do
   local t=deli(a,i)
   local x,y,z=lv(a)
   d+=x e+=y f+=z
   add(a,t,i)
  end
 end
 local v=flr(r<<15)
 v=l4[v] or $(v*4-4)
 v=((r<<16)&1>0 and v&-1 or v<<16)>>8
 if n>4 then
  local c0,c1,c2,c3=unpack(lc,n*4-19)
  v=c0+c1*f+c2*e+c3*d
 end
 mv[r]={v,d,e}
 end
 return unpack(mv[r])
end
-- unseen tiles that fit a cross set, and their points
function flex(m)
 if not fm[m] then
  fm[m],pm[m]=0,0
  for l=1,26 do if(m&bit[l]~=0)fm[m]+=us[l] pm[m]+=us[l]*va[l] end
 end
 return fm[m],pm[m]
end
-- pat: what one premium square gives the other side, in 16/1000 of a point
function walk(l,p,g,p2)
 local o,st,d=l*15,1,l\15
 if(d>0)o,st=l-15,15
 local xs,xv=xx[d],vv[d]
 local function kd(p) -- 0 open 1 tile 2 hook 3 nothing fits
  if(p<0 or p>14)return 3
  local q=o+p*st
  return b[q]>0 and 1 or xs[q]==0xffff.ffff and 0 or xs[q]==0 and 3 or 2
 end
 local t=kd(p)
 if(t%2>0)return 0
 if p2<15 then
  local e,h,f=0
  if(kd(p2)==1)return 0
  for q=p,p2 do
   local t=kd(q)
   if(t==3)return 0
   if t==1 then f=1 else e+=1 if(t>1)h=1 end
  end
  if(e>7 or not f and not h)return 0
  return g==4 and (f and -23.125 or -46.8125)+1.875*(e-7) or f and -153 or 0
 end
 local s,tw=0,g==1
 local function hook(q,e)
  q=o+q*st
  local f,u=flex(xs[q])
  s+=pw[g*7-7+e]*f/16
  if(tw)s+=pw[56+e]/16*((wm[q]*xv[q]*f+lm[q]*(wm[q]+3)*u)\8)
 end
 if(t==2)hook(p,1)
 for sd=-1,1,2 do
  local q,e,ff,pt,fl=p+sd,1,0
  while true do
   local t=kd(q)
   if t==1 then
    local c=b[o+q*st]
    fl=1 s+=pw[21+g*7+e]*va[c]/16
    if(tw and pt~=1)ff+=hf[c%32+1] s+=pw[63+e]*hf[c%32+1]/16
   else
    if(t==3)break
    e+=1
    if(e>7)break
    if tw and wm[o+q*st]==3 then
     if(fl)s-=1.25*(1+ff)
     break
    end
    if(t==2)hook(q,e)
   end
   pt=t
   q+=sd
  end
 end
 return s
end
-- the whole term, in points, for the tiles of w[c0..c1] put on line r of direction d
function pat(d,r,c0,c1)
 local st,o,sv,af=1,r*15,{},{}
 if(d>0)st,o=15,r
 local s0=16-st
 local function hk(dd,q,p)
  if(p<0 or p>14 or b[q]>0)return
  add(sv,{dd,q,xx[dd][q],vv[dd][q]})
  xx[dd][q],vv[dd][q]=cross(q,dd>0 and 1 or 15,p)
 end
 for c=c0,c1 do if(w[c]>0)b[o+c*st]=w[c] end
 for c=c0,c1 do
  if(w[c]>0)hk(d,o+c*st-s0,r-1)hk(d,o+c*st+s0,r+1)
 end
 if c1>=c0 then
  if(w[c0]>0)hk(1-d,o+c0*st-st,c0-1)
  if(w[c1]>0)hk(1-d,o+c1*st+st,c1+1)
  for i=-1,1 do af[d*15+mid(r+i,14)]=1 end
  for c=c0-1,c1+1 do af[15-d*15+mid(c,14)]=1 end
 end
 local s,wo=0,0
 for i=1,#un do
  local u=un[i]
  local p=up[i]
  if(af[u[1]] or not p)p=walk(unpack(u))
  if(c1<c0)up[i]=p
  s+=p wo=min(wo,p)
 end
 for c=c0,c1 do if(w[c]>0)b[o+c*st]=0 end
 for x in all(sv) do local dd,q,m,v=unpack(x) xx[dd][q],vv[dd][q]=m,v end
 tick()
 return (wo+s)*ps
end
-- all plays of rack rk (counts), best first, at most want. opp: points on the other rack, mg: lead
function search(rk,bag,opp,mg,want)
 mv,fm,pm,up,us={[0]={0}},{},{},{},{}
 local n,R,ty,ST,tot,un,emp=#tl(rk),cp(rk),{},{},1,0,b[112]==0
 for l=0,26 do
  us[l]=dist[l]-R[l]
  if(R[l]>0)add(ty,l)
  ST[l]=tot
  tot*=R[l]+1
 end
 for q=0,224 do
  local t=b[q]
  if(t>0)us[t>26 and 0 or t]-=1
 end
 for l=0,26 do un+=us[l] end
 ps=(un<37 and 1.75 or 1)*.008
 crosses()
 local function util(pl,sc)
  if(bag<1)return 0
  local i,m=min(max(bag-pl),86)*61,(mid(-600,mg+sc,600)+600)/20
  local a=min(flr(m),59)
  m-=a i+=a
  return (@i*(1-m)+@(i+1)*m-128)*.08
 end
 -- leaves
 local LT,BL,a,PW,XT,ts,seg,top,L,XS,XV,LMU,WMU,xb,be,tk,xk,dir,row,c0,need,xl,pa,pm,pc,nj={},{},{},{},{},{},{},{},{},{},{},{},{},-9999,-9999,0
 for i=0,31 do BL[i]=-9999 end
 for l=0,26 do PW[l]=us[l]/un-dist[l]/100 end
 local function fill(i,id,val)
  local l,m=ty[i],#a
  if not l then
   local v
   if bag>0 then
    v=m<7 and lv(a) or 0
    if n==7 and bag>6 and m<6 then
     local s,j=0,1
     for t=0,26 do
      while j<=m and a[j]<=t do j+=1 end
      add(a,t,j)
      s+=PW[t]*lv(a)
      deli(a,j)
     end
     v+=s*1.2*(7-m)
     tick()
    end
    XT[id]=v
    if(bag>6 and m<n and v>=xb)xb=v xk={unpack(a)}
    if(m<n)v+=(peg[bag-n+m+8] or 0)/1000 if(emp)v+=opn[n-m]/1000
   else
    v=m<1 and 2*opp or -2*val-10
   end
   LT[id]=v
   for z=count(a,0),2 do BL[z*8+m]=max(BL[z*8+m],v) end
   return
  end
  fill(i+1,id,val)
  for c=1,R[l] do add(a,l) fill(i+1,id+c*ST[l],val+c*va[l]) end
  for c=1,R[l] do deli(a) end
 end
 fill(1,0,0)
 mv={} -- 200 kb
 for m=0,n-1 do
  local u=-99
  for s=0,200,20 do u=max(u,util(n-m,s)) end
  for z=m,m+16,8 do BL[z]+=u end
 end
 -- tile values, biggest first
 for t in all(tl(rk)) do ins(ts,{va[t]}) end
 local pre=bag>0 and pat(0,0,1,0)+util(0,0) or 0
 if(bag>6)top[1]={xb+pre,ex=true,u=left({u=xk},rk)} be=want>1 and be or xb+pre
 w={}
 local function rate(c1,sc,id,pl,fl)
  local eq=sc+LT[id]+util(pl,sc)
  return bag>0 and eq>=fl and eq+pat(dir,row,c0,c1) or eq
 end
 local function rec(c1,sc,id,pl)
  if(pl==7)sc+=50
  if(pl==1 and dir>0 and xl>=0)return
  local eq=rate(c1,sc,id,pl,be)
  if(eq<=be and #top>=want)return
  local m={eq,sc=sc,d=dir,r=row,c=c0,c1=c1,pl=pl,t={unpack(w,c0,c1)},u={}}
  for t in all(m.t) do if(t>0)add(m.u,t>26 and 0 or t) end
  ins(top,m)
  top[want+1]=nil
  if(#top>=want)be=top[want][1]
 end
 local function go(c,e,main,mul,crs,id,pl)
  tk+=1
  if(tk>50)tk=0 tick()
  local t,eh=L[c],c>13 or L[c+1]==0
  if t>0 then
   e=step(e,t&31)
   if(e==0)return
   w[c]=0 main+=va[t]
   if(e&32>0 and eh and pl>=need)rec(c,main*mul+crs,id,pl)
   if(c<14 and e<<16~=0)go(c+1,e,main,mul,crs,id,pl)
   return
  end
  local rem,z,ok=n-pl,c*8
  for j=min(rem,nj[c]),max(1,need-pl),-1 do
   if((main+pa[z+j])*mul*pm[z+j]+crs+pc[z+j]+(pl+j==7 and 50 or 0)+BL[R[0]*8+rem-j]>=be)ok=1 break
  end
  if(not ok)return
  local m,wv,v0,x=LMU[c],WMU[c],0,XS[c]
  mul*=wv
  if(XV[c]>=0)crs+=XV[c]*wv v0=wv
  pl+=1
  if(pl<2)xl=XV[c]
  local acc,o,pg,y=eh and pl>=need,e<<16,k[e>>6&7]
  repeat
   y=pg[o]
   local l=y&31
   local h=R[l]
   if (h>0 or R[0]>0) and x&bit[l]~=0 then
    local nx=c<14 and y<<16~=0
    if h>0 then
     w[c]=l
     local v,i=va[l]*m,id-ST[l]
     if(acc and y&32>0)rec(c,(main+v)*mul+crs+v*v0,i,pl)
     if(nx)R[l]=h-1 go(c+1,y,main+v,mul,crs+v*v0,i,pl) R[l]=h
    end
    if R[0]>0 then
     w[c]=l+32
     if(acc and y&32>0)rec(c,main*mul+crs,id-1,pl)
     if(nx)R[0]-=1 go(c+1,y,main,mul,crs,id-1,pl) R[0]+=1
    end
   end
   o+=1
  until y<0
 end
 local function setline(l)
  dir,row=l\15,l%15
  for c=0,14 do
   local q=dir>0 and c*15+row or row*15+c
   L[c],XS[c],XV[c],LMU[c],WMU[c]=b[q],xx[dir][q],vv[dir][q],lm[q],wm[q]
  end
 end
 -- most points any number of tiles can make from every start; starts in order of promise
 for l=0,emp and 14 or 29 do
  setline(l)
  pa,pm,pc,nj={},{},{},{}
  for c=0,14 do
   local st=c==0 or L[c-1]==0
   if st or L[c]==0 then
    local w,pts,cr,j,nd,bd,e1,e2=1,0,0,0,nil,-9999,{},{}
    for q=c,14 do
     if L[q]>0 then
      pts+=va[L[q]] nd=nd or max(j,1)
     else
      if(j==n or XS[q]==0)break
      j+=1
      w*=WMU[q]
      if(XV[q]>=0 or emp and row==7 and q==7)nd=nd or j
      ins(e1,{LMU[q]})
      if(XV[q]>=0)cr+=XV[q]*WMU[q] ins(e2,{LMU[q]*WMU[q]})
     end
     if j>0 and (q==14 or L[q+1]==0) then
      local z,m,x=c*8+j,pts,cr
      for i=1,j do
       local v=ts[i][1]
       m+=e1[i][1]*v
       if(e2[i])x+=e2[i][1]*v
      end
      pa[z],pm[z],pc[z]=m,w,x
      if(nd and j>=nd)bd=max(bd,m*w+x+(j==7 and 50 or 0)+BL[R[0]*8+n-j])
     end
    end
    nj[c]=j
    if st and nd and bd>be then
     ins(seg,{bd,l,c,nd,pa,pm,pc,nj})
    end
   end
  end
  tick()
 end
 for i=1,#seg do
  local s=seg[i]
  sdone=lim and el/lim or i/#seg
  if(s[1]<=be)break
  setline(s[2])
  c0,need,pa,pm,pc,nj=unpack(s,3)
  go(c0,root,0,1,0,tot-1,0)
 end
 -- equity of any play. u: the tiles that leave the rack
 function rateplay(m)
  local id=tot-1
  for t in all(m.u) do id-=ST[t] end
  if(not m.t)return (XT[id] or LT[id])+pre
  dir,row,c0=m.d,m.r,m.c
  for i,t in ipairs(m.t) do w[c0+i-1]=t end
  return rate(m.c1,m.sc,id,m.pl,-9999)
 end
 return top
end
-- racks: counts by letter
function cp(r,n) local c={} for i=0,n or 26 do c[i]=r and r[i] or 0 end return c end
function tl(c) -- counts to a list, in rack order
 local r={}
 for t in all(split(op[4]>1 and "1,5,9,15,21,2,3,4,6,7,8,10,11,12,13,14,16,17,18,19,20,22,23,24,25,26,0" or "1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,0")) do
  for i=1,c[t] do add(r,t) end
 end
 return r
end
function left(m,r) -- tiles a play keeps
 local c=cp(r)
 for t in all(m.u) do c[t]-=1 end
 return tl(c)
end
