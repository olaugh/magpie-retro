-- drives the real game in headless Picotron. STEPS come from play.py
cd(CART or "/game")
local q,pressed,mstate,text={},nil,{0,0,0},{}
include("main.lua")
KEYFAKE=nil
function keyp(k) return pressed==k end SHIFT=false function key(k) return k=="shift" and SHIFT end
function peektext() return #text>0 end function readtext() return deli(text,1) end
function mouse() return mstate[1],mstate[2],mstate[3],0,0 end
local function shot(n) printh("SHOT "..n) local s="PAL " for i=0,63 do s=s..string.format("%x,",peek4(0x5000+i*4)&0xffffff) end printh(s)
 local d=get_display() for y=0,269 do local t={} for x=0,479 do t[#t+1]=string.format("%02x",d:get(x,y)) end printh("ROW "..table.concat(t)) end end
if not KEEP then rm("/appdata/magpie.pod") end SEED=SEED or 1 srand(SEED)
_init()
local wu,wd=0,0
local function frame() _update() local u=stat(1) _draw() local d=stat(1) if u>wu then wu=u end if d-u>wd then wd=d-u end flip() pressed=nil end
frame() frame() frame()
printh("mem "..stat(0))
-- plays the human side by clicking a square and typing
local function auto(n) local done=0
 while done<n do local k=0 while not (peekstate().mode=="play" or peekstate().mode=="over") do frame() k=k+1 if k>4000 then printh("STUCK "..peekstate().mode) return end end
  local st=peekstate() local g=st.g if st.mode=="over" then return end
  ENGINE.tick=function() end ENGINE.pat.tick=ENGINE.tick local m=choose(ENGINE,g) ENGINE.tick=OLDT ENGINE.pat.tick=OLDT flip()
  local hn,p,want=#g.hist,g.turn
  if m.ex or m.pass then text[1]="-" frame()
   for i=1,7 do local s=st.slot[i] if m.ex and s and (m.give[s.l] or 0)>0 then m.give[s.l]=m.give[s.l]-1 mstate={L0+(i-1)*18+5,222,1} frame() mstate[3]=0 frame() end end
   EXSHOTS=(EXSHOTS or 0)+1 if EXSHOTS==1 then frame() shot("exch") end
   pressed="enter" frame()
  else want=playtext(g.B,m) local s=m.d==0 and 1 or 15 local f=0 while m.t[f]==0 do f=f+1 end local sq=m.r*15+m.c+f*s
   local x,y=X0+sq%15*16+7,Y0+sq\15*16+7
   repeat mstate={x,y,1} frame() mstate[3]=0 frame() local c=peekstate().cur until c.sq==sq and c.d==m.d
   for i=0,m.len-1 do local t=m.t[i] if t~=0 then SHIFT=t>127 text[1]=chr((t&31)+96) frame() SHIFT=false end end
   if want:find("%l") and not BLSHOT then BLSHOT=true frame() shot("blank") end
   pressed="enter" frame() end
  local h=peekstate().g.hist[hn+1] if not h then printh("NOT PLAYED "..tostr(want).." "..tostr(peekstate().msg)) shot("bad") return end
  if want and h.word~=want and m.pl>1 then printh("DIFFERENT "..want.." "..h.word) end
  done=done+1 end end
OLDT=ENGINE.tick
for i=1,#STEPS do local s=STEPS[i] local a,b=s:match("^(%a+):?(.*)$")
 if a=="k" then pressed=b frame() elseif a=="t" then for j=1,#b do text[1]=sub(b,j,j) frame() end
 elseif a=="m" then local x,y,z=b:match("(%d+),(%d+),(%d+)") mstate={tonumber(x),tonumber(y),tonumber(z)} frame()
 elseif a=="click" then local x,y=b:match("(%d+),(%d+)") mstate={tonumber(x),tonumber(y),1} frame() mstate[3]=0 frame()
 elseif a=="w" then local n=0 while not (" "..b.." "):find(" "..peekstate().mode.." ",1,true) and n<4000 do frame() n=n+1 end if n>=4000 then printh("STUCK waiting for "..b.." in "..peekstate().mode) end
 elseif a=="f" then for j=1,tonumber(b) do frame() end
 elseif a=="auto" then auto(tonumber(b)) elseif a=="shot" then frame() frame() shot(b)
 elseif a=="do" then local f,e=load(b) if not f then printh("LOADERR "..e) else f() end end end
printh("worst update "..wu.." worst draw "..wd.." mem "..stat(0))
printh("DONE") exit()
