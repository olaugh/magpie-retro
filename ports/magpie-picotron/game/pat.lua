-- PAT: MAGPIE's defensive term (src/ent/pat_eval.c), read off lanes.
-- lane l = dir*15+line; its squares sit at l*17+pos+1, with a stop at each end
-- kinds: 0 open, 1 tile, 2 hook, 3 nothing fits
function make_pat(K,M,RTC,RTS,UT,cross)
 local w=PAT.w
 local function bins(n) local t={} for d=1,7 do t[d]=w[n.."_d"..d] or 0 end return t end
 local HW={bins"hook",bins"dws_hook",bins"tls_hook",bins"dls_hook"}
 local FW={bins"float_score",bins"dws_float_score",bins"tls_float_score",bins"dls_float_score"}
 local HS,FF,TS,TC=bins"hook_score",bins"float_flex",bins"float_through_score",bins"float_through_count"
 local TT,TH=w.tt_floater or 0,w.tt_hook_only or 0
 local WF={[5]=w.dd_floater or 0,[6]=w.w9_floater or 0}
 local WH={[5]=w.dd_hook_only or 0,[6]=w.w9_hook_only or 0}
 local WS={[5]=w.dd_tiles_saved or 0,[6]=w.w9_tiles_saved or 0}
 local HF,VAL,LM,WM=PAT.hf,VAL,LM,WM
 local XR=PAT.exact      -- runs a play makes: look up what extends them, or go by the end letter
 local TRIV=0x7ffffff
 -- units, fixed by the board
 local UQ,UH,UG,UL,UP,ULO,UHI,LU,TRI,TRQ,WIN,SQ={},{},{},{},{},{},{},{},{},{},{},{}
 local nu=0
 for l=0,29 do LU[l]={} TRI[l]=false WIN[l]=false
  for p=0,14 do local q=l*17+p+1 local sq=l<15 and l*15+p or p*15+l-15 SQ[q]=sq TRQ[q]=WM[sq]==3
   local g=WM[sq]==3 and 1 or WM[sq]==2 and 2 or LM[sq]==3 and 3 or LM[sq]==2 and 4
   if g then nu=nu+1 UQ[nu]=q UG[nu]=g UL[nu]=l add(LU[l],nu) if g==1 then TRI[l]=true end end end
  local pr for p=0,14 do local q=l*17+p+1 local m=WM[SQ[q]] if m>1 then
   if pr then local x=m*WM[SQ[pr]] if x==4 or x==9 then nu=nu+1 UQ[nu]=pr UH[nu]=q UG[nu]=x==4 and 5 or 6 UL[nu]=l add(LU[l],nu) WIN[l]=true end end
   pr=q end end
 end
 local KD,WK,VL,EX,LE,FR={},{},{},{},{},{}
 for q=0,30*17 do KD[q]=3 WK[q]=3 VL[q]=0 EX[q]=0 LE[q]=0 FR[q]=false end
 local RF={{},{}}
 local ORD,ST={},{} for i=1,nu do ST[i]=0 end
 local LS={[0]={},{}} local LB={[0]={},{}}
 local F1,F2,F3,P1,P2,P3={[0]=0},{[0]=0},{[0]=0},{[0]=0},{[0]=0},{[0]=0}
 local B,total,np,scale,ubase,ubag,stamp
 local ONE={{},{}}       -- cross sets beside a lone letter
 local P={bound=LB} function P.tick() end
 stamp=0
 local function step(node,l)
  if node==0 or ((M[node]>>l)&1)==0 then return 0 end
  local nd=K[node] while (nd>>24)~=l do node=node+1 nd=K[node] end return nd&0x3fffff end
 local function flex(m) return F1[(m>>1)&511]+F2[(m>>10)&511]+F3[(m>>19)&255] end
 local groot=K[1]&0x3fffff
 -- unseen tiles that could extend an old run towards the premium
 local function runflex(q,n,side)
  local new=FR[q] for i=1,n-1 do new=new or FR[q+i*side] end
  if new and not XR then return HF[LE[q]&31] end
  local t=RF[side>0 and 2 or 1] local f=not new and t[q]
  if f then return f end
  local nd,a=groot,side>0 and q+n-1 or q
  for i=0,n-1 do nd=step(nd,LE[a-i]&31) end
  if side<0 then nd=step(nd,0) end
  f=nd~=0 and flex(M[nd]) or 0
  if not new then t[q]=f end return f
 end
 local lost        -- table of losses while loading, else nil
 local xlo,xhi
 local function lose(a,b,t) if a>b then a,b=b,a end a=(a-1)%17 lost[a]=lost[a]+t b=(b-1)%17+1 lost[b]=lost[b]-t end
 local function walk(q0,g)
  local k=KD[q0] if lost then xlo,xhi=q0,q0 end
  if k==1 or k==3 then return 0 end
  local hw,fw=HW[g],FW[g]
  local s=0
  if g==1 then
   if k==2 then s=hw[1]*VL[q0]+HS[1]*EX[q0] if lost then lose(q0,q0,s) end end
   for side=-1,1,2 do
    local q,e,hook,flo,ff=q0+side,1,k==2,false,0
    while true do local kd=KD[q]
     if kd==1 then
      local a,n,pts=q,0,0
      repeat pts=pts+VL[q] n=n+1 q=q+side until KD[q]~=1
      local rf=runflex(a,n,side)
      local t=fw[e]*pts+FF[e]*rf
      if TS[e]~=0 or TC[e]~=0 then
       local wl=e+n
       if wl<16 then
        local kl=n<3 and n or 3
        local f=side>0 and q-kl or q+1
        local x=LE[f]&31 if kl>1 then x=x*27+(LE[f+1]&31)+27 if kl>2 then x=(x-27)*27+(LE[f+2]&31)+756 end end
        x=(x*16+wl)*2+(side>0 and 1 or 0)
        t=t+TS[e]*RTS[x]+TC[e]*RTC[x]
       end end
      s=s+t
      if lost then lose(q0,((q-1)%17>14) and q-side or q,t) end
      flo=true ff=ff+rf
     else
      if kd==3 then break end
      e=e+1 if e>7 then break end
      if TRQ[q] then local t=0 if flo then t=TT*(1+ff) elseif hook then t=TH end
       s=s+t if lost then lose(q0,q,t) end break end
      if kd==2 then local t=hw[e]*VL[q]+HS[e]*EX[q] s=s+t hook=true if lost then lose(q0,q,t) end end
      q=q+side
     end
    end
    if lost then if (q-1)%17>14 then q=q-side end if side<0 then xlo=q else xhi=q end end
   end
   return s
  end
  if k==2 then s=hw[1]*VL[q0] if lost then lose(q0,q0,s) end end
  for side=-1,1,2 do
   local q,e=q0+side,1
   while true do local kd=KD[q]
    if kd==1 then local t=fw[e]*VL[q] if t~=0 then s=s+t if lost then lose(q0,q,t) end end
    else
     if kd==3 then break end
     e=e+1 if e>7 then break end
     if kd==2 then local t=hw[e]*VL[q] s=s+t if lost then lose(q0,q,t) end end
    end
    q=q+side
   end
   if lost then if (q-1)%17>14 then q=q-side end if side<0 then xlo=q else xhi=q end end
  end
  return s
 end
 local function window(a,b,g)
  if lost then xlo,xhi=a,b end
  if WK[a]==1 or WK[b]==1 then return 0 end
  local e,flo,hook=0,false,false
  for q=a,b do local k=WK[q] if k==3 then return 0 elseif k==1 then flo=true else e=e+1 if k==2 then hook=true end end end
  if e>7 or not (flo or hook) then return 0 end
  local s=(flo and WF[g] or WH[g])+WS[g]*(7-e)
  if lost then lose(a,b,s) end
  return s
 end
 -- worst in full, the rest at half; both rounded as C's round does
 local function comb(worst,sum) local n=-(worst+sum) n=(n+1)//2 if scale~=1 then n=(n*7+2)//4 end return -n end
 local function expo(sq,cs,f,m) local wm=WM[sq] return (wm*cs*f+LM[sq]*(wm+3)*(P1[(m>>1)&511]+P2[(m>>10)&511]+P3[(m>>19)&255]))//8 end
 local function sums(F,Q,U,l0,n)
  F[0]=0 Q[0]=0
  for b=0,n-1 do local u=U[l0+b] local h=1<<b local v=u*VAL[l0+b] for i=0,h-1 do F[h+i]=F[i]+u Q[h+i]=Q[i]+v end end end
 function P.load(b,X,V,rack,margin,bag)
  B=b local U={} for l=0,26 do U[l]=DIST[l]-rack[l] end
  local un=0
  for i=0,224 do local t=b[i] if t~=0 then if t>127 then t=0 end U[t]=U[t]-1 end end
  for l=0,26 do un=un+U[l] end
  sums(F1,P1,U,1,9) sums(F2,P2,U,10,9) sums(F3,P3,U,19,8)
  local bg=un-7 scale=PAT.scale[bg>=55 and 1 or bg>=30 and 2 or 3]
  ubag,ubase=bag,margin
  RF={{},{}}
  for l=0,29 do if l&7==0 then P.tick() end local xs,xv=X[l//15],V[l//15] local tr=TRI[l]
   for q=l*17+1,l*17+15 do local sq=SQ[q] local t=b[sq] local k=0
    if t~=0 then k=1 LE[q]=t VL[q]=t<128 and VAL[t] or 0
    else local m=xs[sq]
     if m==0 then k=3 elseif m~=TRIV then k=2 local f=flex(m) VL[q]=f if tr then EX[q]=expo(sq,xv[sq],f,m) end end end
    KD[q]=k WK[q]=k end end
  for d=0,1 do local t=LS[d] for i=0,15 do t[i]=0 end end
  local BS={[0]={},{}} for i=0,15 do BS[0][i]=0 BS[1][i]=0 end
  total,np=0,0
  for u=1,nu do local g,l=UG[u],UL[u] if u&15==0 then P.tick() end
   lost=LS[l//15]
   local p if g<5 then p=walk(UQ[u],g) else p=window(UQ[u],UH[u],g) end
   UP[u]=p ULO[u]=(xlo-1)%17 UHI[u]=(xhi-1)%17
   if p~=0 then total=total+p
    local i=np+1 while i>1 and UP[ORD[i-1]]>p do ORD[i]=ORD[i-1] i=i-1 end ORD[i]=u np=np+1
    local t,n=BS[l//15],l%15 local a=n>0 and n-1 or 0 t[a]=t[a]+p a=n+2 if a<15 then t[a]=t[a]-p end end
  end
  lost=nil
  P.pre=comb(np>0 and UP[ORD[1]] or 0,total)
  -- most any play along a line can get back
  for d=0,1 do local s,bs,ls=0,BS[d],LS[1-d]
   for n=0,14 do s=s+bs[n]+ls[n] local wo=0 if n&3==0 then P.tick() end
    for i=1,np do local u=ORD[i] local l=UL[u] local hit
     if l//15==d then l=l%15-n hit=l>=-1 and l<=1 else hit=ULO[u]<=n and n<=UHI[u] end
     if not hit then wo=UP[u] break end end
    LB[d][n]=comb(wo,total-s) end end
 end
 function P.util(pl,sc)
  local b=ubag-pl if b<0 then b=0 elseif b>PAT.utilbag then b=PAT.utilbag end
  local m=ubase+sc if m<-600 then m=-600 elseif m>600 then m=600 end
  return UT[b*1201+m+600] end
 function P.utilat(b,m) if b>PAT.utilbag then b=PAT.utilbag end if m<-600 then m=-600 elseif m>600 then m=600 end return UT[b*1201+m+600] end
 -- largest utility of a play of pl tiles scoring up to mx
 function P.utilmax(pl,mx)
  local b=ubag-pl if b<0 then b=0 elseif b>PAT.utilbag then b=PAT.utilbag end
  local a,z=ubase,ubase+mx if a<-600 then a=-600 elseif a>600 then a=600 end if z>600 then z=600 elseif z<-600 then z=-600 end
  local v=-1e9 b=b*1201+600 for i=b+a,b+z do local x=UT[i] if x>v then v=x end end return v end
 local function fresh(sq,d,p)      -- cross set and score of an empty square beside a new tile
  local up=p>0 and B[sq-d] or 0 local dn=p<14 and B[sq+d] or 0
  if (up==0)~=(dn==0) then
   local far if up~=0 then far=p>1 and B[sq-2*d] or 0 else far=p<13 and B[sq+2*d] or 0 end
   if far==0 then local t,l=ONE[up~=0 and 1 or 2],(up+dn)&31 local m=t[l]
    if not m then m=cross(B,sq,d,p) t[l]=m end
    return m,up+dn<128 and VAL[l] or 0 end end
  return cross(B,sq,d,p) end
 local SI,SK2,SW,SV,SE,SL,SF={},{},{},{},{},{},{} local ns=0
 local function save(q) ns=ns+1 SI[ns]=q SK2[ns]=KD[q] SW[ns]=WK[q] SV[ns]=VL[q] SE[ns]=EX[q] SL[ns]=LE[q] SF[ns]=FR[q] end
 local function hookat(q,d) local sq,l=SQ[q],(q-1)//17
  save(q)
  local m,cs if l<15 then m,cs=fresh(sq,15,l) else m,cs=fresh(sq,1,l-15) end
  if m==0 then KD[q]=3 else KD[q]=2 local f=flex(m) VL[q]=f if TRI[l] then EX[q]=expo(sq,cs,f,m) end end
  if WK[q]~=3 then WK[q]=2 end end
 local function cover(q,t) save(q) KD[q]=1 WK[q]=1 LE[q]=t VL[q]=t<128 and VAL[t] or 0 FR[q]=true end
 -- the term for W[c0..c1] (0 = tile already there) along line n of direction d,
 -- exact when it is at least floor
 local AL={}
 function P.term(d,n,c0,c1,W,floor)
  stamp=stamp+1 P.calls=(P.calls or 0)+1
  local sum,na=total,0
  local od=d*15
  for l=od+(n>0 and n-1 or 0),od+(n<14 and n+1 or 14) do na=na+1 AL[na]=l local t=LU[l] for i=1,#t do local u=t[i] if ULO[u]<=c1 and UHI[u]>=c0 then ST[u]=stamp sum=sum-UP[u] end end end
  od=15-od
  for l=od+(c0>0 and c0-1 or 0),od+(c1<14 and c1+1 or 14) do na=na+1 AL[na]=l local t=LU[l] for i=1,#t do local u=t[i] if ULO[u]<=n and UHI[u]>=n then ST[u]=stamp sum=sum-UP[u] end end end
  local wo=0 for i=1,np do local u=ORD[i] if ST[u]~=stamp then wo=UP[u] break end end
  local r=comb(wo,sum) if r<floor then return r end
  P.full=(P.full or 0)+1
  local s,o=1,n*15 if d==1 then s,o=15,n end
  for c=c0,c1 do if W[c]~=0 then B[o+c*s]=W[c] end end
  local mine=d*15+n
  for i=1,na do local l=AL[i] local chg=false
   if l//15==d then
    if l==mine then for c=c0,c1 do if W[c]~=0 then cover(l*17+c+1,W[c]) chg=true end end
    else for c=c0,c1 do if W[c]~=0 and KD[l*17+c+1]~=1 then hookat(l*17+c+1) chg=true end end end
   else local c=l%15 local q=l*17+n+1
    if c<c0 then if W[c0]~=0 and KD[q]~=1 then hookat(q) chg=true end
    elseif c>c1 then if W[c1]~=0 and KD[q]~=1 then hookat(q) chg=true end
    elseif W[c]~=0 then cover(q,W[c]) chg=true end end
   local t=LU[l]
   for j=1,#t do local u=t[j] if ST[u]==stamp then local p=UP[u]
     if chg then local g=UG[u] if g<5 then p=walk(UQ[u],g) else p=window(UQ[u],UH[u],g) end end
     sum=sum+p if p<wo then wo=p end end end
   for j=ns,1,-1 do local q=SI[j] KD[q]=SK2[j] WK[q]=SW[j] VL[q]=SV[j] EX[q]=SE[j] LE[q]=SL[j] FR[q]=SF[j] end ns=0
   r=comb(wo,sum) if r<floor then break end
  end
  for c=c0,c1 do if W[c]~=0 then B[o+c*s]=0 end end
  return r
 end
 return P
end
