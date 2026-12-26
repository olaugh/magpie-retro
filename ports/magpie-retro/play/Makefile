# MAGPIE for the Genesis: make [DICT=NWL23]  -> build/magpie.bin
DICT ?= NWL23
C = ../../common
CC = m68k-elf-gcc
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); gccbug.pl looks at every program linked
F = -m68000 -O2 -fno-late-combine-instructions -fno-builtin -ffreestanding -fomit-frame-pointer -I. -DFASTGEN='"fast68.h"' -DCLOCKS -DDICT_$(DICT) -DLEXNAME='"$(DICT)"' $(X)
O = build/boot.o build/md.o build/big.o build/panel.o build/app.o build/font.o build/tilefont.o build/rackfont.o build/game.o build/review.o build/keep.o build/engine.o build/nerf.o build/sim.o build/hint.o build/gen68k.o build/shadow68.o build/leaves68.o
build/magpie.bin: build/magpie.elf
	m68k-elf-objcopy -O binary $< $@
	python3 -I sum.py $@
build/magpie.elf: $(O) linker.ld
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T linker.ld -o $@ $(O) -lgcc
	perl ../tools/gccbug.pl $@
build/shadow68.o: shadow68.s
	$(CC) -m68000 -c -o $@ $<
build/leaves68.o: leaves68.s
	$(CC) -m68000 -c -o $@ $<
build/gen68k.o: gen68k.s
	$(CC) -m68000 -c -o $@ $<
build/engine.o: fast68.h
build/boot.o: boot.s build/lex.bin build/lvs.bin build/wk.bin
	$(CC) -m68000 -c -o $@ boot.s
build/lex.bin: $(C)/build/$(DICT).gen.lex
	mkdir -p build; cp $< $@
build/wk.bin: $(C)/build/$(DICT).wk
	cp $< $@
build/lvs.bin: $(C)/build/$(DICT).gen.lvs
	cp $< $@
build/%.o: %.c screen.h $(C)/app.h $(C)/big.h $(C)/engine.h $(C)/keep.h platform.h
	$(CC) $(F) -c -o $@ $<
build/%.o: $(C)/%.c screen.h $(C)/app.h $(C)/big.h $(C)/engine.h $(C)/game.h $(C)/keep.h platform.h
	$(CC) $(F) -c -o $@ $<
# a change of the compiler's options makes everything again
$(filter-out build/boot.o,$(O)): Makefile
build/panel.o: $(C)/words.c
