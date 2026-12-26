# MAGPIE for the PlayStation. See README.md. make: the disc images in build/; the programs of the tests: build/bench.elf, build/robot.elf
TOP := $(abspath .)
LLVM ?= /opt/homebrew/opt/llvm/bin
LLD ?= /opt/homebrew/Cellar/llvm@18/18.1.8/bin/ld.lld
W := words
B := build
DEF := -DPRES=5400 -DMAXTOP=48 -DARMS=16 -DNBEST=12 -DMAXPLIES=5 -DSIMMAX=60000 -DSIMFIRST=1000 -DENDPLAY=3000 -DENDREVIEW=6000 -DENDDEEP=60000 -DBAGPLAYS=16 -DBAGTIME=60 -DCLOCKS -DHEATMAP -DBIGMODES -DBACKBUF -DN64UI -DREPLIES=10 -DSIMSHOW -DCOUNT=u16 -DWIDE="unsigned long long" -DENGINE_C='"$(TOP)/build/engine_x.c"' -DGAME_C='"$(TOP)/common/game.c"' -DNERF_C='"$(TOP)/common/nerf.c"' -DREVIEW_C='"$(TOP)/common/review.c"'
INC := -Iengine -Ishared -Iscreen -Icommon -Ipsx
OPT ?= -O2
# clang with -march=mips1 keeps the load delay slots, but its check for a division by zero is "teq", which only came with MIPS II: off. tools/mips1.py reads the finished program and stops the build if anything in it is not for this chip
TARGET := -target mipsel-none-elf -mabi=32 -march=mips1 -msoft-float -mno-abicalls -fno-pic -G0 -mno-check-zero-division -Wno-unused-command-line-argument
CCP := $(LLVM)/clang $(TARGET) -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fcommon -std=gnu99 -w -DPSX $(DEF) -Ipsx/inc $(INC)
HOSTCC := cc -O2 -std=gnu99 -w -fcommon -DHOST $(DEF) $(INC)
HEAD := $(wildcard engine/*.h shared/*.h screen/*.h dxtiles/*.h common/*.[ch] psx/*.h host/*.h) shared/sim.c build/engine_x.c build/heatshades.h Makefile
ENG := engine/engine_p.c engine/game_p.c engine/sim_p.c engine/nerf_p.c engine/nerfc_p.c shared/heat.c
SYS := psx/walk.S psx/start.S psx/sys.c psx/libc.c psx/data_psx.c
o = $(patsubst %,$(B)/$(1)/%.o,$(2))
all: $(B)/MAGPIE.bin $(B)/MAGPIE-JOHN.bin
WORDS := $(foreach x,NWL23 CSW24,$(foreach e,GR LV WK,$(x).$(e)=$(W)/$(x).$(e)))
build/heatshades.h: host/mkshades.c dxtiles/dxtiles.c dxtiles/dxheatdat.h
	@mkdir -p build; cc -O2 -w -o build/mkshades host/mkshades.c dxtiles/dxdata.c; build/mkshades > $@
build/engine_x.c: common/engine.c tools/patch.py
	@mkdir -p build; python3 tools/patch.py $< $@
$(B)/%.exe: $(B)/%.elf tools/mkexe.py
	python3 tools/mkexe.py $< $@
$(B)/MAGPIE.bin: $(B)/magpie.exe tools/mkdisc.py $(wildcard $(W)/*.*)
	python3 tools/mkdisc.py $@ $< $(WORDS)
# John's own: vowels first, upper-case blanks with a red outline, styled plays
$(B)/MAGPIE-JOHN.bin: $(B)/john.exe tools/mkdisc.py $(wildcard $(W)/*.*)
	python3 tools/mkdisc.py $@ $< $(WORDS)
# one rule for each program: its objects have their own directory, for they are built with their own switches
define program
$(B)/$(1)/%.o: % $(HEAD)
	@mkdir -p $$(dir $$@); $(CCP) $$(OPT) $(3) -S -o $$@.s $$<; python3 tools/hilo.py $$@.s; $(LLVM)/clang $(TARGET) -c -o $$@ $$@.s
$(B)/$(1).elf: $$(call o,$(1),$(2)) psx/link.ld
	$(LLD) -T psx/link.ld --gc-sections -Map=$(B)/$(1).map -o $$@ $$(call o,$(1),$(2)); $(LLVM)/llvm-nm $$@ > $(B)/$(1).sym; $(LLVM)/llvm-size $$@ | tail -1; python3 tools/mips1.py $$@
endef
GAME := $(ENG) engine/review_p.c shared/ui.c shared/show.c shared/panel.c shared/text.c shared/files.c screen/layout.c screen/fonts.c dxtiles/dxtiles.c dxtiles/dxdata.c psx/main.c psx/in_psx.c psx/video_psx.c psx/t3.c psx/card.c
$(eval $(call program,magpie,$(SYS) $(GAME),))
$(eval $(call program,john,$(SYS) $(GAME),-DJOHN))
$(eval $(call program,robot,$(SYS) $(GAME) psx/robot.c,-DROBOT))
$(eval $(call program,bench,$(SYS) $(ENG) host/same.c,))
$(B)/same: engine/data_host.c $(ENG) host/same.c $(HEAD)
	@mkdir -p $(B); $(HOSTCC) -o $@ engine/data_host.c $(ENG) host/same.c
$(B)/mksav: engine/data_host.c $(ENG) host/mksav.c $(HEAD)
	@mkdir -p $(B); $(HOSTCC) -o $@ engine/data_host.c $(ENG) host/mksav.c
words: ; tools/words.sh
.PHONY: all words
.SECONDARY:
