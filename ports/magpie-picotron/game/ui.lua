-- drawing: everything here only reads the game
local F={A="0111010001100011111110001100011000100000",B="1111010001100011111010001100011111000000",C="0111010001100001000010000100010111000000",D="1111010001100011000110001100011111000000",E="1111110000100001111010000100001111100000",F="1111110000100001111010000100001000000000",G="0111010001100001011110001100010111000000",H="1000110001100011111110001100011000100000",I="0111000100001000010000100001000111000000",J="0011100010000100001000010100100110000000",K="1000110010101001100010100100101000100000",L="1000010000100001000010000100001111100000",M="1000111011101011010110001100011000100000",N="1000111001101011001110001100011000100000",O="0111010001100011000110001100010111000000",P="1111010001100011111010000100001000000000",Q="0111010001100011000110101100100110100000",R="1111010001100011111010100100101000100000",S="0111110000100000111000001000011111000000",T="1111100100001000010000100001000010000000",U="1000110001100011000110001100010111000000",V="1000110001100011000110001010100010000000",W="1000110001100011010110101101010101000000",X="1000110001010100010001010100011000100000",Y="1000110001010100010000100001000010000000",Z="1111100001000100010001000100001111100000",["?"]="0111010001000010001000100000000010000000"}
local DG={["0"]="111101101101111",["1"]="11111",["2"]="111001111100111",["3"]="111001111001111",["4"]="101101111001001",["5"]="111100111001111",["8"]="111101111101111"}
local pc={[32]=0x17212b,[33]=0x223140,[34]=0x2f4254,[35]=0xf1e3bd,[36]=0xc9b583,[37]=0x2a2118,[38]=0xb8323a,[39]=0xd98a94,[40]=0x2f6fb0,[41]=0x86b4d6,[42]=0xe9eef2,[43]=0x8fa3b5,[44]=0xffd35a,[45]=0xfff7dd,[46]=0xc4262e,[47]=0x1b2834,[49]=0x566a7c,[50]=0xff8a80}
function setpal() for i,c in pairs(pc) do pal(i,c,2) end end
X0,Y0=16,20
L0,R0=268,471
local wide={}
function tw(s) local w=wide[s] if not w then w=print(s,0,-50) wide[s]=w end return w end
function rprint(s,x,y,c) print(s,x-tw(s),y,c) end
local function bits(s,w,x,y,c) for i=1,#s do if sub(s,i,i)=="1" then pset(x+(i-1)%w,y+(i-1)\w,c) end end end
local function num(n,xr,yb,c) local s=tostr(n) local x=xr
 for i=#s,1,-1 do local d=sub(s,i,i) local w=d=="1" and 1 or 3 bits(DG[d],w,x-w+1,yb-4,c) x=x-w-1 end end
-- kind: 0 on the board, 1 last play, 2 being placed. t: 0 blank, 1-26, 129-154 blank as a letter
local TS={}
local function tilespr(t,kind) local k=t*4+kind local u=TS[k]
 if not u then u=userdata("u8",15,15) TS[k]=u set_draw_target(u)
  rectfill(0,0,14,14,kind==2 and 44 or kind==1 and 45 or 35)
  line(0,14,14,14,36) line(14,0,14,14,36)
  local red=t>127 if red then rect(0,0,14,14,46) end
  local up=t==0 and "?" or chr((t&31)+64)
  bits(F[up],5,2,2,red and 46 or 37)
  num((red or t==0) and 0 or VAL[t],12,12,red and 46 or 37)
  set_draw_target() end
 return u end
function tile(x,y,t,kind) spr(tilespr(t,kind or 0),x,y) end
local BG
-- board picture; kept until the board changes. new: squares of the last play
function paintboard(B,new)
 BG=BG or userdata("u8",260,264) set_draw_target(BG) cls(32)
 rectfill(X0-1,Y0-1,X0+239,Y0+239,47)
 for r=0,14 do
  local n=tostr(r+1) print(n,X0-3-tw(n),Y0+r*16+4,43)
  local h=sub(COL,r+1,r+1) print(h,X0+r*16+8-tw(h)\2,Y0-12,43)
  for c=0,14 do local x,y,sq=X0+c*16,Y0+r*16,r*15+c
   if B[sq]~=0 then local u=tilespr(B[sq],new[sq] and 1 or 0) set_draw_target(BG) spr(u,x,y)
   else rectfill(x,y,x+14,y+14,WM[sq]==3 and 38 or WM[sq]==2 and 39 or LM[sq]==3 and 40 or LM[sq]==2 and 41 or 34)
    if sq==112 then bits("0010001110111110111000100",5,x+5,y+5,32) end end
 end end
 set_draw_target() end
function drawboard() spr(BG,0,0) end
function clockstr(s) local n=s<0 s=abs(s) return (n and "-" or "")..s\60 ..":"..(s%60<10 and "0" or "")..s%60 end
-- letters in brackets were already on the board: drawn muted, without the brackets
function wordprint(s,x,y,c,cm) local m=false
 for i=1,#s do local q=sub(s,i,i) if q=="(" then m=true elseif q==")" then m=false else print(q,x,y,m and cm or c) x=x+tw(q) end end return x end
function wordwidth(s) local x=0 for i=1,#s do local q=sub(s,i,i) if q~="(" and q~=")" then x=x+tw(q) end end return x end
function eqstr(e) local n=e<0 e=(abs(e)+50)\100 return (n and "-" or "")..e\10 .."."..e%10 end
function box(p,name,score,clock,on)
 local y=8+(p-1)*26
 rectfill(L0,y,R0,y+22,on and 34 or 33) if on then rectfill(L0,y,L0+2,y+22,44) end
 print(name,L0+9,y+7,42) rprint(tostr(score),L0+118,y+7,on and 44 or 42)
 if clock then rprint(clockstr(clock),R0-8,y+7,clock<0 and 50 or 42) end end
function cursor(sq,d) local x,y=X0+sq%15*16,Y0+sq\15*16
 rect(x-1,y-1,x+15,y+15,44)
 for i=0,3 do if d==0 then line(x+6+i,y+4+i,x+6+i,y+10-i,44) else line(x+4+i,y+6+i,x+10-i,y+6+i,44) end end end
function button(s,x,y,w,on) rectfill(x,y,x+w,y+14,on and 44 or 34) print(s,x+(w-tw(s))\2+1,y+4,on and 32 or 42) end
