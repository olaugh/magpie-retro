# The programs for the console; read by ../Makefile
LLVM ?= /opt/homebrew/opt/llvm/bin
LLD ?= /opt/homebrew/Cellar/llvm@18/18.1.8/bin/ld.lld
OPT ?= -O2
TARGET := --target=powerpc-unknown-elf -mcpu=750 -fno-pic -fno-jump-tables -Wno-unused-command-line-argument
CCP := $(LLVM)/clang $(TARGET) -ffreestanding -fno-builtin -ffunction-sections -fdata-sections -fcommon -fno-strict-aliasing -std=gnu99 -w -DGC -DWII $(DEF) -Iwii/inc $(INC)
SYS := wii/start.S wii/sys.c wii/ios.c wii/libc.c wii/data_wii.c wii/words.S
WIIH := $(wildcard wii/*.h wii/inc/*)
WORDFILES := $(foreach x,NWL23 CSW24,$(foreach e,GR LV WK,$(B)/words/$(x).$(e)))
o = $(patsubst %,$(B)/$(1)/%.o,$(2))
$(B)/words/%: words/% tools/mkwords.py
	@mkdir -p $(B)/words
	python3 tools/mkwords.py $(B)/words $<
$(B)/%.dol: $(B)/%.elf tools/mkdol.py
	python3 tools/mkdol.py $< $@
# one rule for each program: its objects have their own directory, for they are built with their own switches
define program
$(B)/$(1)/%.o: % $(HEAD) $(WIIH)
	@mkdir -p $$(dir $$@)
	$(CCP) $$(OPT) $(3) -c -o $$@ $$<
$(B)/$(1)/wii/words.S.o: $(WORDFILES)
$(B)/$(1).elf: $$(call o,$(1),$(2)) wii/link.ld
	$(LLD) -T wii/link.ld --gc-sections -Map=$(B)/$(1).map -o $$@ $$(call o,$(1),$(2))
	$(LLVM)/llvm-nm $$@ > $(B)/$(1).sym
	$(LLVM)/llvm-size $$@
endef
$(eval $(call program,sametest,$(SYS) $(ENG) host/same.c,-DTEXTS))
$(eval $(call program,egbench,$(SYS) $(ENG) engine/eg.c host/egtest.c,-DTEXTS))
$(eval $(call program,pegbench,$(SYS) $(ENG) $(SOLV) host/pegtest.c,-DTEXTS))
$(eval $(call program,matchtest,$(SYS) $(ENG) $(SOLV) host/match.c,-DTEXTS))
GAME := $(ENG) $(SOLV) engine/review_p.c shared/ui.c shared/panel.c shared/show.c shared/text.c shared/files.c screen/fonts.c screen/layout.c dxtiles/dxtiles.c dxtiles/dxdata.c wii/video_wii.c wii/gx.c wii/in_wii.c wii/t3.c wii/sd.c wii/bt.c wii/main.c
$(eval $(call program,magpie,$(SYS) $(GAME),-DTEXTS))
$(eval $(call program,john,$(SYS) $(GAME),-DTEXTS -DJOHN))
$(eval $(call program,robot,$(SYS) $(GAME) wii/robot.c,-DTEXTS -DROBOT))
.SECONDARY:
