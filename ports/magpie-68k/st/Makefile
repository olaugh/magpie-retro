# MAGPIE for the Atari ST: make COMMON=/path/to/common; what is what: README.md
COMMON ?= ../../common
B ?= /private/tmp/claude-501/m68k/st
ENG = ../engine2
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); gccbug.pl looks at every program linked
CC = m68k-elf-gcc -m68000 -Os -fno-late-combine-instructions -fomit-frame-pointer -ffreestanding --param=min-pagesize=0 -fno-builtin -fno-tree-loop-distribute-patterns -DPOINTER -DFONTS_ST -Wall -Wextra -Wno-misleading-indentation -Isrc -I$(ENG)/src -I$(COMMON)
OBJ = $(addprefix $B/,st0.o start_.o main.o desk.o side.o store.o st.o log.o ptr.o pix.o pix68.o text.o plays.o theme.o layout.o board.o fonts.o review.o sim.o nerf2.o nerf_N.o nerf_C.o)
LIB = $B/engine68.o $(addprefix $(ENG)/build/NWL23/,open68.o game.o search68.o setup68.o load68.o leaves4.o leaves68.o)
all: $B/MAGPIE.PRG $B/START.PRG
$B/ok:
	mkdir -p $B; touch $@
$B/%.o: src/%.c src/desk.h src/draw.h src/mach.h src/limits.h src/fonts.h Makefile $B/ok
	$(CC) -c $< -o $@
$B/pix.o $B/text.o $B/board.o: CC += -O2
$B/%.o: src/%.s $B/ok
	$(CC) -c $< -o $@
$B/start_.o: $B/ok
	echo '' | $(CC) -x c -c - -o $@
$B/review.o: $(COMMON)/review.c $B/ok
	$(CC) -w -c $< -o $@
# every play of a simulation gets ten samples before the leaders are looked at (DESKTOP.md); common/sim.c itself says so since 21:35 on 24 December
$B/sim.o: $(COMMON)/sim.c $B/ok
	$(CC) -DASM68 -DCLOCKS -DFIRST=10 -w -c $< -o $@
# the rated players' numbers of both lexica in one program: the engine's two nerf.o with their names told apart
$B/nerf_N.o $B/nerf_C.o: $B/nerf_%.o: $B/ok
	m68k-elf-objcopy $(foreach s,nerf nseed nerf_start nerf_place nerf_finish,--redefine-sym $s=$s_$*) $(ENG)/build/$(if $(filter N,$*),NWL23,CSW24)/nerf.o $@
$B/engine68.o: $(ENG)/build/NWL23/engine68.o $B/ok
	m68k-elf-objcopy --globalize-symbol=pegadj $< $@
$B/magpie.elf: $(OBJ) $(LIB)
	$(CC) -nostdlib -Wl,--emit-relocs -T ../tools/exe/st.ld -o $@ $(OBJ) $(LIB) -lgcc
	perl ../tools/gccbug.pl $@
	m68k-elf-nm $@ > $B/magpie.sym
$B/magpie.prg_: $B/magpie.elf ../tools/exe/elf2exe.py
	python3 -I ../tools/exe/elf2exe.py st $< $@
# packed: the disk with CSW24 needs the room, for a saved game with its review
$B/pack: ../tools/exe/pack.c $B/ok
	cc -O2 -o $@ $<
$B/unpack.bin: ../tools/exe/unpack.s $B/ok
	$(CC) -c $< -o $B/unpack.o; m68k-elf-objcopy -O binary $B/unpack.o $@
$B/MAGPIE.PRG: $B/magpie.prg_ $B/unpack.bin $B/pack
	$B/pack $< $B/unpack.bin $@
$B/start.elf: $B/start.o
	$(CC) -nostdlib -Wl,--emit-relocs -T ../tools/exe/st.ld -e 0 -o $@ $<
$B/START.PRG: $B/start.elf
	python3 -I ../tools/exe/elf2exe.py st $< $@
.SECONDARY:
.PHONY: all
# the folder for a hard disk, and the disks
TAB = $(ENG)/build
all: disks
disks: $B/NWL23.ST $B/CSW24.ST $B/EXTRA.ST $B/hd/ok
# the rated players of CSW24, which have no room on its disk (and need 2 MB)
$B/EXTRA.ST: $B/ok
	python3 -I ../tools/exe/mkst.py $@ $(TAB)/CSW24/CSW24.wk=CSW24.WK
$B/%.ST: $B/MAGPIE.PRG $B/START.PRG
	python3 -I ../tools/exe/mkst.py $@ $B/START.PRG=AUTO/START.PRG $B/MAGPIE.PRG=MAGPIE.PRG $(TAB)/$*/$*.d68=$*.D68 $(TAB)/$*/$*.lv4=$*.LV4 $(if $(filter NWL23,$*),$(TAB)/$*/$*.wk=$*.WK)
$B/hd/ok: $B/MAGPIE.PRG
	mkdir -p $B/hd; rm -f $B/hd/MAGPIE.SAV; cp $< $B/hd/MAGPIE.PRG
	for l in NWL23 CSW24; do cp $(TAB)/$$l/$$l.d68 $B/hd/$$l.D68; cp $(TAB)/$$l/$$l.lv4 $B/hd/$$l.LV4; cp $(TAB)/$$l/$$l.wk $B/hd/$$l.WK; cp $(TAB)/$$l/$$l.lvs $B/hd/$$l.LVS; done; touch $@
.PHONY: disks
# a change of the compiler's options makes everything again
$(OBJ) $B/engine68.o $B/start.o: Makefile
