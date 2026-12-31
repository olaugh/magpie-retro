#!/bin/zsh
# games.sh <seed> ...: whole computer games in the real cartridge, up to 5 at once. Every tile accounted for, live memory watched, and
# "bag:seconds" of each turn with 2 or fewer in the bag (frames that ran over count double). LEX=CSW24 for that list; CAP seconds allowed (300)
cd ${0:h}/..
for s in $@; do (GEN=${G:-g}$s SEED=$s NOREV=1 CAP=${CAP:-300} python3 play8.py shots/ d r u x 'p:local nf,tf,m0,late,was=0,0,0,"",""
while md~="over" do
 wt=0 was=md local bg=#bag fr()
 if(was=="think")nf+=min(2,ceil(fs)) tf+=min(2,ceil(fs))
 if(rnd(9)<1)m0=max(m0,stat(0))
 if md~="think" then
  if(was=="think" and #real[4]<3)late..=" "..#real[4]..":"..nf/30
  nf=0
  local n=#bag+#tl(rk[1])+#tl(rk[2])
  for q=0,224 do if(b[q]>0)n+=1 end
  if(n~=100)printh("TILES "..n)
 end
end
printh("seed '$s' "..sc[1].."-"..sc[2].." moves "..#hist.." think "..tf/30 .." peak "..m0.." late"..late)' | tr '\n' ' '; echo) & done; wait
