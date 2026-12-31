-- full.lua <seed>: the complete cartridge: a computer game with its drawing, then a review of every move. Use with MEM=100000
_init() srand(tonum(arg[1])) op={2,4,1,1} newgame() local n=0
local function fr()
 if(md=="show" or md=="first")wt=min(wt,1)
 _update() _draw() flip() end
while md~="over" do fr() end
printh("game "..sc[1].."-"..sc[2].." highest "..sim_peak())
for i=1,#hist do review(i) while(co)fr() fr() end
printh("review of "..#hist.." moves, highest "..sim_peak()) printh"DONE"
