f5={a="01101001111110011001",b="11101001111010011110",c="01111000100010000111",d="11101001100110011110",e="11111000111010001111",f="11111000111010001000",g="01111000101110010111",h="10011001111110011001",i="111010010010111",j="00110001000110010110",k="10011010110010101001",l="10001000100010001111",m="1000111011101011000110001",n="10011101101110011001",o="01101001100110010110",p="11101001111010001000",q="01101001100110110111",r="11101001111010101001",s="01111000011000011110",t="111010010010010",u="10011001100110010110",v="1000110001100010101000100",w="1000110001101011101110001",x="1000101010001000101010001",y="101101010010010",z="11110010010010001111"}
val={a=1,b=3,c=3,d=2,e=1,f=4,g=2,h=4,i=1,j=8,k=5,l=1,m=3,n=1,o=1,p=3,q=10,r=1,s=1,t=1,u=1,v=4,w=4,x=8,y=4,z=10}
dg={["0"]="111101101101111",["1"]="11111",["2"]="111001111100111",["3"]="111001111001111",["4"]="101101111001001",["5"]="111100111001111",["8"]="111101111101111"}
f7=big f7.q="01100100101001010010100101011001110"
-- words in a wider letter than the built-in one, so D and O differ
function word(s,x,y,c,m) local k=c for i=1,#s do local ch=sub(s,i,i) if ch=="(" then k=m elseif ch==")" then k=c else local g=f5[low(ch)] local w=#g\5 bits(g,w,x,y,k) x+=w+1 end end return x end
function bits(s,w,x,y,c) for i=0,#s-1 do if sub(s,i+1,i+1)=="1" then pset(x+i%w,y+i\w,c) end end end
function rp(s,x,y,c) print(s,x-#tostr(s)*4+1,y,c) end
lay="4..1...3...1..4.3...2...2...3...3...1.1...3..1..3...1...3..1....3.....3.....2...2...2...2...1...1.1...1..4..1...3...1..4..1...1.1...1...2...2...2...2.....3.....3....1..3...1...3..1..3...1.1...3...3...2...2...3.4..1...3...1..4"
pc={["."]=1,["1"]=12,["2"]=13,["3"]=14,["4"]=8}
function at(s,i) return sub(s,i+1,i+1) end
function blankp(ch) return ord(ch)>=65 and ord(ch)<=90 end -- capitals mark blanks here
function low(ch) return blankp(ch) and chr(ord(ch)+32) or ch end
-- small tile: s dots a side with its edge
function stile(x,y,ch,k,s)
 rectfill(x,y,x+s-2,y+s-2,k) line(x,y+s-1,x+s-1,y+s-1,3) line(x+s-1,y,x+s-1,y+s-1,3)
 local g=f5[low(ch)] local w=#g\5 bits(g,w,x+(s-1-w)\2+(s==7 and w==5 and 0 or 0),y+1,blankp(ch) and 9 or 4) end
-- big tile, 13 dots, with its points
function btile(x,y,ch,k,z)
 rectfill(x,y,x+11,y+11,k) line(x,y+12,x+12,y+12,3) line(x+12,y,x+12,y+12,3)
 local b=blankp(ch) local c=b and 9 or 4
 bits(f7[low(ch)],5,x+1,y+1,c) local s,xr=tostr(b and 0 or val[ch]),x+10
 for i=#s,1,-1 do local d=sub(s,i,i) local w=d=="1" and 1 or 3 bits(dg[d],w,xr-w+1,y+6,c) xr-=w+1 end end
function sboard(x0,y0,s,labels)
 for i=0,224 do local x,y=x0+i%15*s,y0+i\15*s local c=at(bd,i)
  if c~="." then stile(x,y,c,at(nw,i)=="1" and 7 or 15,s) else rectfill(x,y,x+s-2,y+s-2,pc[at(lay,i)]) end end
 if labels then for i=0,14 do print(chr(97+i),x0+i*s+1,y0-6,2) thin(i+1,x0-2,y0+i*s,2) end end end
-- row numbers with a narrow 1
function thin(n,xr,y,c) n=tostr(n) for i=#n,1,-1 do local d=sub(n,i,i) if d=="1" then line(xr,y,xr,y+4,c) xr-=2 else print(d,xr-2,y,c) xr-=4 end end end
function players(n1,n2,on,x,y) for p=1,2 do local yy=y+(p-1)*8 local c=on==p and 10 or 6
  if on==p then rectfill(x-2,yy-1,127,yy+5,1) end
  print(p==1 and n1 or n2,x,yy,c) rp(p==1 and s1 or s2,x+27,yy,c) rp(p==1 and "18:42" or "21:07",127,yy,c) end end
function hint(b,s,xr,y) rp(s,xr,y,2) print(b,xr-#s*4-8,y,6) end
scr={}
function scr.main() cls(0) sboard(7,6,7,true)
 print("34",117,8,6) print("bag",115,15,2)
 print("your",112,44,10) print("turn",112,51,10)
 print("❎",117,76,6) print("play",112,83,2) print("🅾️",117,95,6) print("menu",112,102,2)
 for i=1,7 do local x=(i-1)*10 rack_t(x,112,sub(rk,i,i)) end
 players("you","mag",1,74,114) end
-- rack tile for the whole-board view: 9 by 14 dots, letter over points
function rack_t(x,y,ch) rectfill(x,y,x+7,y+14,15) line(x,y+15,x+8,y+15,3) line(x+8,y,x+8,y+15,3)
 bits(f7[ch],5,x+1,y+1,4) local s=tostr(val[ch]) bits(dg[s],s=="1" and 1 or 3,x+(s=="1" and 6 or 4),y+9-0,4) end
function scr.zoom() cls(0) local r0=5 for r=0,6 do thin(r+r0+1,6,9+r*14+2,2)
  for c=0,7 do local i=(r+r0)*15+c local x,y,q=9+c*14,7+r*14,at(bd,i)
   if r==0 then print(chr(97+c),x+5,0,2) end
   if q~="." then btile(x,y,q,at(nw,i)=="1" and 7 or 15) else rectfill(x,y,x+12,y+12,pc[at(lay,i)]) end
   local j=r+r0-pr if c==0 and j>=0 and j<#pt and sub(pt,j+1,j+1)~="." then btile(x,y,sub(pt,j+1,j+1),10) end end end
 -- where the view is on the whole board
 rect(122,7,127,104,1) rectfill(123,7+5*6,126,7+12*6,2)
 local x=word("wood(e)d",13,107,10,2) print("a7",1,107,10) rp("39",x+12,107,10) hint("❎","play",127,107)
 local used={d=2,o=2,w=1} for i=1,7 do local ch=sub(rk,i,i) local x=(i-1)*14 if (used[ch] or 0)>0 then used[ch]-=1 rectfill(x,115,x+12,127,1) else btile(x,115,ch,15) end end
 hint("🅾️","back",127,120) end
function scr.exch() cls(0) sboard(7,6,7,true) print("34",117,8,6) print("bag",115,15,2)
 rectfill(8,28,112,88,0) rect(8,28,112,88,6)
 print("exchange",14,34,7) print("exch",14,46,2) word("dgw",36,46,10) print("keep",14,54,2) word("doot",36,54,6)
 rectfill(14,68,58,78,10) print("exchange 3",17,71,0) rectfill(64,68,106,78,1) print("cancel",74,71,6)
 print("❎",117,76,6) print("pick",112,83,2) print("🅾️",117,95,6) print("back",112,102,2)
 local up={d=1,g=1,w=1} for i=1,7 do local ch=sub(rk,i,i) local u=(up[ch] or 0)>0 if u then up[ch]=0 end rack_t((i-1)*10,u and 109 or 112,ch) end
 players("you","mag",1,74,114) end
function scr.list() cls(0) print("magpie 1 plays",1,1,7) rp("34 bag",127,1,2) line(0,8,127,8,1)
 for i=1,9 do local a,y=ls[i],12+(i-1)*8 local on=i==1 if on then rectfill(0,y-1,127,y+5,1) end
  local c=on and 10 or 6 print(a[1],1,y,c) word(a[2],15,y,c,2) word(a[3],61,y,2) rp(a[4],104,y,c) rp(a[5],127,y,c) end
 line(0,85,127,85,1) s1n,s2n="mag 1","mag 2"
 for p=1,2 do local y=90+(p-1)*8 local c=p==1 and 10 or 6 if p==1 then rectfill(0,y-1,127,y+5,1) end print(p==1 and s1n or s2n,2,y,c) rp(p==1 and s1 or s2,56,y,c) rp(p==1 and "18:42" or "21:07",125,y,c) end
 for i=1,7 do rack_t((i-1)*10,111,sub(rk,i,i)) end hint("❎","pause",127,113) hint("🅾️","board",127,121) end
function scr.big() cls(0) sboard(4,8,8) rectfill(0,0,127,6,0) print("you",0,1,10) print(s1,16,1,10) print("18:42",32,1,10) print("mag",68,1,6) print(s2,84,1,6) print("21:07",108,1,6) end
hx="0123456789abcdef"
for n in all{"main","zoom","exch","list","big"} do scr[n]() printh("SHOT "..n) for y=0,127 do local s="" for x=0,127 do local p=pget(x,y) s=s..sub(hx,p+1,p+1) end printh("ROW "..s) end end
