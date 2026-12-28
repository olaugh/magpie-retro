local function conv(f,ty,w) local s=fetch("/"..f..".bin") local n=#s\w local u=userdata(ty,n) local fm=w==4 and "<i4" or w==2 and "<i2" or "B"
 for i=0,n-1,64 do local t={string.unpack("<"..string.rep(sub(fm,-2)=="B" and "B" or sub(fm,2),min(64,n-i)),s,i*w+1)} t[#t]=nil u:set(i,unpack(t)) end
 store("/game/data/"..f..".pod",u) printh(f.." "..n.." mem "..stat(0)) end
mkdir("/game") mkdir("/game/data")
conv("kwg","i32",4) conv("m","i32",4) conv("su","i32",4) conv("lvr","i32",4) conv("rtc","u8",1) conv("rts","u8",1) conv("ut","i16",2)
printh("DONE") exit()
