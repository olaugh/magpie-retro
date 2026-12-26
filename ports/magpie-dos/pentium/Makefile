# MAGPIE for a Pentium MMX under DOS. make COMMON=/path/to/common ; everything built goes to $(WORK)
COMMON ?= ../../common
CHESS ?= /Users/john/sources/dec18-mmxchess
WORK ?= /private/tmp/claude-501/dossnap/work/p5
DJ := $(CHESS)/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-
B := $(WORK)/c
S := ../shared
DEF := -DMAXTOP=48 -DARMS=16 -DNBEST=12 -DMAXPLIES=5 -DSIMMAX=60000 -DSIMFIRST=30000 -DENDPLAY=3000 -DENDREVIEW=6000 -DENDDEEP=60000 -DBAGPLAYS=16 -DBAGTIME=60 -DCLOCKS -DHEATMAP -DBIGMODES -DBACKBUF -DREPLIES=10 -DCOUNT=u16 -DWIDE="unsigned long long" -DENGINE_C='"$(abspath $(COMMON))/engine.c"' -DGAME_C='"$(abspath $(COMMON))/game.c"' -DNERF_C='"$(abspath $(COMMON))/nerf.c"' -DREVIEW_C='"$(abspath $(COMMON))/review.c"'
INC := -I. -I$(S) -I../screen -I$(COMMON)
UI := main.c review_p.c $(S)/ui.c $(S)/panel.c $(S)/show.c $(S)/text.c $(S)/files.c ../screen/video.c ../screen/pixels.c ../screen/layout.c ../screen/fonts.c ../screen/draw.c ../dxtiles/dxtiles.c ../dxtiles/dxdata.c
DOS := $(S)/in_dos.c
ENG := engine_p.c wmp.c data.c game_p.c sim_p.c nerf_p.c nerfc_p.c $(S)/heat.c
CC86 := $(DJ)gcc -O2 -march=pentium-mmx -mtune=pentium-mmx -fomit-frame-pointer -std=gnu99 -w $(DEF) $(INC)
HEAD := $(wildcard *.h $(S)/*.h ../screen/*.h ../dxtiles/*.h)
all: $(B)/MAGPIE.EXE $(B)/BENCH.EXE
$(B)/MAGPIE.EXE: $(ENG) $(UI) $(DOS) $(HEAD) $(S)/sim.c
	mkdir -p $(B); $(CC86) -o $@ $(ENG) $(UI) $(DOS) && $(DJ)strip $@
$(B)/BENCH.EXE: $(ENG) bench.c $(HEAD) $(S)/sim.c
	mkdir -p $(B); $(CC86) -o $@ $(ENG) bench.c
$(WORK)/host/bench: $(ENG) bench.c $(HEAD) $(S)/sim.c
	cc -O2 -std=gnu99 -w -DHOST -DBENCH $(DEF) $(INC) -o $@ $(ENG) bench.c
.PHONY: all

R := robot.c
$(B)/ROBOT.EXE $(WORK)/host/robot: heatrobot.h heatlog.h
$(B)/ROBOT.EXE: $(ENG) $(UI) $(DOS) $(R) rules.h $(HEAD) $(S)/sim.c
	$(CC86) -DROBOT -o $@ $(ENG) $(UI) $(DOS) $(R) && $(DJ)strip $@
$(WORK)/host/robot: $(ENG) $(UI) $(R) rules.h ../screen/vsim.c $(HEAD) $(S)/sim.c
	cc -O1 -g -fsanitize=address,undefined -fno-sanitize=alignment -std=gnu99 -w -DHOST -DROBOT $(DEF) $(INC) -o $@ $(ENG) $(UI) $(R) ../screen/vsim.c
$(WORK)/host/check: $(ENG) review_p.c host/check.c $(HEAD) $(S)/sim.c
	cc -O2 -std=gnu99 -w -DHOST $(DEF) $(INC) -o $@ $(ENG) review_p.c host/check.c
$(WORK)/host/heatcheck: $(ENG) review_p.c host/heatcheck.c heatlog.h $(HEAD) $(S)/sim.c
	cc -O2 -std=gnu99 -w -DHOST $(DEF) $(INC) -o $@ $(filter-out sim_p.c,$(ENG)) review_p.c host/heatcheck.c
# for the timing model, ../p5sim
$(B)/TBENCH.EXE: $(ENG) tbench.c $(HEAD) $(S)/sim.c
	$(CC86) -o $@ $(ENG) tbench.c

# what goes on the machine: the program (dist/), and the words where they are wanted (make data DEST=dir)
LEXICA ?= ../../tools-dl/magpie-main/MAGPIE/data/lexica
dist: $(B)/MAGPIE.EXE
	mkdir -p dist; cp $(B)/MAGPIE.EXE $(CHESS)/third_party/dl-cwsdpmi/bin/CWSDPMI.EXE dist/; sed 's/$$/\r/' ../dxtiles/Inter-LICENSE.txt > dist/INTER.TXT; sed 's/$$/\r/' README.md > dist/README.TXT
data:
	test -n "$(DEST)"; for l in NWL23 CSW24; do for e in lex lvs; do cp $(COMMON)/build/$$l.gen.$$e "$(DEST)/$$l.$$(echo $$e | tr a-z A-Z)"; done; cp $(COMMON)/build/$$l.wk "$(DEST)/$$l.WK"; cp $(LEXICA)/$$l.wmp "$(DEST)/$$l.WMP"; done
.PHONY: dist data
