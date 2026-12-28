-- self-play: gen.lua <seed> <games> <out>. Checks the pruned best play against a five-play search too
dofile((arg[0]:match("^(.*/)") or "./").."lib.lua")
local E=newengine() local seed,games=tonumber(arg[1]),tonumber(arg[2]) math.randomseed(seed)
local out=io.open(arg[3],"w") local bad,np=0,0
for g=1,games do
 local bag=fullbag() local B={} for i=0,224 do B[i]=0 end
 local R={{},{}} for p=1,2 do for l=0,26 do R[p][l]=0 end end
 local function draw(r) local n=0 for l=0,26 do n=n+r[l] end while n<7 and #bag>0 do local l=table.remove(bag) r[l]=r[l]+1 n=n+1 end return n end
 draw(R[1]) draw(R[2]) local p,z,sc=1,0,{0,0}
 while z<6 do local r,o=R[p],R[3-p]
  local X,V=E.crosses(B) local ov=0 for l=0,26 do ov=ov+o[l]*VAL[l] end
  local m=E.search(B,X,V,r,#bag,ov,sc[p]-sc[3-p])[1]
  if np%4==0 then local q=E.search(B,X,V,r,#bag,ov,sc[p]-sc[3-p],5)[1] if q.eq~=m.eq or mv(q)~=mv(m) then bad=bad+1 if bad<4 then print("LIST",cgp(B),rs(r),mv(m),m.eq,mv(q),q.eq) end end end
  np=np+1
  out:write(table.concat({cgp(B),rs(r).."/"..rs(o),#bag,mv(m),m.eq,sc[p],sc[3-p]},"|").."\n")
  if m.ex or m.pass then z=z+1 if m.ex then local l1 for l=0,26 do if r[l]>0 then l1=l end end r[l1]=r[l1]-1 table.insert(bag,1,l1) end
  else z=0 sc[p]=sc[p]+m.score local st=m.d==0 and 1 or 15 for i=0,m.len-1 do local t=m.t[i] if t~=0 then B[(m.r*15+m.c)+i*st]=t local l=t>127 and 0 or t r[l]=r[l]-1 end end end
  if draw(r)==0 then break end p=3-p
 end
end
out:close() print("seed",seed,"positions",np,"list mismatches",bad)
