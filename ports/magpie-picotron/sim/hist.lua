dofile("cal2.lua")
for _,c in ipairs(CASES) do local ok=pcall(function()
 local function h(n) local f=BUILD(c,n,_ENV) local a=sim_hist() f() local b=sim_hist() local r={} for i=0,82 do r[i]=(b[i] or 0)-(a[i] or 0) end return r end
 local x,y=h(2000),h(1000) local s="" for i=0,82 do local d=x[i]-y[i] if d~=0 then s=s.." "..i..":"..d/1000 end end printh(c[1].."|"..s) end) if not ok then printh(c[1].."| ERR") end end
