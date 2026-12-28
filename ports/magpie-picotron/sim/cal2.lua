-- each line: name | setup | body. cost of body per iteration, in units where one empty loop step = 1
local U=userdata and userdata("i32",4096) or {} if not userdata then for i=0,4095 do U[i]=0 end end
CU=U
CASES={
{"move","local a,b=1,2","a=b"},{"loadi","local a","a=5"},{"loadf","local a","a=5.0"},{"loadk","local a","a=123456789"},{"loadbool","local a","a=true a=false"},{"loadnil","local a","a=nil"},
{"getupval","","local x=UP"},{"setupval","","UP=i"},{"getglobal","","local x=G"},{"setglobal","","G=i"},
{"gettable","local t=T","local x=t[i&15]"},{"geti","local t=T","local x=t[3]"},{"getfield","local t=T","local x=t.a"},
{"settable","local t=T","t[i&15]=i"},{"settable k","local t=T","t[i&15]=7"},{"seti","local t=T","t[3]=i"},{"setfield","local t=T","t.a=i"},
{"ud get","local t=CU","local x=t[i&15]"},{"ud set","local t=CU","t[i&15]=i"},
{"newtable","","local x={}"},{"newtable3","","local x={i,i,i}"},{"newtablehash","","local x={a=i,b=i}"},
{"addi","local a=0","a=a+1"},{"add","local a=0","a=a+i"},{"addk","local a=0","a=a+1000"},{"sub","local a=0","a=a-i"},{"mul","local a=0","a=a*i"},{"mulk","local a=0","a=a*1000"},{"mod","local a=0","a=i%7"},{"pow","local a=0","a=i^2"},{"div","local a=0","a=i/3"},{"idiv","local a=0","a=i//3"},
{"band","local a=1","a=a&i"},{"bandk","local a=1","a=i&4095"},{"bor","local a=1","a=a|i"},{"bxor","local a=1","a=a~i"},{"shri","local a","a=i>>3"},{"shli","local a","a=1<<i"},{"shr","local a,b=1,2","a=i>>b"},{"shl","local a,b=1,2","a=i<<b"},
{"unm","local a","a=-i"},{"bnot","local a","a=~i"},{"not","local a","a=not i"},{"len","local a local t=T","a=#t"},{"concat","local s='ab'","local x=s..s"},{"concat4","local s='ab'","local x=s..s..s..s"},
{"eq","local a=3","if a==i then a=3 end"},{"lt","local a=-3","if i<a then a=3 end"},{"le","local a=-3","if i<=a then a=3 end"},{"eqk","local a","if i==1000000 then a=3 end"},{"eqi","local a","if i==-5 then a=3 end"},{"lti","local a","if i<-5 then a=3 end"},{"gti","local a","if i>99999 then a=3 end"},
{"lti taken","local a","if i>-5 then a=3 end"},{"test","local a=false","if a then a=3 end"},{"testset","local a=false local b","b=a or i"},
{"while","","local j=0 while j<4 do j=j+1 end"},{"jmp","","goto x ::x::"},{"if else","local a","if i>-5 then a=1 else a=2 end"},{"break","","while true do break end"},
{"lua call0","local f=F0","f()"},{"lua call1","local f=F1","f(i)"},{"lua call ret2","local f=F2","local a,b=f(i)"},{"lua call 8","local f=F1","f(i,i,i,i,i,i,i,i)"},{"tailcall","local f=FT","f(i)"},{"vararg","local f=FV","f(i,i)"},{"closure","","local f=function() return i end"},{"closure0","","local f=function() end"},
{"self","local o=O","o:m()"},{"numeric for","","for j=1,3 do end"},{"for step","","for j=3,1,-1 do end"},{"ipairs","local t=T3","for a,b in ipairs(t) do end"},{"pairs","local t=T3","for a,b in pairs(t) do end"},{"next/all","local t=T3","for b in all(t) do end"},
{"math.abs","local f=abs","f(i)"},{"flr","local f=flr","f(i)"},{"min","local f=min","f(i,3)"},{"string.byte","local f=string.byte","f('abc',2)"},{"string.sub","local f=string.sub","f('abcdef',2,4)"},{"add tbl","local f=add local d=deli local t={}","f(t,i) d(t)"},{"tostring","local f=tostring","f(i)"},{"tostr","local f=tostr","f(i)"},{"string.format","local f=string.format","f('%d',i)"},
}
local pre="local UP=1 local T,T3={a=1},{1,2,3} for j=0,15 do T[j]=j end local function F0() end local function F1(a) return a end local function F2(a) return a,a end local function FT(a) return F1(a) end local function FV(...) return ... end local O={m=function(s) end} "
function BUILD(c,n,env) return load(pre..c[2].." return function() for i=1,"..n.." do "..c[3].." end end","c","t",env)() end
