pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
function rep(n) local s="" for i=1,n do s..="a" end return s end function fill(a,b) local t={} for i=a,b do t[i]=i end return t end function adds(n) local t={} for i=1,n do add(t,i) end return t end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=nil end local b=stat(0) printh("nil slot|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={} end local b=stat(0) printh("empty|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={1} end local b=stat(0) printh("ar1|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={1,2} end local b=stat(0) printh("ar2|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={1,2,3} end local b=stat(0) printh("ar3|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={1,2,3,4} end local b=stat(0) printh("ar4|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={1,2,3,4,5,6,7,8} end local b=stat(0) printh("ar8|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={x=1} end local b=stat(0) printh("h1|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={x=1,y=2} end local b=stat(0) printh("h2|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={x=1,y=2,z=3} end local b=stat(0) printh("h3|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]={x=1,y=2,z=3,a=1,b=2} end local b=stat(0) printh("h5|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=fill(1,5) end local b=stat(0) printh("fill5|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=fill(1,9) end local b=stat(0) printh("fill9|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=fill(0,26) end local b=stat(0) printh("fill0_26|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=fill(0,224) end local b=stat(0) printh("fill0_224|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=tostr(i)..rep(1000) end local b=stat(0) printh("str1000|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=tostr(1000+i)..rep(4) end local b=stat(0) printh("str8|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=function() end end local b=stat(0) printh("clos0|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=function() return i end end local b=stat(0) printh("clos1|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=function() return i,u,v end end local b=stat(0) printh("clos3|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=cocreate(fill) end local b=stat(0) printh("coro|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=adds(5) end local b=stat(0) printh("add5|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=adds(9) end local b=stat(0) printh("add9|"..(b-a)*2.56) end
do local k={} for i=1,400 do k[i]=0 end flip() local a=stat(0) for i=1,400 do local u,v=i,i k[i]=adds(17) end local b=stat(0) printh("add17|"..(b-a)*2.56) end
local g={} local a,a9=stat(0),stat(99) for i=1,3000 do local x={1,2,3} end printh("garbage stat0 "..stat(0)-a.." stat99 "..stat(99)-a9) printh("base "..stat(0)) printh"DONE"
