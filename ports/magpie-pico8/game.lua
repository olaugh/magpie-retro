-- rules
function is(s) return count(split(s),md)>0 end
function pts(r) local s=0 for t in all(tl(r)) do s+=va[t] end return s end
function refill(r) while(#bag>0 and #tl(r)<7)r[del(bag,rnd(bag))]+=1 end
function sq(m,i) i+=m.c-1 return m.d>0 and i*15+m.r or m.r*15+i end
function place(m)
 new={}
 for i,t in pairs(m.t) do
  if(t>0)b[sq(m,i)]=t new[sq(m,i)]=7
 end
end
function clr() b,new,pl=cp(_,224),{},{} end
function ex() setrack() go2"exch" end
function setrack(r) sl,pl,od={},{},{} for t in all(tl(r or rk[1])) do add(sl,{t=t}) end end
function go2(m) md,msg,si=m,nil,1 end
function newgame()
 clr()
 bag,rk,sc,hist,zero,wt,over=tl(dist),{cp(),cp()},{0,0},{},0,90
 ck=split(split("1500,1500 600,600 300,300 120,120"," ")[op[2]])
 repeat dr={rnd(bag),rnd(bag)} until dr[1]~=dr[2]
 tn=dr[1]<dr[2] and 1 or 2
 foreach(rk,refill)
 setrack()
 go2"first"
end
function nextturn()
 local me=op[1]<2
 setrack(rk[me and 1 or tn])
 if over then go2"over"
 elseif me and tn<2 then
  crosses()
  cq,cd=112,0
  if(not free(cq))nxt(1)
  go2"play"
 else
  think(function() L=choose() end)
  go2"think"
 end
end
function think(f) sdone,el,lim,real,co=0,0,nil,st(),cocreate(f) end
-- the whole position: magpie plays on from a copy of it, then puts it back
function st() return {b,rk,sc,bag,tn,zero,over,new,hist} end
function set(t) b,rk,sc,bag,tn,zero,over,new,hist=unpack(t) end
function bs(w) -- the w best plays now, or a pass
 local l=search(rk[tn],#bag,pts(rk[3-tn]),sc[tn]-sc[3-tn],w)
 if(#l<1)add(l,{0,u={}})
 return l
end
-- the lead at the end after play m, both sides then playing statically; k: answers to m to try
function ahead(m,k)
 local s,p,v=st(),tn,999
 b,rk,sc,bag,hist=cp(b,224),{cp(rk[1]),cp(rk[2])},{unpack(sc)},{unpack(bag)},{}
 commit(m)
 if over then v=sc[p]-sc[3-p] v+=sgn(v)*20 -- a win is worth 40 points more than a loss
 else for n in all(bs(k)) do v=min(v,-ahead(n,1)) end end
 set(s)
 return v
end
-- with at most 5 tiles in the bag: play on from each of the best plays, once for each tile that may come next.
-- the static rating counts as one round for each tile in the bag
function choose()
 local nb,o,s,l,un=#bag,3-tn,st(),bs(#bag<3 and 16 or 9),cp(rk[3-tn])
 for t in all(bag) do un[t]+=1 end
 local pool=tl(un)
 if nb<6 then
  lim=ck[tn]/4
  local ld=sc[tn]-sc[o]
  for j=1,nb>0 and #pool or 1 do
   local n={}
   if nb>0 then
    rk,bag={rk[1],rk[2]},{}
    rk[o]=cp(un)
    for i=1,nb do
     local t=pool[(i+j)*7%#pool+1]
     rk[o][t]-=1 add(bag,t)
    end
   end
   for m in all(l) do
    m.v=(m.v or nb*m[1])+ahead(m,nb<1 and 3 or 1)-ld-sgn(ld)*20
    m[1]=m.v/(j+nb)
    ins(n,m)
    if(el>lim)break
   end
   set(s)
   if(j>1 and #n<#l)break
   l=n
   while(#l>9-nb)deli(l)
  end
 end
 return l
end
function commit(m)
 local r,z,s=rk[tn],rk[3-tn],m.sc or 0
 add(hist,{m=m,p=tn,rk=cp(r),bag=#bag,opp=pts(z),ld=sc[tn]-sc[3-tn]})
 for t in all(m.u) do r[t]-=1 end
 place(m)
 refill(r)
 if(not m.t)for t in all(m.u) do add(bag,t) end
 sc[tn]+=s
 zero=s>0 and 0 or zero+1
 if(#tl(r)<1)over=1 sc[tn]+=2*pts(z)
 for p=1,2 do
  if(zero>5)over=1 sc[p]-=pts(rk[p])
  if(over)sc[p]+=min(ck[p]\60)*10
 end
 tn=3-tn
end
-- the tiles put down: a play, and what is wrong with it
function judge()
 local n,q0,q1=0,999,0
 for q in pairs(pl) do n+=1 q0=min(q0,q) q1=max(q1,q) end
 if(n<1)return
 local d,st,c,r=(q1-q0>14 or n<2 and vv[1][q0]<0) and 1 or 0,1,q0%15,q0\15
 if(d>0)c,r,st=r,c,15
 while(c>0 and b[q0-st]>0)c-=1 q0-=st
 local m,main,mul,crs,e,u,bad={d=d,r=r,c=c,pl=n,t={},u={}},0,1,0,root
 while c<15 do
  local p,t=pl[q0],b[q0]
  if p then
   n-=1
   t=p
   add(m.u,t>26 and 0 or t)
   local x,v=vv[d][q0],va[t]*lm[q0]
   main+=v mul*=wm[q0]
   if(x>=0)crs+=(x+v)*wm[q0] u=1
   if(xx[d][q0]&bit[t&31]==0)bad=1
   if(b[112]<1 and q0==112)u=1
  elseif t<1 then break
  else main+=va[t] u=1 end
  add(m.t,p or 0)
  e=step(e,t&31)
  m.c1=c
  c+=1 q0+=st
 end
 if(n>0)return _,"put them in one line"
 if(not u or #m.t<2)return _,b[112]<1 and "cover the center" or "touch a word"
 m.sc=main*mul+crs+(m.pl>6 and 50 or 0)
 return m,op[3]<2 and (bad and "cross word is not valid" or e&32==0 and "not a word")
end
function tryplay()
 local m,why=judge()
 msg=why
 if(m and not why)commit(m) nextturn()
end
-- placing
function free(q) return b[q]<1 and not pl[q] end
function nxt(s) -- cursor to the next free square; s: which way
 local q,st=cq,(cd>0 and 15 or 1)*s
 repeat
  q+=st
  if(not b[q])return
 until free(q)
 cq=q
end
function put(i,t)
 if(not free(cq))nxt(1)
 if(free(cq))pl[cq],sl[i].q=t,cq add(od,i) nxt(1)
 md="place" sel(0)
end
function click(i)
 local s=sl[i]
 if(not s or s.q)return
 if md=="exch" then s.up=not s.up
 elseif s.t<1 then bi,bl,md=i,1,"blank"
 else put(i,s.t) end
end
function sel(d) -- rack selection moves past used tiles; 8 is the button
 repeat
  si=(si+d-1)%8+1
  if(d==0)d=1
 until si>7 or sl[si] and not sl[si].q
end
function back()
 si=deli(od)
 if(not si)go2"play" return
 local s=sl[si]
 cq=s.q pl[cq]=nil s.q=nil
end
function shuffle()
 setrack()
 local o=sl
 sl={}
 while(#o>0)add(sl,del(o,rnd(o)))
end
function ups() -- tiles to exchange, tiles to keep
 local u,k={},{}
 for s in all(sl) do add(s.up and u or k,s.t) end
 return u,k
end
function doex()
 local u=ups()
 if(#u>0 and #bag<7)msg="under 7 in the bag" return
 commit{u=u,ex=#u>0}
 nextturn()
end
function key(m) return m.t and m.r.." "..m.c..chr(unpack(m.t)) or one(m[1]) end
function review(i)
 rv,L=mid(1,i,#hist)
 local h=hist[rv]
 local m=h.m
 clr()
 for j=1,rv-1 do place(hist[j].m) end
 setrack(h.rk)
 think(function()
  local l=search(h.rk,h.bag,h.opp,h.ld,8)
  m[1],me=rateplay(m)
  for x in all(l) do if(key(x)==key(m))me=x end
  if(not me)me=m add(l,m)
  lost,L=l[1][1]-m[1],l
 end)
 go2"rev"
end
-- drawing
function ch(o,t,x,y,c) return print("\14"..chr(t%32+o),x,y,c) end -- 64 big, 96 for words, 160 for the small board
function tile(x,y,t,c,h) -- h: tall tile for the narrow rack
 local w,v,k,h=h and 7 or 11,va[t],t>26 and 9 or 4,h or 11
 rectfill(x,y,x+w+1,y+h+1,3)
 rectfill(x,y,x+w,y+h,c)
 ch(64,t,x+1,y+1,k)
 print("\14"..v,x+w-(v==1 and 1 or v>9 and 5 or 3),y+h-5,k)
end
function lab(i,x,y,j) -- column letter i, row number j
 print(chr(97+i),x,0,2)
 print("\14"..j+1,split"5,3,3,3,3,3,3,3,3,1,3,1,1,1,1"[j+1],y)
end
function rp(s,x,y,c) print(s,x-#tostr(s)*4,y,c) end
function word(m,x,y,c)
 for i,t in ipairs(m.t) do
  x=ch(96,t>0 and t or b[sq(m,i)],x,y,t<1 and 2 or t>26 and 8 or c)
 end
 return x
end
function lets(l,x,y,c) for t in all(l) do x=ch(96,t,x,y,c) end end
function crd(m) return m.d>0 and chr(97+m.r)..m.c+1 or m.r+1 ..chr(97+m.c) end
function mvt(m) return m.t and "+"..m.sc or m.ex and "exch" or "pass" end
function nm(p) return op[1]>1 and "\14mg\15"..p or p<2 and "\14you\15" or "\14mag\15" end -- names in our own letters: the m is readable
function one(v) v=flr(v*10+.5)/10 return v%1==0 and v..".0" or v end
function players(x,y,w)
 for p=1,2 do
  local c,a=p==tn and 10 or 6,abs(ck[p])
  if(p==tn)rectfill(x-2,y-1,127,y+5,1)
  print(nm(p),x,y,c)
  rp(sc[p],x+w,y,c)
  if(op[2]<4)rp((ck[p]<0 and "-" or "")..a\60 ..":"..sub("0"..a%60,-2),128,y,c)
  y+=8
 end
end
function rack(y,w,h)
 for i,s in ipairs(sl) do
  if(not s.q)tile(i*w-w,s.up and y-3 or y,s.t,si==i and is"exch,place" and 10 or 15,h)
 end
end
function rows(t,v) -- a menu
 local y=46
 for i,s in ipairs(split(t)) do
  local c=i==si and 10 or 6
  if(i==si)rectfill(10,y-2,108,y+6,1)
  print(s,14,y,c)
  if(v and i>1)rp(split(v[i-1])[op[i-1]],107,y,c)
  y+=11
 end
end
function lst(t,s,r) -- the choices for rack r
 print(t,1,1,7) rp(s,128,1,2)
 line(0,8,127,8,1)
 for i,m in ipairs(L or {}) do
  local y,x,c,k=4+i*8,15,6,left(m,r)
  if(m==me)c=10 rectfill(0,y-1,127,y+5,1)
  if m.t then
   print(crd(m),1,y,c) x=word(m,x,y,c) rp(m.sc,106,y,c)
   if(x+#k*5<92)lets(k,max(x+4,61),y,2)
  else lets(m.u,print(mvt(m).." ",x,y,c),y,c) end
  rp(one(m[1]),128,y,c)
 end
end
function curs(x,y,w)
 rect(x,y,x+w,y+w,10)
 print(cd>0 and "\14<" or "\14>",x+w\2-1,y+w\2-1)
end
function paint()
 cls()
 wide=true
 if md=="menu" then
  for i=1,6 do tile(12+i*13,14,ord("magpie",i)-96,15) end
  print"\^jl7\+gi\f2nwl23"
  rows("new game,players,clock,check words,rack order",on)
 elseif md=="place" then
  -- the view stays while a word goes down, as long as the cursor is in it
  local x,y=cq%15,cq\15
  if(#od<2)zc,zr=mid(x-3,7),mid(y-3,8)
  zc,zr=mid(x-7,zc,x),mid(y-6,zr,y)
  for i=0,55 do
   local c,r=i%8,i\8
   local q,x,y=(r+zr)*15+c+zc,9+c*14,7+r*14
   lab(c+zc,x+5,y+2,r+zr)
   local t=pl[q] or b[q]
   if t>0 then tile(x,y,t,pl[q] and 10 or new[q] or 15) else rectfill(x,y,x+12,y+12,sqc[lay[q]+1]) end
   if(q==cq and t<1)curs(x-1,y-1,14)
  end
  local m=judge()
  if msg then print(msg,1,107,8)
  elseif m then print(m.sc,word(m,print(crd(m).." ",1,107,10),107,10)+3,107,10) end
  rack(115,14)
  if(si>7)rectfill(98,105,127,113,1)
 elseif lw and md=="show" then
  lst("magpie "..tn.." plays",#bag.." bag",rk[tn])
  players(2,88,56) rack(110,10,14)
 elseif lw and md=="rev" then
  lst(nm(hist[rv].p).." move "..rv.." of "..#hist,L and "lost "..one(lost) or "...",hist[rv].rk)
  rack(110,10,14)
 else
  wide=false
  for q=0,224 do
   local x,y,t=7+q%15*7,6+q\15*7,pl[q] or b[q]
   lab(q%15,x+1,y,q\15)
   rectfill(x,y,x+5,y+5,t<1 and sqc[lay[q]+1] or pl[q] and 10 or new[q] or 15)
   if(t>0)print("\14\159",x,y,3) ch(160,t,x,y,t>26 and 9 or 4)
  end
  print("\14"..#bag.."\n\f2\015bag",115,8,6)
  local h=hist[#hist]
  if(h and md~="rev")print(nm(h.p),113,26,2) rp(mvt(h.m),128,33,6) if(h.m.ex)print(#h.m.u,119,40)
  rack(112,10,14)
  players(72,114,32)
  if(md=="play")print"\^jsc\+gg\fayour\^jsd\+giturn" curs(6+cq%15*7,5+cq\15*7,7) if(msg)print(msg,8,0,8)
  if(md=="think")print"\^jsc\+hg\f6\14mag\^jsd\+hipie"
  if is"first,exch,blank,pop,over" then
   local y=md=="over" and 48 or 90 rectfill(8,28,110,y,0) rect(8,28,110,y,6)
   if md=="first" then
    print("draw for first\n\n\n \f6"..nm(1).."\n\n \n "..nm(2),14,34,7)
    for p=1,2 do tile(60,31+p*18,dr[p],15) end
    print(nm(tn).." first",18,83,10)
   elseif md=="exch" then
    print"\^j38\+ii\f7exchange\^j3b\+ii\f2exch\^j3d\+igkeep"
    local u,k=ups()
    lets(u,36,46,10) lets(k,36,52,6)
    if(msg)print(msg,14,81,8)
    rectfill(14,67,60,77,si>7 and 10 or 1)
    print(#u>0 and "exchange "..#u or "pass",18,70,si>7 and 0 or 6)
   elseif md=="blank" then
    print"\^j38\+ii\f7the blank is\^j9e\+ii\f6⬅️     ➡️"
    tile(54,53,bl+32,15)
   elseif md=="pop" then rows("exchange,shuffle,leave game")
   else
    local d=sc[1]-sc[2]
    print(d==0 and "a tie" or "winner: "..nm(d>0 and 1 or 2).." +"..abs(d),24,36,10)
   end
  end
 end
 -- hints
 print(hs[md..si\8 ..tostr(wide)])
end
-- input
function pick(d)
 if md=="pop" then
  ({ex,function() shuffle() go2"play" end,menu})[si]()
 elseif si>1 then
  op[si-1]=(op[si-1]-1+(d or 1))%#split(on[si-1])+1
  dset(si-1,op[si-1])
 else newgame() end
end
function menu() tn,co=0 go2"menu" end
function act() if(si<8)click(si) elseif md=="exch" then doex() else tryplay() end
function esc() setrack() go2"play" end
function flip2() lw=not lw end
xb={menu=pick,pop=pick,first=nextturn,play=function() md="place" si=1 sel(0) end,place=act,exch=act,
 blank=function() put(bi,bl+32) end,show=function() pz=not pz end,over=function() lw=true review(1) end,rev=function() review(rv+1) end}
ob={play=function() go2"pop" end,place=back,blank=function() md="place" end,show=flip2,over=menu,exch=esc,pop=esc,
 rev=function() if(lw)flip2() else menu() end}
function press(f) f=f[md] if(f)f() end
function typed(l)
 if(md=="blank")put(bi,l+32) return
 local function f(t) for i,s in pairs(sl) do if(s.t==t and not s.q and not s.up)return i end end
 local i,j=f(l),f(0)
 if i then click(i) elseif j and md~="exch" then put(j,l+32)
 else msg="you have no "..chr(l+96) end
end
function mouse(x,y)
 if x>111 and not wide or wide and x>98 and y>104 then
  if(y<(wide and 117 or 90))press(xb) else press(ob)
 elseif is"menu,pop" then
  y=y\11-3
  if(y>0 and y<(md=="pop" and 4 or 6))si=y pick()
 elseif y>111 then click(x\(wide and 14 or 10)+1)
 elseif md=="exch" and y>66 then doex()
 elseif y>6 and x>8 and is"play,place" then
  local q=wide and ((y-7)\14+zr)*15+(x-9)\14+zc or (y-6)\7*15+(x-7)\7
  if(free(q))if(q==cq)cd=1-cd else cq=q
 end
end
function _update()
 local d=(stat(95)-ls)%60
 ls+=d el+=d
 local tx=is"play,place,exch,blank"
 -- whole seconds; a long gap means the machine slept
 if(d>0 and d<10 and (tx or is"think,pop") and op[2]<4)ck[tn]-=d dirty=true
 local kb
 for s in all(split"6,16,17,25,27,29") do kb=kb or tx and stat(28,s) end
 if(stat(30))poke(0x5f30,1)
 local z=btnp()%16+1
 local dx,dy,kc=split"0,-1,1,0,0,-1,1,0,0,-1,1,0,0,-1,1,0"[z],split"0,0,0,0,-1,-1,-1,-1,1,1,1,1,0,0,0,0"[z],stat(31)
 local x,o,e,mb=btnp(5) and not kb,btnp(4) and not kb or kc=="\8",kc=="\r",stat(34)&1
 if(kc~="" or btnp()>0 or mb>om)dirty=true msg=nil
 if(mb>om)mouse(stat(32),stat(33))
 om=mb
 if e then if(is"play,place,exch")si=8 act() else x=true
 elseif tx then
  if kc=="\t" then shuffle()
  elseif kc==" " then cd=1-cd
  elseif kc=="-" then ex()
  elseif kc>="a" and kc<="z" then typed(ord(kc)-96) end
 end
 if x then press(xb) elseif o then press(ob)
 elseif dx~=0 or dy~=0 then
  if is"menu,pop" then
   si=(si-1+dy)%(md=="pop" and 3 or 5)+1
   if(dx~=0 and md=="menu" and si>1)pick(dx)
  elseif md=="play" then cd=dx~=0 and 0 or 1 nxt(dx+dy)
  elseif md=="place" and dx==0 then cd=1-cd
  elseif is"exch,place" then sel(dx~=0 and dx or dy)
  elseif md=="blank" then bl=(bl-1+dx-dy)%26+1
  elseif md=="rev" then review(rv+dx) end
 end
 if(md=="first" and op[1]>1 or md=="show" and not pz)wt-=1
 if wt<0 then
  wt,dirty=90,true
  if(md=="show")pl={} commit(L[1])
  nextturn()
 end
 if co then
  assert(coresume(co))
  if costatus(co)=="dead" then
   co,dirty=_,true
   if md=="think" then
    local m=L[1]
    if op[1]>1 then
     me=m go2"show"
     for i,t in pairs(m.t) do if(t>0)pl[sq(m,i)]=t end
    else commit(m) nextturn() end
   end
  end
 end
end
function tick()
 if(co and stat(1)>.8)local s=st() set(real) yield() set(s)
end
function _draw()
 if(dirty)dirty=false paint() memcpy(0x2000,0x6000,0x2000)
 memcpy(0x6000,0x2000,0x2000)
 if(md=="think")rect(112,64,127,67,1) rectfill(113,65,113+13*sdone,66,10)
 if(stat(32)>0)print("\14!",stat(32),stat(33),7)
end
function _init()
 cartdata"magpie_nwl23"
 poke(0x5f2d,1)
 memcpy(0x5600,0,0x800)
 pal(split"1,13,134,128,133,6,7,8,136,10,141,12,140,14,15",1)
 pal(0,129,1)
 print"\^c0\^jcf\+ig\f2loading"
 loaddata()
 op,sqc,ls,om,wt,lw,dirty,el,on={},split"1,8,14,13,12",stat(95),0,90,true,true,0,{"you v magpie,magpie v magpie","25 minutes,10 minutes,5 minutes,none","yes,no","alphabet,vowels first"}
 -- hints: one string for each mode, 1 when on the button, and whether the view is wide
 hs={} for s in all(split("think0false~\0|menu0true~\^jpq\+gj\f6❎\^jrq\+ij\f2ok\0|first0false~\^jtj\+gg\f6❎\^juk\+gj\f2go\0|play0false~\^jtj\+gg\f6❎\^jsk\+gj\f2play\^jtn\+gj\f6🅾️\^jsp\+gi\f2menu\0|play1false~\^jtj\+gg\f6❎\^jsk\+gj\f2play\^jtn\+gj\f6🅾️\^jsp\+gi\f2menu\0|place0true~\^jpq\+gj\f6❎\^jrq\+ij\f2put\^jpu\+gg\f6🅾️\^jru\+ig\f2back\0|place1true~\^jpq\+gj\f6❎\^jrq\+ij\f2ok\^jpu\+gg\f6🅾️\^jru\+ig\f2back\0|exch0false~\^jtj\+gg\f6❎\^jsk\+gj\f2pick\^jtn\+gj\f6🅾️\^jsp\+gi\f2back\0|exch1false~\^jtj\+gg\f6❎\^juk\+gj\f2ok\^jtn\+gj\f6🅾️\^jsp\+gi\f2back\0|blank0false~\^jtj\+gg\f6❎\^juk\+gj\f2ok\^jtn\+gj\f6🅾️\^jsp\+gi\f2back\0|pop0false~\^jtj\+gg\f6❎\^juk\+gj\f2ok\^jtn\+gj\f6🅾️\^jsp\+gi\f2back\0|show0false~\^jtj\+gg\f6❎\^jsk\+gj\f2wait\^jtn\+gj\f6🅾️\^jsp\+gi\f2view\0|show0true~\^jpq\+gj\f6❎\^jrq\+ij\f2wait\^jpu\+gg\f6🅾️\^jru\+ig\f2view\0|rev0false~\^jtj\+gg\f6❎\^jsk\+gj\f2next\^jtn\+gj\f6🅾️\^jsp\+gi\f2view\0|rev0true~\^jpq\+gj\f6❎\^jrq\+ij\f2next\^jpu\+gg\f6🅾️\^jru\+ig\f2view\0|over0false~\^jtj\+gg\f6❎\^jsk\+gj\f2look\^jtn\+gj\f6🅾️\^jsp\+gi\f2menu\0","|")) do local m,t=unpack(split(s,"~")) hs[m]=t end
 for i=1,4 do op[i]=max(1,dget(i)) end
 menu()
end
