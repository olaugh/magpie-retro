# magpie-neogeo. make emu (once); make timing [DICT=CSW24|NWL23] [ROOM=bytes]; the rest in DESIGN.md
C = snap/common
DICT ?= CSW24
BR ?= 1088
ROOM ?= 20000
CC = m68k-elf-gcc
B = build
F = -m68000 -O2 -fno-builtin -ffreestanding -fomit-frame-pointer -w -DASM68 -DCLOCKS -DDICT_$(DICT) -Isrc -Iengine/src -I$(C) -DBRAMSIZE=$(BR) -DWK_CSW=0x2AD000 -DWK_NWL=0x279B00 $(X)
.PHONY: emu timing
emu:
	tools/mkemu.sh
T = $(B)/t_$(DICT)$(N)
timing:
	mkdir -p $T; python3 -I engine/tools/patch.py $(C)/engine.c $T/engine68.c
	for f in $T/engine68.c:-O1 $(C)/game.c:-Os $(C)/nerf.c:-Os $(C)/sim.c:-Os src/words.c:-O2; do $(CC) $(F) $${f#*:} -c -o $T/`basename $${f%:*} .c`.o $${f%:*} || exit 1; done
	$(CC) $(F) -DROOM=$(ROOM) -DLEX=L_$(DICT) $(TX) -c -o $T/timing.o test/timing.c
	for f in engine/src/search68.s engine/src/setup68.s engine/src/leaves68.s src/start.s src/tables.s; do $(CC) -m68000 -Wa,--defsym,BRAMSIZE=$(BR) -c -o $T/`basename $$f .s`.o $$f || exit 1; done
	printf '.section .tables,"a"\n.globl posfile\nposfile: .incbin "snap/words/$(DICT)$(POS).pos"\n' > $T/pos.s; $(CC) -m68000 -c -o $T/pos.o $T/pos.s
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -Wl,--defsym,romsize=0x300000 -T src/cart.ld -o $T/p.elf $T/start.o $(filter-out $T/start.o,$(addprefix $T/,engine68.o game.o nerf.o sim.o words.o timing.o search68.o setup68.o leaves68.o tables.o pos.o)) -lgcc
	m68k-elf-objcopy -O binary $T/p.elf $T/p.bin; m68k-elf-nm -n $T/p.elf > $T/p.sym; m68k-elf-size $T/p.elf
	head -c 131072 /dev/zero > $T/zero; python3 -I tools/mkneo.py $T/timing.neo TIMING $T/p.bin $T/zero $T/zero $(B)/CSW24.bank $(B)/NWL23.bank
# the game: make game L=1|2 (layout) DICT=...
L ?= 2
G = $(B)/g$(L)_$(DICT)$(N)
GF = $(F) -DLAYOUT=$(L) -DLEX=L_$(DICT) -DLEXNAME='"$(DICT)"' -I$(B)/l$(L)
game:
	mkdir -p $G $(B)/l$(L); python3 -I tools/mkgfx.py $(L) $(B)/l$(L)/c.bin $(B)/l$(L)/gfx.h
	python3 -I engine/tools/patch.py $(C)/engine.c $G/engine68.c; for f in panel hint keep app; do python3 -I tools/patch.py $(C)/$$f.c $G/$$f.c || exit 1; done
	for f in $G/engine68.c:-O1 $(C)/game.c:-Os $(C)/nerf.c:-Os $(C)/sim.c:-Os $G/app.c:-Os $(C)/review.c:-Os $G/keep.c:-Os $G/panel.c:-Os $G/hint.c:-Os src/words.c:-O2 $(MAINC):-O2 src/save.c:-Os $(C)/font.c:-Os; do $(CC) $(GF) $${f#*:} -c -o $G/`basename $${f%:*} .c`.o $${f%:*} || exit 1; done
	$(CC) $(GF) -O2 -fno-ivopts -c -o $G/neo.o src/neo.c
	for f in engine/src/search68.s engine/src/setup68.s engine/src/leaves68.s src/start.s src/tables.s; do $(CC) -m68000 -Wa,--defsym,BRAMSIZE=$(BR) -c -o $G/`basename $$f .s`.o $$f || exit 1; done
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -Wl,--defsym,romsize=0x300000 -Wl,-Map,$G/map -T src/cart.ld -o $G/p.elf $(addprefix $G/,start.o engine68.o game.o nerf.o sim.o app.o review.o keep.o panel.o hint.o words.o neo.o $(basename $(notdir $(MAINC))).o save.o font.o search68.o setup68.o leaves68.o tables.o) -lgcc
	m68k-elf-objcopy -O binary $G/p.elf $G/p.bin; m68k-elf-nm -n $G/p.elf > $G/p.sym; tools/gccbug.sh $G/p.elf; m68k-elf-size $G/p.elf
	head -c 131072 /dev/zero > $G/zero; SET=$G/set python3 -I tools/mkneo.py $G/magpie.neo MAGPIE $G/p.bin $(B)/l$(L)/c.bin $G/zero $(B)/CSW24.bank $(B)/NWL23.bank
MAINC ?= src/main.c
.PHONY: game
# the sample positions: make demo L=1|2
D = $(B)/d$(L)
demo:
	mkdir -p $D $(B)/l$(L); python3 -I tools/mkgfx.py $(L) $(B)/l$(L)/c.bin $(B)/l$(L)/gfx.h; $(CC) $(GF) -O2 -fno-ivopts -c -o $D/neo.o src/neo.c; $(CC) $(GF) -c -o $D/demo.o test/demo.c; $(CC) -m68000 -Wa,--defsym,BRAMSIZE=$(BR) -c -o $D/start.o src/start.s
	$(CC) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -Wl,--defsym,romsize=0x300000 -T src/cart.ld -o $D/p.elf $D/start.o $D/neo.o $D/demo.o -lgcc; tools/gccbug.sh $D/p.elf
	m68k-elf-objcopy -O binary $D/p.elf $D/p.bin; m68k-elf-nm -n $D/p.elf > $D/p.sym; head -c 131072 /dev/zero > $D/zero; python3 -I tools/mkneo.py $D/demo.neo DEMO $D/p.bin $(B)/l$(L)/c.bin $D/zero $(B)/CSW24.bank $(B)/NWL23.bank
.PHONY: demo
