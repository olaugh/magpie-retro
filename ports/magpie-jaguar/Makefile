# MAGPIE for the Atari Jaguar. See README.md. make: build/magpie.j64; make build/robot.j64, build/bench.j64: the tests' programs; make -C emu drive: the emulator
CC = m68k-elf-gcc
B = build
DEF = -DPRES=21600 -DMAXTOP=32 -DARMS=11 -DNBEST=10 -DMAXPLIES=4 -DSIMMAX=60000 -DENDPLAY=60 -DENDREVIEW=120 -DENDDEEP=600 -DBAGPLAYS=8 -DBAGTIME=30 -DCLOCKS -DHEATMAP -DHEAT8 -DN64UI -DREPLIES=5 -DSIMSHOW -DSIMPIECE=1 -DCOUNT=u16 -DWIDE="unsigned long long"
F = -m68000 -fno-builtin -ffreestanding -fomit-frame-pointer -fno-ivopts -fno-late-combine-instructions -ffunction-sections -fdata-sections -fcommon -std=gnu99 -w -DASM68 -DJAG $(DEF) -Ijag/inc -Iengine -Ishared -Iscreen -Icommon -Ijag -Ibuild $(X)
HEAD = $(wildcard engine/*.h shared/*.h screen/*.h common/*.[ch] common/build/*.h jag/*.h) build/search_gpu.h build/search_dsp.h Makefile
ENG = build/engine68.c:-O1 common/game.c:-Os engine/nerf_j.c:-Os engine/nerfc_j.c:-Os shared/sim.c:-Os shared/heat.c:-Os
SYS = jag/jag.c:-O2 jag/words.c:-O2 jag/out.c:-Os
GAME = $(ENG) $(SYS) engine/review_j.c:-Os shared/ui.c:-Os shared/show.c:-O2 shared/panel.c:-Os shared/text.c:-Os shared/files.c:-Os screen/layout.c:-Os screen/fonts.c:-Os build/rackjag.c:-Os jag/draw.c:-O2 jag/video.c:-O2 jag/in_jag.c:-Os jag/main.c:-Os
ASM = jag/start.s jag/libc.s engine/search68.s engine/setup68.s engine/leaves68.s engine/leaves4.s
all: $(B)/magpie.j64
$(B)/engine68.c: common/engine.c tools/patch.py
	@mkdir -p $(B)
	python3 -I tools/patch.py $< $@
$(B)/search_gpu.h: gpu/search.gas tools/jasm.py
	@mkdir -p $(B)
	python3 -I tools/jasm.py $< $@ GPUSEARCH
$(B)/search_dsp.h: gpu/search.gas tools/jasm.py
	@mkdir -p $(B)
	python3 -I tools/jasm.py -dsp $< $@ DSPSEARCH
$(B)/rackjag.c: common/rackfont.c tools/mkfonts.py
	@mkdir -p $(B)
	python3 -I tools/mkfonts.py $< $@
# program NAME, its sources with their switches, more switches, more data for the cartridge; every program has its own objects
define program
$(B)/$(1)/%.o: %.c $(HEAD)
	@mkdir -p $$(dir $$@)
	$(CC) $(F) $(3) $$(patsubst $$<:%,%,$$(filter $$<:%,$(2))) -c -o $$@ $$<
$(B)/$(1)/%.o: %.s Makefile
	@mkdir -p $$(dir $$@)
	$(CC) -m68000 -Wa,--defsym,BRAMSIZE=1088 -c -o $$@ $$<
$(B)/$(1).elf: $$(patsubst %,$(B)/$(1)/%.o,$$(basename $(ASM) $$(foreach x,$(2),$$(firstword $$(subst :, ,$$x))))) jag/cart.ld
	$(CC) -m68000 -nostdlib -Wl,--gc-sections -Wl,--no-warn-rwx-segments -Wl,-Map,$(B)/$(1).map -T jag/cart.ld -o $$@ $$(filter %.o,$$^) -lgcc
	m68k-elf-nm -n $$@ > $(B)/$(1).sym
	tools/gccbug.sh $$@
	m68k-elf-size $$@ | tail -1
$(B)/$(1).j64: $(B)/$(1).elf tools/mkrom.py $(4)
	python3 -I tools/mkrom.py $$@ $$< words $(4)
endef
$(eval $(call program,magpie,$(GAME),,))
$(eval $(call program,robot,$(GAME) jag/robot.c:-Os,-DROBOT,))
$(eval $(call program,benchN,$(ENG) $(SYS) jag/bench.c:-Os,-DBENCH,words/NWL23.pos))
$(eval $(call program,benchC,$(ENG) $(SYS) jag/bench.c:-Os,-DBENCH,words/CSW24.pos))
.PHONY: all
.SECONDARY:
