pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
local o={}
for v in all{.008,-.008,1.2,-1.2,.92,-23.125,99.99999,-0.350662} do add(o,tostr(v,1)) end
for v in all(split"0.039047,-0.039047,.008,-0.350662,1.2,-1.2,0.615799") do add(o,tostr(v,1)) end
for v in all{7/3,-7/3,7/-3,-7%3,7%-3,-7\3,7\-3,1.5*1.3,-1.5*1.3,-.0001*.5,1/0,-1/0,5%0,.1/.3,-.1/.3,200*200,-32768/1,1>>16,-1>>1,-1>>>1,1<<31,1<<32,-5>>40,-5>>>40,1<<-1,flr(-1.5),ceil(1.2),ceil(-1.2),2^.5,3^3,5<<1.7} do add(o,tostr(v,1)) end
for i,x in ipairs(o) do printh(i.." "..x) end
for s in all{1,101,.5,0,-3} do srand(s) local z="" for i=1,5 do z..=tostr(rnd(),1).." " end z..=tostr(rnd(100),1).." "..rnd{1,2,3,4,5,6,7}.." "..tostr(rnd(-1),1) printh(z) end
printh(tostr(1.23456).." "..tostr(.1).." "..tostr(-0.05).." "..(1/3).." "..tostr(12))
printh(tostr(sgn(0)).." "..mid(3,1,2).." "..max(5).." "..tostr(tonum("x")).." "..tostr(mid(5,7)))
local t={5,6,7} deli(t,1) printh(#t.." "..t[1]) add(t,9,1) printh(t[1]..t[2]..t[3]) printh(tostr(del(t,42)).." "..del(t,6)..#t)
local t0=stat(1) flip() printh("after flip "..stat(1)) flip() printh(stat(1))
for i=1,4000 do local a=sqrt(2) end printh("over "..stat(1)) flip() printh("then "..stat(1).." fps "..stat(7).." s "..stat(95))
local u=1 local function su() u=2 end local function gg(...) local a=... end local function gg2(...) local a,b,c=... end local function gg3(...) return ... end
local function m(n,f) flip() local a=stat(1) for i=1,1000 do f(1,2,3) end printh(n.." "..(stat(1)-a)*279.62027) end
m("nop",function() end) m("setup",su) m("var1",gg) m("var3",gg2) m("varr",gg3)
m("fold",function() local x=1<<3 end) m("fold2",function() local x=3\2 end) m("fold3",function() local x=3*2 end) m("nilt",function() local x={nil} end) m("eqmeta",function() local x=("a")=="b" end)
m("opsub",function() local x=1 x-=x+1 end) m("tst",function(a,b) local x=a and b or 3 end) m("asn",function(a,b) local x,y=a>b,3 end)
printh"DONE"
