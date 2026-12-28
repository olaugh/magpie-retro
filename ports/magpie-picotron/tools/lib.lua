-- shared by the desktop test scripts: loads the engine and MAGPIE's tables, draws bags, writes positions
-- PICO_DATA: a folder made by mkcart.sh (build/<lexicon>), with the .bin tables and patdata.lua
local here=debug.getinfo(1,"S").source:match("^@(.*/)") or "./"
local S=(os.getenv("PICO_DATA") or here.."../build/NWL23").."/"
G=here.."../game/"
function rd(f,w,sg) local h=assert(io.open(S..f..".bin","rb")) local s=h:read("a") h:close() local t={} w=w or 4 local fm=w==4 and "<i4" or w==2 and "<i2" or "B"
 for i=0,#s//w-1 do t[i]=string.unpack(fm,s,i*w+1) end return t end
add=add or table.insert
local src=function(f) local h=assert(io.open((f=="patdata.lua" and S or G)..f)) local s=h:read("a") h:close() if not flip then s=s:gsub("!=","~=") end return s end
function inc(f) assert(load(src(f),"@"..f))() end
inc"patdata.lua" inc"engine.lua" inc"pat.lua"
function newengine() return make_engine(rd"kwg",rd"lvr",rd"m",rd"su",rd("rtc",1),rd("rts",1),rd("ut",2)) end
function ch(b) return b==0 and "?" or b>127 and string.char(b-128+96) or string.char(b+64) end
function rs(r) local s="" for l=0,26 do s=s..string.rep(l==0 and "?" or string.char(64+l),r[l]) end return s end
function cgp(B) local rows={} for i=0,14 do local s,e="",0 for c=0,14 do local b=B[i*15+c] if b==0 then e=e+1 else if e>0 then s=s..e e=0 end s=s..ch(b) end end if e>0 then s=s..e end rows[#rows+1]=s end return table.concat(rows,"/") end
function mv(m) if m.ex then return "ex" elseif m.pass then return "pass" end local s="" for i=0,m.len-1 do s=s..(m.t[i]==0 and "." or ch(m.t[i])) end
 return (m.d==0 and (m.r+1)..string.char(65+m.c) or string.char(65+m.c)..(m.r+1)).." "..s.." "..m.score end
function fullbag() local bag={} for l=0,26 do for i=1,DIST[l] do bag[#bag+1]=l end end for i=#bag,2,-1 do local j=math.random(i) bag[i],bag[j]=bag[j],bag[i] end return bag end
