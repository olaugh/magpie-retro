-- menu, turns, input and review
local E
LEX=LEX or "NWL23"
local SAVE=LEX=="NWL23" and "/appdata/magpie.pod" or "/appdata/magpie_"..LEX:lower()..".pod"
local opt={mode=1,mins=25,check=1,order=1}
local MODES={"YOU AND MAGPIE","MAGPIE AND MAGPIE"}
local MINS={5,10,25,0}
local mode="load"          -- load menu first play think exch blank leave over review show
local g,saved
local dirty=true
local msg,msgbad
local now,frames,wait=0,0,0
local N,slot,order,cur={},{},{},nil      -- new tiles by square, rack slots, order placed, cursor
local pick={}                            -- slots marked to exchange
local drag,mx,my,mb,pressx,pressy
local co,result,list
local sel=1                              -- menu line
local rev,showlist,paused=1,true,false
local pend                               -- square waiting for a blank's letter
local hot={}                             -- places to click this frame
local newsq={}
local limit=.85
local human=1
local function names(p) if opt.mode==2 then return "MAGPIE "..p end return p==human and "YOU" or "MAGPIE" end
local function tick() if stat(1)>limit then yield() end end
local function vowels() return opt.order==2 end
local function persist() local s if g and not g.over and opt.mode==1 then local r=g.rng g.rng=nil s=unpod(pod(g)) g.rng=r end store(SAVE,{opt=opt,game=s}) saved=s end
local function rng(n) return 1+flr(rnd(n)) end
local function setrack(p)
 slot={} local s=letters(g.R[p],vowels()) for i=1,#s do local c=sub(s,i,i) slot[i]={l=c=="?" and 0 or ord(c)-64} end
 N={} order={} pick={} end
local function repaint() paintboard(g.B,newsq) dirty=true end
local function lastplay() newsq={} for i=#g.hist,1,-1 do local h=g.hist[i] if h.kind=="play" then local m=h.m local st=m.d==0 and 1 or 15 for j=0,m.len-1 do if m.t[j]~=0 then newsq[m.r*15+m.c+j*st]=true end end return elseif h.kind=="ex" or h.kind=="pass" then return end end end
local function startthink(want) list=nil result=nil mode="think"
 co=cocreate(function() result,list=choose(E,g,want) end) end
local function defcursor() cur={sq=112,d=0} if g.B[112]~=0 then cur=nil end end
local function nextturn()
 dirty=true msg=nil lastplay() repaint()
 if g.over then mode="over" persist() if opt.mode==1 then setrack(human) end return end
 if opt.mode==1 and g.turn==human then setrack(human) if not cur then defcursor() end mode="play" cur=nil defcursor()
 else if opt.mode==2 then setrack(g.turn) elseif #slot~=count(g.R[human]) then setrack(human) end
  startthink(opt.mode==2 and 9 or 1) end end
local function begin()
 g=newgame(opt.mins,rng) drawfirst(g) refill(g,1) refill(g,2) newsq={} repaint() slot={} mode="first" wait=0 msg=nil
 if opt.mode==2 then wait=60 end end
local function resume() g=saved g.rng=rng mode="play" if g.turn~=human then setrack(human) end nextturn() end
local function say(s,bad) msg,msgbad=s,bad dirty=true end
-- placing tiles
local function take(sq) local i for j=1,#slot do if slot[j].sq==sq then i=j end end if not i then return end
 slot[i].sq=nil N[sq]=nil for j=1,#order do if order[j]==sq then deli(order,j) break end end dirty=true msg=nil return i end
local function put(i,sq,t) slot[i].sq=sq N[sq]=t add(order,sq) dirty=true msg=nil end
local function free(sq) return g.B[sq]==0 and not N[sq] end
local function advance(k) if not cur then return end local st=cur.d==0 and 1 or 15 local s=cur.sq
 while true do if (cur.d==0 and (k>0 and s%15==14 or k<0 and s%15==0)) or s+st*k<0 or s+st*k>224 then return false end s=s+st*k if free(s) then cur.sq=s return true end end end
local function typeletter(l) if not cur then say("CLICK A SQUARE OR USE THE ARROWS") return end
 if not free(cur.sq) and not advance(1) then return end
 local i if not key"shift" then for j=1,#slot do if slot[j].l==l and not slot[j].sq then i=j break end end end
 local t=l if not i then for j=1,#slot do if slot[j].l==0 and not slot[j].sq then i=j t=l+128 break end end end
 if not i then say("YOU HAVE NO "..chr(l+64)) return end
 put(i,cur.sq,t) advance(1) end
local function clearplay() while #order>0 do take(order[#order]) end end
local function finishplay(m) commit(g,m) N={} order={} setrack(human) cur=nil nextturn() if not g.over then persist() end end
local function tryplay()
 local m,why=makeplay(g,N) if not m then if why~="" then say(why,true) end return end
 if opt.check==1 then local w=badword(E,m) if w then say(w.." IS NOT A WORD",true) return end end
 finishplay(m) end
local function openexch() clearplay() pick={} mode="exch" dirty=true end
local function npick() local n=0 for i=1,7 do if pick[i] then n=n+1 end end return n end
local function doexch() local n=npick() local m if n==0 then m={pass=true} else m={ex=true,give=newcounts()} for i=1,7 do if pick[i] then m.give[slot[i].l]=m.give[slot[i].l]+1 end end end
 mode="play" pick={} finishplay(m) end
local function toggle(i) if slot[i] then if #g.bag<7 then say("FEWER THAN 7 TILES IN THE BAG",true) return end pick[i]=not pick[i] dirty=true end end
local function shuffle() for i=#slot,2,-1 do local j=rng(i) slot[i],slot[j]=slot[j],slot[i] end dirty=true end
local function menu() mode="menu" sel=1 drag=nil dirty=true co=nil end
local reviewat
local function openreview() rev=1 reviewat() end
function reviewat() local h=g.hist[rev] mode="review" msg=nil dirty=true list=nil co=nil N={} order={} cur=nil
 local B=boardat(g,rev) newsq={} paintboard(B,newsq)
 rev_b=B
 if h.kind=="play" or h.kind=="ex" or h.kind=="pass" then
  slot={} local s=letters(h.rack,vowels()) for i=1,#s do local c=sub(s,i,i) slot[i]={l=c=="?" and 0 or ord(c)-64} end
  local m=h.m
  if h.kind=="play" then local st=m.d==0 and 1 or 15 for i=0,m.len-1 do if m.t[i]~=0 then N[m.r*15+m.c+i*st]=m.t[i] end end end
  co=cocreate(function() local X,V=E.crosses(B) local L=E.search(B,X,V,h.rack,h.bag,h.opp,h.lead,8)
   local mine for i=1,#L do local a=L[i]
    if a.ex then local k=E.kept(a) a.give={} local same=h.kind=="ex" for l=0,26 do a.give[l]=h.rack[l]-k[l] if same and a.give[l]~=h.m.give[l] then same=false end end a.mine=same
    elseif a.pass then a.mine=h.kind=="pass"
    elseif h.kind=="play" and a.r==m.r and a.c==m.c and (a.d==m.d or a.pl==1) and a.len==m.len then a.mine=true for j=0,a.len-1 do if a.t[j]~=m.t[j] then a.mine=false end end end
    a.keep=E.kept(a) if a.mine then mine=a end end
   if not mine then local a={r=m.r,c=m.c,d=m.d,len=m.len,t=m.t,pl=m.pl,score=m.score or 0,ex=m.ex,pass=m.pass,give=m.give,mine=true}
    if a.ex then a.eq=E.rateex(m.give) a.keep={} for l=0,26 do a.keep[l]=h.rack[l]-m.give[l] end
    else a.eq=E.rate(a) a.keep=E.kept(a) end
    L[#L+1]=a mine=a end
   list=L list.lost=L[1].eq-mine.eq list.b=B end)
 else slot={} end end
-- drawing
local function area(x,y,w,h,f) add(hot,{x,y,x+w,y+h,f}) end
-- pairs of words and what a click does; the last two pairs make the bottom line
local function hints(...) local n=select("#",...) local t={...} local rows=(n+3)\4
 for r=1,rows do local x,y=R0,251-(rows-r)*12
  for j=r*4-1,r*4-3,-2 do local s,f=t[j],t[j+1] if s then rprint(s,x,y,43) if f then area(x-tw(s)-2,y-3,tw(s)+4,11,f) end x=x-tw(s)-12 end end end end
local function rack(up) for i=1,7 do local x=L0+(i-1)*18 rectfill(x,216,x+14,230,33)
  local s=slot[i] if s and not s.sq and not (drag and drag.i==i and drag.on) then tile(x,(up and pick[i]) and 211 or 216,s.l,0) end end end
local function history()
 local n=#g.hist local a=max(1,n-8)
 for i=a,n do local h=g.hist[i] local y=83+(i-a)*12 local me=h.p==1 local c=me and 42 or 43
  print(opt.mode==2 and "M"..h.p or h.p==human and "YOU" or "MAG",L0,y,c)
  if h.at then print(h.at,L0+34,y,c) end
  local w=h.word if h.kind=="ex" then if opt.mode==1 and h.p~=human and not g.over then w="exch "..h.n else w="exch "..letters(h.give) end elseif h.kind=="out" then w=h.gain>0 and h.word or "left "..h.word elseif h.kind=="pass" then w="pass" elseif h.kind=="time" then w="over time" end
  wordprint(w,L0+62,y,c,me and 43 or 49)
  rprint((h.gain>=0 and "+" or "")..h.gain,L0+165,y,c) rprint(tostr(h.total),R0,y,c) end end
local function plays(L,B) for i=1,#L do local a=L[i] local y=83+(i-1)*12 local c=a.mine and 44 or 42
  local w=a.ex and "exch "..letters(a.give) or a.pass and "pass" or playtext(B,a)
  if a.r and not a.ex then print(coord(a),L0,y,c) end
  wordprint(w,L0+24,y,c,a.mine and 43 or 49)
  local k=a.keep and letters(a.keep) or "" if not a.ex and tw(k)+wordwidth(w)<96 then rprint(k,L0+128,y,43) end
  rprint(tostr(a.score),L0+152,y,c) rprint(eqstr(a.eq),R0,y,c) end end
local function menurows() local t={}
 if saved then add(t,{"CONTINUE",nil,resume}) end
 add(t,{"NEW GAME",nil,begin})
 add(t,{"PLAYERS",MODES[opt.mode],function(k) opt.mode=(opt.mode-1+k)%2+1 end})
 add(t,{"CLOCK",opt.mins>0 and opt.mins.." MINUTES EACH" or "NONE",function(k) local j=1 for i=1,4 do if MINS[i]==opt.mins then j=i end end opt.mins=MINS[(j-1+k)%4+1] end})
 add(t,{"CHECK WORDS",opt.check==1 and "YES" or "NO",function(k) opt.check=3-opt.check end})
 add(t,{"RACK ORDER",opt.order==1 and "ALPHABET" or "VOWELS FIRST",function(k) opt.order=3-opt.order end})
 return t end
local function pickmenu(i,k) local t=menurows() local r=t[i] if r then sel=i if r[2] then r[3](k) store(SAVE,{opt=opt,game=saved}) else if k==1 then r[3]() end end dirty=true end end
local function drawmenu() cls(32)
 local s="MAGPIE" for i=1,6 do tile(192+(i-1)*17,48,ord(s,i)-64,0) end
 rprint(LEX,293,68,43)
 local t=menurows() for i=1,#t do local y=94+(i-1)*20 local on=i==sel
  if on then rectfill(130,y-5,350,y+10,34) rectfill(130,y-5,132,y+10,44) end
  print(t[i][1],142,y,on and 44 or 42) if t[i][2] then rprint(t[i][2],340,y,on and 44 or 43) end
  area(130,y-5,220,15,function() pickmenu(i,1) end) end
 local h="arrows choose and change    ENTER start" print(h,240-tw(h)\2,240,43) end
local function drawblank() rectfill(L0,80,R0,192,33) print("THE BLANK IS",L0+6,86,42)
 for l=1,26 do local x,y=L0+8+(l-1)%9*21,100+(l-1)\9*22 tile(x,y,l+128,0) area(x,y,15,15,function() put(pend.i,pend.sq,l+128) if cur and cur.sq==pend.sq then advance(1) end mode="play" end) end end
local function drawexch() rectfill(L0,80,R0,192,33) print("EXCHANGE",L0+8,88,42)
 local a,b=newcounts(),newcounts() for i=1,#slot do local t=pick[i] and a or b t[slot[i].l]=t[slot[i].l]+1 end
 print("exch",L0+8,108,43) print(letters(a),L0+40,108,44) print("keep",L0+8,122,43) print(letters(b,vowels()),L0+40,122,42)
 local n=npick() button(n>0 and "EXCHANGE "..n or "PASS",L0+8,148,84,true) area(L0+8,148,84,14,doexch)
 local function no() mode="play" pick={} msg=nil dirty=true end button("CANCEL",L0+108,148,84) area(L0+108,148,84,14,no) end
function paint()
 hot={}
 if mode=="load" then cls(32) print("LOADING",222,130,43) return end
 if mode=="menu" then drawmenu() return end
 cls(32) drawboard()
 for sq,t in pairs(N) do tile(X0+sq%15*16,Y0+sq\15*16,t,2) end
 if mode=="play" and cur then if not free(cur.sq) then local s=cur.sq if not advance(1) then cur.sq=s end end if free(cur.sq) then cursor(cur.sq,cur.d) end end
 for p=1,2 do
  local sc,ck,on=g.score[p],g.clock[p],not g.over and mode~="first" and g.turn==p
  if mode=="review" then sc,ck,on=0,g.start,g.hist[rev].p==p for i=1,rev do local h=g.hist[i] if h.p==p then ck=h.clock if i<rev then sc=h.total end end end end
  box(p,names(p),sc,g.timed and ck,on) end
 local st,c="",44
 if mode=="play" or mode=="exch" or mode=="blank" then st="YOUR TURN"
 elseif mode=="think" then st=(opt.mode==2 and names(g.turn) or "MAGPIE").." IS THINKING" c=42
 elseif mode=="show" then st=names(g.turn).." PLAYS" c=42
 elseif mode=="leave" then st="LEAVE THE GAME?"
 elseif mode=="first" then st="DRAW FOR FIRST" c=42
 elseif mode=="over" then local a,b=g.score[1],g.score[2] st=a==b and "A TIE" or names(a>b and 1 or 2)..((a>b and names(1)=="YOU") and " WIN BY " or " WINS BY ")..abs(a-b)
 elseif mode=="review" then local h=g.hist[rev] st=names(h.p)..": MOVE "..rev.." OF "..#g.hist c=42 end
 print(st,L0,66,c)
 if mode=="review" then if list and list.lost then rprint(list.lost>0 and "lost "..eqstr(list.lost) or "best play",R0,66,list.lost>0 and 50 or 43) elseif co then rprint("...",R0,66,43) end
 elseif not g.over and mode~="first" then rprint((#g.bag).." in bag",R0,66,43) end
 line(L0,78,R0,78,34) line(L0,194,R0,194,34)
 if mode=="first" then
  for p=1,2 do local y=92+(p-1)*28 print(names(p),L0+8,y+4,42) tile(L0+90,y,g.drew[p],0) end
  print(names(g.turn)..(names(g.turn)=="YOU" and " GO FIRST" or " GOES FIRST"),L0+8,156,44)
 elseif mode=="exch" then drawexch() elseif mode=="blank" then drawblank()
 elseif mode=="review" then if list then plays(list,list.b) else local h=g.hist[rev] if not co then print(h.kind=="time" and "over time" or h.word,L0,83,42) rprint(tostr(h.gain),R0,83,42) end end
 elseif mode=="show" and showlist and list then plays(list,g.B)
 else history() end
 -- the line of the moment
 if msg then print(msg,L0,201,msgbad and 50 or 43)
 elseif mode=="think" and E.progress then rectfill(L0,203,R0,206,33) local w=(R0-L0)*min(1,result and 1 or E.progress) if w>=1 then rectfill(L0,203,L0+w,206,44) end
 elseif next(N) and mode~="review" then local m=makeplay(g,N) if m then local x=print(coord(m).." ",L0,201,44) wordprint(playtext(g.B,m),L0+tw(coord(m).." "),201,44,43) rprint(m.score.." points",R0,201,44) end
 end
 rack(mode=="exch")
 if mode=="play" then
  if #order>0 then hints("ENTER play",tryplay,"BKSP take back",function() take(order[#order]) end,"- exchange",openexch,"TAB shuffle",shuffle)
  else hints("arrows move",nil,"type a word",nil,"- exchange",openexch,"TAB shuffle",shuffle) end
 elseif mode=="exch" then hints("letters choose tiles",nil,nil,nil,"ENTER "..(npick()>0 and "exchange" or "pass"),doexch,"BKSP cancel",function() mode="play" pick={} msg=nil dirty=true end)
 elseif mode=="blank" then hints("type its letter",nil,"BKSP cancel",function() mode="play" dirty=true end)
 elseif mode=="first" then hints("ENTER start",function() nextturn() end)
 elseif mode=="leave" then hints("ENTER leave",menu,"BKSP stay",function() mode="play" dirty=true end)
 elseif mode=="over" then hints("ENTER review",openreview,"BKSP menu",menu)
 elseif mode=="review" then hints("LEFT RIGHT step",nil,nil,nil,"ENTER next",function() if rev<#g.hist then rev=rev+1 reviewat() end end,"BKSP menu",menu)
 elseif opt.mode==2 then hints("SPACE "..(paused and "go on" or "pause"),function() paused=not paused dirty=true end,"TAB "..(showlist and "history" or "plays"),function() showlist=not showlist dirty=true end,"BKSP menu",menu,nil,nil)
 elseif mode=="think" then hints("TAB shuffle",shuffle) end
 if drag and drag.on then tile(mx-7,my-7,drag.t,2) end
end
-- input
local function onkey(k)
 local up,down,le,ri=k=="up",k=="down",k=="left",k=="right"
 if mode=="menu" then local n=#menurows()
  if up then sel=(sel-2)%n+1 elseif down then sel=sel%n+1 elseif le then pickmenu(sel,-1) elseif ri or k=="enter" then pickmenu(sel,1) end dirty=true
 elseif mode=="first" then if k=="enter" or k=="space" then nextturn() end
 elseif mode=="play" then
  if k=="enter" then tryplay() elseif k=="tab" then shuffle() elseif k=="space" then if cur then cur.d=1-cur.d dirty=true end
  elseif k=="backspace" then if #order>0 then local sq=order[#order] take(sq) if cur then cur.sq=sq end else mode="leave" dirty=true end
  elseif up or down or le or ri then dirty=true msg=nil if not cur then cur={sq=112,d=0} return end
   local r,c=cur.sq\15,cur.sq%15 local d=(le or ri) and 0 or 1
   if d~=cur.d and (ri or down) then cur.d=d else
    -- step over tiles already there
    local dr,dc=up and -1 or down and 1 or 0,le and -1 or ri and 1 or 0
    repeat r=r+dr c=c+dc until r<0 or c<0 or r>14 or c>14 or free(r*15+c)
    if r>=0 and c>=0 and r<15 and c<15 then cur.sq=r*15+c end end end
 elseif mode=="exch" then if k=="enter" then doexch() elseif k=="backspace" then mode="play" pick={} msg=nil dirty=true end
 elseif mode=="blank" then if k=="backspace" then mode="play" dirty=true end
 elseif mode=="leave" then if k=="enter" then menu() elseif k=="backspace" then mode="play" dirty=true end
 elseif mode=="over" then if k=="enter" then openreview() elseif k=="backspace" then menu() end
 elseif mode=="review" then
  if ri or k=="enter" then if rev<#g.hist then rev=rev+1 reviewat() end elseif le then if rev>1 then rev=rev-1 reviewat() end elseif k=="backspace" then menu() end
 elseif opt.mode==2 then if k=="space" then paused=not paused dirty=true elseif k=="tab" then showlist=not showlist dirty=true elseif k=="backspace" then menu() end
 elseif mode=="think" then if k=="tab" then shuffle() end end end
local function onchar(c)
 if c=="-" then if mode=="play" then openexch() end return end
 local l=ord(c) if l>=97 and l<=122 then l=l-32 end if l<65 or l>90 then return end l=l-64
 if mode=="play" then typeletter(l)
 elseif mode=="exch" then for w=1,2 do for i=1,#slot do if slot[i].l==l and (not pick[i])==(w==1) then toggle(i) return end end end
 elseif mode=="blank" then put(pend.i,pend.sq,l+128) if cur and cur.sq==pend.sq then advance(1) end mode="play" end end
local function boardsq(x,y) local c,r=(x-X0)\16,(y-Y0)\16 if c>=0 and c<15 and r>=0 and r<15 then return r*15+c end end
local function rackslot(x,y) if y>=209 and y<=232 then local i=(x-L0)\18+1 if i>=1 and i<=7 and x>=L0 then return i end end end
local function drop(i,sq) if slot[i].l==0 then pend={i=i,sq=sq} mode="blank" dirty=true else put(i,sq,slot[i].l) end end
local function onpress(x,y)
 for i=1,#hot do local h=hot[i] if x>=h[1] and x<=h[3] and y>=h[2] and y<=h[4] then h[5]() dirty=true return end end
 local i,sq=rackslot(x,y),boardsq(x,y)
 if mode=="exch" then if i then toggle(i) end return end
 if mode~="play" and mode~="think" or opt.mode==2 then return end
 if i and slot[i] and not slot[i].sq then drag={i=i,t=slot[i].l} pressx,pressy=x,y return end
 if mode=="play" and sq then
  if N[sq] then local t=N[sq] local j=take(sq) drag={i=j,t=slot[j].l,from=sq,was=t} pressx,pressy=x,y drag.on=true return end
  if free(sq) then if cur and cur.sq==sq then cur.d=1-cur.d else cur={sq=sq,d=cur and cur.d or 0} end dirty=true msg=nil end end end
local function onrelease(x,y) local d=drag drag=nil if not d then return end dirty=true
 local j,sq=rackslot(x,y),boardsq(x,y)
 if d.from and abs(x-pressx)+abs(y-pressy)<4 then return end       -- a click on a new tile takes it back
 if not d.on then if mode=="play" and cur then local s=cur.sq if not free(s) then if not advance(1) then return end s=cur.sq end if slot[d.i].l==0 then drop(d.i,s) else drop(d.i,s) advance(1) end end return end
 if mode=="play" and sq and free(sq) then if d.was and d.was>127 then put(d.i,sq,d.was) else drop(d.i,sq) end
 elseif j and slot[d.i] then j=min(j,#slot) local s=deli(slot,d.i) add(slot,s,j) end end
KEYS={"enter","backspace","tab","space","up","down","left","right"}
function input()
 while peektext() do onchar(readtext()) end
 for i=1,#KEYS do if keyp(KEYS[i]) then onkey(KEYS[i]) end end
 local x,y,b=mouse()
 if drag and (x~=mx or y~=my) then if abs(x-pressx)+abs(y-pressy)>3 then drag.on=true end if drag.on then dirty=true end end
 mx,my=x,y
 if b&1~=0 and (mb or 0)&1==0 then onpress(x,y) elseif b&1==0 and (mb or 0)&1~=0 then onrelease(x,y) end mb=b end
local pct
local function runco() limit=dirty and .45 or .8
 repeat local ok,err=coresume(co) if not ok then local e=tostr(err) co=nil printh("error "..e) say("ERROR "..sub(e,1,60),true) return end until stat(1)>limit or costatus(co)=="dead"
 if costatus(co)=="dead" then co=nil dirty=true return true end
 if mode=="think" then local q=(E.progress or 0)*40\1 if q~=pct then pct=q dirty=true end end end
local function clocks() local t=flr(stat(86)) local n=t-now now=t
 -- whole seconds, each charged to whoever is on turn; a long gap means the machine slept
 if n>0 and n<10 and g and g.timed and not g.over and (mode=="play" or mode=="exch" or mode=="blank" or mode=="think" or mode=="leave") then g.clock[g.turn]=g.clock[g.turn]-n dirty=true end end
function _init() window{pauseable=false,background_updates=true} setpal() now=flr(stat(86)) end
function load_all()
 local D={} for f in all{"kwg","m","su","lvr","rtc","rts","ut"} do D[f]=fetch("data/"..f..".pod") if not D[f] then return f end end
 E=make_engine(D.kwg,D.lvr,D.m,D.su,D.rtc,D.rts,D.ut) E.tick=tick E.pat.tick=tick E.now=function() return stat(86) end E.mem=function() return stat(0) end E.sim=make_sim(E) E.eg=make_endgame(E,D.kwg,D.m) ENGINE=E
 local s=fetch(SAVE) if s and s.opt then for k,v in pairs(s.opt) do opt[k]=v end saved=s.game end
 menu() end
function _update()
 frames=frames+1
 if mode=="load" then if frames==2 then local bad=load_all() if bad then msg=bad end end return end
 clocks() input()
 if mode=="first" and opt.mode==2 then wait=wait-1 if wait<=0 then nextturn() end
 elseif mode=="think" and co then if runco() and result then
   if opt.mode==2 then mode="show" wait=SHOWWAIT or 150 if not result.pass and not result.ex then local m=result local st=m.d==0 and 1 or 15 for i=0,m.len-1 do if m.t[i]~=0 then N[m.r*15+m.c+i*st]=m.t[i] end end end
    if list then for i=1,#list do local a=list[i] a.mine=i==1 if a.ex then a.give={} for l=0,26 do a.give[l]=g.R[g.turn][l]-a.keep[l] end end end end
    local u={} for sq,t in pairs(N) do for i=1,#slot do if not slot[i].sq and slot[i].l==(t>127 and 0 or t) then slot[i].sq=sq break end end end
   else local m=result m.keep=nil commit(g,m) nextturn() persist() end end
 elseif mode=="review" and co then runco()
 elseif mode=="show" and not paused then wait=wait-1 if wait<=0 then commit(g,result) N={} nextturn() end end end
function _draw() if dirty then dirty=false paint() end end
-- for tests
function peekstate() return {mode=mode,g=g,opt=opt,slot=slot,N=N,list=list,rev=rev,msg=msg,cur=cur,result=result} end
