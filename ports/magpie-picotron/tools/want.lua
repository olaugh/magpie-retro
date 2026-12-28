-- cost of listing more plays: want.lua <pos file> <plays>
local s=io.open((arg[0]:match("^(.*/)") or "./").."timing.lua"):read("a") s=s:gsub("tonumber%(s1%)%-tonumber%(s2%)%)","tonumber(s1)-tonumber(s2),tonumber(arg[2]))") load(s)()
