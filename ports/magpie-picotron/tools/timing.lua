-- turn times on the virtual clock: timing.lua <pos file> [nopat]
dofile((arg[0]:match("^(.*/)") or "./").."lib.lua")
local E=newengine() if arg[2]=="nopat" then E.nopat=true end
E.tick=function() if stat(1)>.9 then flip() end end
local T={[0]={0,0,0},{0,0,0},{0,0,0}} local cl,fu,n=0,0,0 local wx,wl=0
for l in io.lines(arg[1]) do
 local bs,rk,op,bag,_,_,s1,s2=l:match("^(.-)|(.-)/(.-)|(%d+)|(.-)|(.-)|(%-?%d+)|(%-?%d+)") bag=tonumber(bag)
 local B={} for i=0,224 do B[i]=0 end local i,k=0,1
 while k<=#bs do local c=bs:byte(k) if c==47 then k=k+1 elseif c<58 then local d=bs:match("^%d+",k) i=i+tonumber(d) k=k+#d else B[i]=c>96 and c+32 or c-64 i=i+1 k=k+1 end end
 local R={} for j=0,26 do R[j]=0 end for j=1,#rk do local c=rk:byte(j) c=c==63 and 0 or c-64 R[c]=R[c]+1 end
 local ov=0 for j=1,#op do local c=op:byte(j) ov=ov+VAL[c==63 and 0 or c-64] end
 E.pat.calls=0 E.pat.full=0
 flip() local w=sim_wall() local X,V=E.crosses(B) E.search(B,X,V,R,bag,ov,tonumber(s1)-tonumber(s2)) flip() w=sim_wall()-w
 local z=T[R[0]] z[1]=z[1]+1 z[2]=z[2]+w if w>z[3] then z[3]=w end n=n+1 cl=cl+E.pat.calls fu=fu+E.pat.full if w>wx then wx=w wl=l end
end
local s=arg[1] for b=0,2 do local z=T[b] s=s..string.format(" | %d blank n=%d avg %.2f max %.2f",b,z[1],z[2]/math.max(1,z[1]),z[3]) end
print(s,string.format("PAT calls %.0f full %.0f a turn, lua mem %.1f MB",cl/n,fu/n,stat(0)/1e6))
