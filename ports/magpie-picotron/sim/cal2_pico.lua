local env=_ENV
local function cost(c,n) local f=BUILD(c,n,env) flip() local a=stat(1) f() return stat(1)-a end
local n=2000
local base=(cost({"","",""},20000)-cost({"","",""},10000))/10000
printh(string.format("UNITS/FRAME %.1f",1/base))
for _,c in ipairs(CASES) do local ok,a,b=pcall(function() return cost(c,2*n),cost(c,n) end)
 printh("CASE "..c[1].."|"..(ok and string.format("%.3f",(a-b)/n/base-1) or tostring(a))) end
printh("DONE") exit()
