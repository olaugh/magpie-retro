# MAGPIE for the Amiga 500: make, make disks, make test. Everything built goes to $(B), what is to be used to dist/
# the engine, the game and the review as this port was made with them: a frozen copy, for ../../common goes on (common/README)
COMMON ?= $(CURDIR)/common
B ?= /private/tmp/claude-501/m68k/am
ENG = ../engine2
TAB ?= $(ENG)/build
D = ../tools/draw
X = ../tools/exe
PY = python3 -I
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); gccbug.pl looks at every program linked
CC = m68k-elf-gcc -m68000 -Os -fno-late-combine-instructions -fomit-frame-pointer -ffreestanding --param=min-pagesize=0 -fno-builtin -fno-tree-loop-distribute-patterns -DFONTS_AMIGA -DMAGPIE_AMIGA
W = -Wall -Wextra -Wno-misleading-indentation -Wno-missing-field-initializers -Wno-unused-parameter
I = -Isrc -I../tools/mach -I$D -I$(ENG)/src -I$(COMMON)
OWN = main play ui grid board am low log
DRAW = pix theme text plays layout fonts
ENGC = -m68000 -O2 -fno-late-combine-instructions -fno-builtin -ffreestanding -fomit-frame-pointer --param=min-pagesize=0 -w -DASM68 -DCLOCKS -I$(ENG)/src -I$(COMMON)
OBJ = $(addprefix $B/,am0.o $(addsuffix .o,$(OWN) $(DRAW)) pix68.o engine68.o open68.o game.o sim.o review.o nerf_n.o nerf_c.o search68.o setup68.o load68.o leaves4.o leaves68.o)
H = $(wildcard src/*.h $D/*.h ../tools/mach/*.h $(COMMON)/*.h)
all: $B/MAGPIE
$B/ok: ; mkdir -p $B; touch $@
$B/%.o: src/%.c $B/ok $H ; $(CC) $W $I -c $< -o $@
$B/%.o: src/%.s $B/ok ; $(CC) -c $< -o $@
$(addprefix $B/,pix.o text.o board.o grid.o): CC += -O2
$(addprefix $B/,$(addsuffix .o,$(DRAW))): $B/%.o: $D/%.c $B/ok $H ; $(CC) $I -c $< -o $@
# the letters' pictures go to chip memory (a hunk of their own): with 1 MB the rest, where the larger tables must lie, is the tighter of the two
$B/chip_%.o: $B/%.o ; m68k-elf-objcopy --rename-section .rodata=.chip,alloc,load,data,contents $< $@
$B/pix68.o: $D/pix68.s $B/ok ; $(CC) -c $< -o $@
$B/engine68.c: $(COMMON)/engine.c $(ENG)/tools/patch.py tools/bothlex.py $B/ok ; $(PY) $(ENG)/tools/patch.py $< $B/engine68a.c; $(PY) tools/bothlex.py $B/engine68a.c $@
$B/engine68.o: $B/engine68.c $(wildcard $(ENG)/src/*.h) ; m68k-elf-gcc $(ENGC) -DBOTHLEX -c $< -o $@
$B/open68.o: $(ENG)/src/open68.c $(ENG)/src/magpie68.h ; m68k-elf-gcc $(ENGC) -Os -c $< -o $@
$(addprefix $B/,game.o sim.o): $B/%.o: $(COMMON)/%.c $H ; m68k-elf-gcc $(ENGC) -c $< -o $@
$B/review68.c: $(COMMON)/review.c tools/bothsides.py $B/ok ; $(PY) tools/bothsides.py $< $@
$B/review.o: $B/review68.c $H ; m68k-elf-gcc $(ENGC) -Os -c $< -o $@
$B/nerf_n.o: $(COMMON)/nerf.c ; m68k-elf-gcc $(ENGC) -fcommon -DDICT_NWL23 -Dnerf_start=nerf_start_n -Dnerf_place=nerf_place_n -Dnerf_finish=nerf_finish_n -c $< -o $@
$B/nerf_c.o: $(COMMON)/nerf.c ; m68k-elf-gcc $(ENGC) -fcommon -DDICT_CSW24 -Dnerf_start=nerf_start_c -Dnerf_place=nerf_place_c -Dnerf_finish=nerf_finish_c -c $< -o $@
$(addprefix $B/,search68.o setup68.o load68.o leaves4.o leaves68.o): $B/%.o: $(ENG)/src/%.s $B/ok ; m68k-elf-gcc -m68000 -c $< -o $@
LINK = $(patsubst $B/fonts.o,$B/chip_fonts.o,$(patsubst $B/low.o,$B/chip_low.o,$(OBJ)))
$B/magpie.elf: $(LINK) $X/amiga.ld ; m68k-elf-gcc -m68000 -nostdlib --param=min-pagesize=0 -Wl,--emit-relocs -T $X/amiga.ld -o $@ $(LINK) -lgcc && perl ../tools/gccbug.pl $@ && m68k-elf-nm $@ > $B/magpie.sym
$B/MAGPIE: $B/magpie.elf ; $(PY) $X/elf2exe.py amiga $< $@
low: ; COMMON=$(COMMON) $(PY) tools/mklow.py
.PHONY: all low disks test
include disks.mk
# a change of the compiler's options makes everything again
$(LINK): Makefile
