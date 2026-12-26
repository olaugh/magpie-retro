# MAGPIE for the Nintendo 64. See README.md. make: the cartridge images in build/; make tests: those of the tests
TOP := $(abspath .)
LLVM ?= /opt/homebrew/opt/llvm/bin
LLD ?= /opt/homebrew/Cellar/llvm@18/18.1.8/bin/ld.lld
IPL3 ?= ../tools-dl/n64-libdragon/libdragon/boot/bin/ipl3_prod.z64
W := words
B := build
GRAPH :=
DEF := -DMAXTOP=48 -DARMS=16 -DNBEST=12 -DMAXPLIES=5 -DSIMMAX=60000 -DSIMFIRST=1000 -DENDPLAY=3000 -DENDREVIEW=6000 -DENDDEEP=60000 -DBAGPLAYS=16 -DBAGTIME=60 -DCLOCKS -DHEATMAP -DBIGMODES -DBACKBUF -DN64UI -DREPLIES=10 -DSIMSHOW -DCOUNT=u16 -DWIDE="unsigned long long" -DENGINE_C='"$(TOP)/common/engine.c"' -DGAME_C='"$(TOP)/common/game.c"' -DNERF_C='"$(TOP)/common/nerf.c"' -DREVIEW_C='"$(TOP)/common/review.c"' $(GRAPH)
INC := -Iengine -Ishared -Iscreen -Icommon -In64
OPT ?= -O2
TARGET := -target mips64-none-elf -mabi=n32 -march=mips3 -mno-abicalls -fno-pic
CC64 := $(LLVM)/clang $(TARGET) -ffreestanding -fno-builtin -ffunction-sections -std=gnu99 -w -DN64 $(DEF) -In64/inc $(INC)
HOSTCC := cc -O2 -std=gnu99 -w -DHOST $(DEF) $(INC)
HEAD := $(wildcard engine/*.h shared/*.h screen/*.h dxtiles/*.h common/*.[ch] n64/*.h host/*.h) shared/sim.c Makefile
ENG := engine/engine_p.c engine/ng.c engine/wmp.c engine/game_p.c engine/sim_p.c engine/nerf_p.c engine/nerfc_p.c shared/heat.c
GAME := $(ENG) engine/review_p.c shared/ui.c shared/panel.c shared/show.c shared/text.c shared/files.c screen/fonts.c screen/layout.c dxtiles/dxtiles.c dxtiles/dxdata.c n64/video_n64.c n64/in_n64.c n64/t3.c n64/main.c
SYS := n64/start.S n64/sys.c n64/libc.c n64/data_n64.c
o = $(patsubst %,$(B)/$(1)/%.o,$(2))
all: $(B)/MAGPIE.z64 $(B)/MAGPIE-JOHN.z64
WORDS := $(foreach x,NWL23 CSW24,$(foreach e,NG LVS WK,$(x).$(e)=$(W)/$(x).$(e)))
$(B)/MAGPIE.z64: $(B)/magpie.elf tools/mkrom.py $(wildcard $(W)/*.NG)
	python3 tools/mkrom.py $@ $(IPL3) $< MAGPIE $(WORDS)
# John's own: vowels first, upper-case blanks with a red outline, styled plays
$(B)/MAGPIE-JOHN.z64: $(B)/john.elf tools/mkrom.py $(wildcard $(W)/*.NG)
	python3 tools/mkrom.py $@ $(IPL3) $< "MAGPIE JOHN" $(WORDS)
# one rule for each program: its objects have their own directory, for they are built with their own switches
define program
$(B)/$(1)/%.o: % $(HEAD)
	@mkdir -p $$(dir $$@); $(CC64) -G0 $$(OPT) $(3) -S -o $$@.s $$<; python3 tools/mulfix.py $$@.s; $(LLVM)/clang $(TARGET) -c -o $$@ $$@.s
$(B)/$(1).elf: $$(call o,$(1),$(2)) n64/link.ld
	$(LLD) -T n64/link.ld --gc-sections -o $$@.all $$(call o,$(1),$(2)); $(LLVM)/llvm-strip -o $$@ $$@.all; $(LLVM)/llvm-nm $$@.all > $(B)/$(1).sym; $(LLVM)/llvm-size $$@.all | tail -1
endef
$(eval $(call program,magpie,$(SYS) $(GAME),))
$(eval $(call program,robot,$(SYS) $(GAME) n64/robot.c,-DROBOT))
$(eval $(call program,john,$(SYS) $(GAME),-DJOHN))
$(eval $(call program,bench,$(SYS) $(ENG) host/same.c,))
$(B)/same: engine/data_host.c $(ENG) host/same.c $(HEAD)
	@mkdir -p $(B); $(HOSTCC) -o $@ engine/data_host.c $(ENG) host/same.c
$(B)/same_old: engine/data_host.c $(ENG) host/same.c $(HEAD)
	$(HOSTCC) -DOLDGRAPH -o $@ engine/data_host.c $(ENG) host/same.c
$(B)/same_prof: engine/data_host.c $(ENG) host/same.c $(HEAD)
	$(HOSTCC) -DPROFILE -o $@ engine/data_host.c $(ENG) host/same.c
$(B)/mkng: host/mkng.c
	@mkdir -p $(B); cc -O2 -o $@ host/mkng.c
words: ; tools/words.sh
.PHONY: all words
.SECONDARY:
