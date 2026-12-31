pico-8 cartridge // http://www.pico-8.com
version 41
__lua__
srand(1) for n in all{2,3,4,5,7,8,16,64,100,256} do local t={} for i=1,n do t[i]=i end local s=n.."" for j=1,8 do s..=" "..rnd(t) end printh(s) end printh"DONE"
