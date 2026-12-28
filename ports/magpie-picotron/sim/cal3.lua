local Z={
{"base","local a,b,c=5,7,1"},
{"gei","local a,b,c=5,7,1 if a>=9 then b=1 end"},{"lei","local a,b,c=5,7,1 if a<=2 then b=1 end"},{"testset","local a,b,c=false,7,1 b=a or c"},{"testset2","local a,b,c=5,7,1 b=a or c"},{"test and","local a,b,c=5,7,1 b=a and c or 3"},
{"mod","local a,b,c=5,7,1 b=a%c"},{"idiv","local a,b,c=5,7,1 b=a//c"},{"subk","local a,b,c=5,7,1 b=a-1000"},{"bork","local a,b,c=5,7,1 b=a|1000"},{"getfield","local a,b,c=5,7,1 local t=T b=t.a"},{"base t","local a,b,c=5,7,1 local t=T"},
{"bool val","local a,b,c=5,7,1 b=a==c"},{"bool val2","local a,b,c=5,7,5 b=a==c"},{"eq taken","local a,b,c=5,7,5 if a==c then b=1 end"},{"lt nt","local a,b,c=5,7,5 if a<b then b=1 end"},
{"for3","local a,b,c=5,7,1 for j=1,3 do end"},{"for0","local a,b,c=5,7,1 for j=1,0 do end"},{"ipairs3","local a,b,c=5,7,1 for x,y in ipairs(T3) do end"},{"ipairs1","local a,b,c=5,7,1 for x,y in ipairs(T1) do end"},{"vararg","local a,b,c=5,7,1 FV(a,b)"},{"call","local a,b,c=5,7,1 F0(a,b)"},
{"unm i","local a,b,c=5,7,1 b=-a"},{"not","local a,b,c=5,7,1 b=not a"},{"shl","local a,b,c=5,7,1 b=1<<a"},{"inv","local a,b,c=5,7,1 b=~a"},{"mixed","local a,b,c=5,7,1 b=(a>>b)&c"},{"float add","local a,b,c=5,7.5,1 b=a+b"},{"float mul","local a,b,c=5,7.5,1 b=a*b"},{"settbl","local a,b,c=5,7,1 T[a]=b"},{"seti","local a,b,c=5,7,1 T[3]=b"},{"setnew","local t={} t[1]=5"},{"tbl0","local t={}"},
}
T,T3,T1={a=1},{1,2,3},{1} function F0() end function FV(...) end
local function cost(s,n) local f=load("return function() for i=1,"..n.." do "..s.." end end","c","t",_ENV)() flip() local a=stat(1) f() return stat(1)-a end
for _,z in ipairs(Z) do printh(string.format("C3 %s|%.3f",z[1],(cost(z[2],4000)-cost(z[2],2000))/2000*139810)) end
printh("DONE") exit()
