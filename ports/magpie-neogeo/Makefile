# MAGPIE for the Neo Geo. See README.md. make: build/magpie.neo; make build/magpie-john.neo: the owner's version; make emu: the emulator for the tests
CC = m68k-elf-gcc
B = build
BR = 1088
DEF = -DMAXTOP=32 -DARMS=11 -DNBEST=10 -DMAXPLIES=4 -DSIMMAX=60000 -DLOWTIME=15 -DCLOCKS -DHEATMAP -DN64UI -DSIMSHOW -DSIMPIECE=1 -DCOUNT=u16 -DWIDE="unsigned long long" -DLAZY -DFEWBEST -DSCRATCH -DBRAMSIZE=$(BR) -DWK_CSW=0x2AD000 -DWK_NWL=0x279B00
F = -m68000 -fno-builtin -ffreestanding -fomit-frame-pointer -fno-ivopts -fno-late-combine-instructions -ffunction-sections -fdata-sections -fcommon -std=gnu99 -w -DASM68 $(DEF) -Isrc -Isrc/inc -Iengine/src -Ishared -Iscreen -Icommon -Ibuild/gfx $(X)
HEAD = $(wildcard engine/src/*.h shared/*.h screen/*.h common/*.[ch] common/build/*.h src/*.h) build/gfx/gfx.h Makefile
ENG = build/engine68.c:-O1 common/game.c:-Os engine/src/nerf_j.c:-Os engine/src/nerfc_j.c:-Os shared/sim.c:-Os src/words.c:-O2
GAME = $(ENG) shared/heat.c:-O2 engine/src/review_j.c:-Os shared/ui.c:-Os shared/show.c:-O2 shared/panel.c:-Os shared/text.c:-Os shared/files.c:-Os screen/layout.c:-Os src/neo.c:-O2 src/in_neo.c:-Os src/main.c:-Os
ASM = src/start.s src/libc.s src/tables.s engine/src/search68.s engine/src/setup68.s engine/src/leaves68.s
BANKS = $(B)/CSW24.bank $(B)/NWL23.bank
all: $(B)/magpie.neo
$(B)/engine68.c: common/engine.c tools/patch68.py
	@mkdir -p $(B)
	python3 -I tools/patch68.py $< $@
$(B)/gfx/gfx.h: tools/mkgfx.py screen/fonts.c common/rackfont.c
	@mkdir -p $(B)/gfx
	python3 -I tools/mkgfx.py $(B)/gfx/c.bin $@
$(B)/blank.s1:
	head -c 131072 /dev/zero > $@
# program NAME, its sources with their switches, more switches, more assembler; every program has its own objects
define program
$(B)/$(1)/%.o: %.c $(HEAD)
	@mkdir -p $$(dir $$@)
	$(CC) $(F) $(3) $$(patsubst $$<:%,%,$$(filter $$<:%,$(2))) -c -o $$@ $$<
$(B)/$(1)/%.o: %.s Makefile
	@mkdir -p $$(dir $$@)
	$(CC) -m68000 -Wa,--defsym,BRAMSIZE=$(BR) -c -o $$@ $$<
$(B)/$(1).elf: $$(patsubst %,$(B)/$(1)/%.o,$$(basename $(ASM) $(4) $$(foreach x,$(2),$$(firstword $$(subst :, ,$$x))))) src/cart.ld
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -Wl,--defsym,romsize=0x300000 -Wl,-Map,$(B)/$(1).map -T src/cart.ld -o $$@ $$(filter %.o,$$^) -lgcc
	m68k-elf-nm -n $$@ > $(B)/$(1).sym
	tools/gccbug.sh $$@
	m68k-elf-size $$@ | tail -1
$(B)/$(1).neo: $(B)/$(1).elf $(BANKS) $(B)/blank.s1 tools/mkneo.py
	m68k-elf-objcopy -O binary $$< $(B)/$(1).bin
	SET=$(B)/$(1).set python3 -I tools/mkneo.py $$@ MAGPIE $(B)/$(1).bin $(B)/gfx/c.bin $(B)/blank.s1 $(BANKS)
endef
$(eval $(call program,magpie,$(GAME),,))
$(eval $(call program,magpie-john,$(GAME),-DJOHN,))
.PHONY: all emu timing
# the search by itself over positions of the desktop's (tools/time.sh): DICT, ROOM bytes of work space, POS a file of snap/words, N a name, TX more switches
DICT ?= CSW24
ROOM ?= 19000
T = $(B)/t_$(DICT)$(N)
timing: $(B)/engine68.c $(BANKS) $(B)/blank.s1
	mkdir -p $T
	for f in $(ENG); do $(CC) $(F) $${f#*:} -c -o $T/`basename $${f%:*} .c`.o $${f%:*} || exit 1; done
	$(CC) $(F) -Os -DROOM=$(ROOM) -DLEX=$(if $(filter CSW24,$(DICT)),1,0) $(TX) -c -o $T/timing.o test/timing.c
	for f in $(ASM); do $(CC) -m68000 -Wa,--defsym,BRAMSIZE=$(BR) -c -o $T/`basename $$f .s`.o $$f || exit 1; done
	printf '.section .tables,"a"\n.globl posfile\nposfile: .incbin "snap/words/$(DICT)$(POS).pos"\n' > $T/pos.s; $(CC) -m68000 -c -o $T/pos.o $T/pos.s
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -Wl,--defsym,romsize=0x300000 -T src/cart.ld -o $T/p.elf $T/start.o $(addprefix $T/,engine68.o game.o nerf_j.o nerfc_j.o sim.o words.o timing.o search68.o setup68.o leaves68.o tables.o libc.o pos.o) -lgcc
	tools/gccbug.sh $T/p.elf
	m68k-elf-objcopy -O binary $T/p.elf $T/p.bin; m68k-elf-nm -n $T/p.elf > $T/p.sym
	python3 -I tools/mkneo.py $T/timing.neo TIMING $T/p.bin $(B)/blank.s1 $(B)/blank.s1 $(BANKS)
.SECONDARY:
emu:
	tools/mkemu.sh
