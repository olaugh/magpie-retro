-- cal.lua: cycles per loop pass of each snippet, in 1/8388608 s (stat(1) at 30 frames a second = 279620.27)
g=1 gt={1,2,3} function gf() end function gf3(a,b,c) return a end function gv(...) end s8="1,2,3,4,5,6,7,8"
function go(name,n,f,sub)
 flip() local a=stat(1) f(n) local d=(stat(1)-a)
 printh(name.."|"..n.."|"..tostr(d,2))
end
