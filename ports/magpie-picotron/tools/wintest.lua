-- frame rate of the packed cartridge in a real window; started by wintest.py
cd("/magpie.p64")
local press,ms=nil,nil
local rk,rm=keyp,mouse
function keyp(k) return press==k end
function peektext() return false end
function mouse() if ms then return ms[1],ms[2],ms[3],0,0 end return 100,268,0,0,0 end
SHOWWAIT=20
include("main.lua")
local u0,d0,i0=_update,_draw,_init
local T,phase,pt=0,"start",0
local s0,nu,nd,busy=nil,0,0,0
local seen,first={},nil
local function log(s) printh("WT "..s) end
local function key1(k) press=k u0() press=nil end
function _init() i0() end
function _update()
 local t=flr(stat(86))
 if not first then first=t end
 if s0==nil then s0=t end
 if t~=s0 then
  log(string.format("%s mode=%s secs=%d updates=%d draws=%d stat7=%s busy=%d",phase,peekstate().mode,t-s0,nu,nd,tostr(stat(7)),busy))
  s0=t nu=0 nd=0 busy=0 pt=pt+1 end
 nu=nu+1 T=T+1
 local m=peekstate().mode
 if m=="think" then busy=busy+1 end
 if phase=="start" and m=="menu" then phase="menu" pt=0 end
 if phase=="menu" and pt>=1 then
  if CVC then peekstate().opt.mode=2 key1("enter") phase="cvc" log("started "..peekstate().mode)
  else key1("enter") key1("enter") phase="wait" end pt=0
 elseif phase=="wait" and m=="play" then phase="yourturn" pt=0
 elseif phase=="yourturn" and pt>=6 then phase="drag" pt=0 T=0 end
 if phase=="drag" then
  if T<3 then ms={273,222,0} elseif T<5 then ms={273,222,1} else ms={130+flr(100*cos(T/120)),130+flr(90*sin(T/120)),1} end end
 if phase=="cvc" then local g=peekstate().g local n=#g.hist
  if n~=NH then NH=n log("moves "..n.." clocks "..g.clock[1].." "..g.clock[2].." think frames "..(TF or 0)) TF=0 end
  if m=="think" then TF=(TF or 0)+1 end end
 u0() end
function _draw() nd=nd+1 d0() end
