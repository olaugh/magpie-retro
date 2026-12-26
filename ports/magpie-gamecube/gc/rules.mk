# The programs for the console; read by ../Makefile
LLVM ?= /opt/homebrew/opt/llvm/bin
LLD ?= /opt/homebrew/Cellar/llvm@18/18.1.8/bin/ld.lld
W := words
OPT ?= -O2
TARGET := --target=powerpc-unknown-elf -mcpu=750 -fno-pic -fno-jump-tables -Wno-unused-command-line-argument
CCP := $(LLVM)/clang $(TARGET) -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fcommon -fno-strict-aliasing -std=gnu99 -w -DGC $(DEF) -Igc/inc $(INC)
SYS := gc/start.S gc/sys.c gc/libc.c gc/data_gc.c
GCH := $(wildcard gc/*.h gc/inc/*)
WORDS := $(foreach x,NWL23 CSW24,$(foreach e,GR LV WK,$(x).$(e)=$(W)/$(x).$(e)))
o = $(patsubst %,$(B)/$(1)/%.o,$(2))
$(B)/loader.bin: gc/loader.c gc/loader.ld
	$(CCP) -Os -c -o $(B)/loader.o gc/loader.c
	$(LLD) -T gc/loader.ld -o $(B)/loader.elf $(B)/loader.o
	$(LLVM)/llvm-objcopy -O binary $(B)/loader.elf $@
$(B)/%.dol: $(B)/%.elf tools/mkdol.py
	python3 tools/mkdol.py $< $@
CFG ?= NWL23 1 1 15
$(B)/%.iso: $(B)/%.dol $(B)/loader.bin tools/mkdisc.py $(wildcard $(W)/*.*)
	python3 tools/mkdisc.py $@ $(B)/loader.bin $< $(WORDS) $(if $(findstring test,$*),"CFG=$(CFG)")
# one rule for each program: its objects have their own directory, for they are built with their own switches
define program
$(B)/$(1)/%.o: % $(HEAD) $(GCH)
	@mkdir -p $$(dir $$@)
	$(CCP) $$(OPT) $(3) -c -o $$@ $$<
$(B)/$(1).elf: $$(call o,$(1),$(2)) gc/link.ld
	$(LLD) -T gc/link.ld --gc-sections -Map=$(B)/$(1).map -o $$@ $$(call o,$(1),$(2))
	$(LLVM)/llvm-nm $$@ > $(B)/$(1).sym
	$(LLVM)/llvm-size $$@
endef
$(eval $(call program,sametest,$(SYS) $(ENG) host/same.c,-DTEXTS))
$(eval $(call program,egbench,$(SYS) $(ENG) engine/eg.c host/egtest.c,-DTEXTS))
$(eval $(call program,pegbench,$(SYS) $(ENG) $(SOLV) host/pegtest.c,-DTEXTS))
$(eval $(call program,matchtest,$(SYS) $(ENG) $(SOLV) host/match.c,-DTEXTS))
GAME := $(ENG) $(SOLV) engine/review_p.c shared/ui.c shared/panel.c shared/show.c shared/text.c shared/files.c screen/fonts.c screen/layout.c dxtiles/dxtiles.c dxtiles/dxdata.c gc/video_gc.c gc/gx.c gc/in_gc.c gc/t3.c gc/card.c gc/main.c
$(eval $(call program,magpie,$(SYS) $(GAME),-DTEXTS))
$(eval $(call program,john,$(SYS) $(GAME),-DTEXTS -DJOHN))
$(eval $(call program,robot,$(SYS) $(GAME) gc/robot.c,-DTEXTS -DROBOT))
.SECONDARY:
