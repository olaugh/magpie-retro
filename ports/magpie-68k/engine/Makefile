# MAGPIE's engine for the 68000. make tables objects check bench; COMMON: common/ or a frozen copy of it, only read
COMMON ?= ../../common
OUT ?= build
DICT ?= NWL23
WORDS ?= ../../words
M68K ?= m68k-elf-
CC68 = $(M68K)gcc
PY = python3 -I
F68 = -m68000 -O2 -fno-builtin -ffreestanding -fomit-frame-pointer -w -DASM68 -DCLOCKS -DDICT_$(DICT) -Isrc -I$(COMMON)
O = $(OUT)/$(DICT)
T = $(COMMON)/build/$(DICT)
OBJ = $(addprefix $O/,engine68.o open68.o game.o nerf.o sim.o search68.o setup68.o leaves4.o leaves68.o)
HOSTF = -O2 -DHOST -w -DDICT_$(DICT) -I$(COMMON)
GAMES ?= 6
R68 ?=
.PHONY: all tables lib check check68 checkasm bench jobs loss clean
all: tables lib
tables: $O/$(DICT).d68 $O/$(DICT).lv4 $O/$(DICT).lvs $O/$(DICT).wk
lib: $O/libmagpie68.a
$O:
	mkdir -p $@
$(OUT)/mk%: tools/mk%.cpp | $O
	c++ -O2 -std=c++17 -w -o $@ $<
# WORDS/LEX.txt: one word a line, capitals. It is not in this directory: say where
$O/$(DICT).d68: $(OUT)/mkdawg68
	$< $(WORDS)/$(DICT).txt $@
$O/$(DICT).lv4: $(OUT)/mkleaves68 $T.gen.lvs
	$< $T.gen.lvs $@
$O/$(DICT).lvs: $T.gen.lvs | $O
	cp $< $@
$O/$(DICT).wk: $T.wk | $O
	cp $< $@
$O/engine68.c: $(COMMON)/engine.c tools/patch.py | $O
	$(PY) tools/patch.py $< $@
$O/engine68.o: $O/engine68.c $(wildcard src/*.h)
	$(CC68) $(F68) -c -o $@ $<
$O/open68.o: src/open68.c src/magpie68.h | $O
	$(CC68) $(F68) -c -o $@ $<
$O/%.o: $(COMMON)/%.c | $O
	$(CC68) $(F68) -c -o $@ $<
$O/%.o: src/%.s | $O
	$(CC68) -m68000 -c -o $@ $<
$O/libmagpie68.a: $(OBJ)
	rm -f $@
	$(M68K)ar rcs $@ $(OBJ)
# the host: the frozen engine writes its answers for some games of positions, the new one compares. GAMES=300: 50000 searches
$O/pos_old: test/pos.c $O/engine68.c
	cc $(HOSTF) -DFROZEN -I$(COMMON)/host -o $@ test/pos.c $(COMMON)/engine.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
$O/pos_new: test/pos.c $O/engine68.c $(wildcard src/*.h)
	cc $(HOSTF) -Isrc -o $@ test/pos.c $O/engine68.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
check: $O/pos_old $O/pos_new $O/$(DICT).d68
	$O/pos_old $T.gen.lex $T.gen.lvs $T.wk 0 $(GAMES) $O/ref
	$O/pos_new $O/$(DICT).d68 $T.gen.lvs $T.wk 0 $(GAMES) $O/ref
# the emulated 68000 (tools/mkr68.sh). R68="-st" or "-am 2": with a machine's wait states
$(OUT)/r68: tools/r68.cpp tools/mkr68.sh
	tools/mkr68.sh $(OUT)
LINK = $(CC68) -m68000 -nostdlib -Wl,--no-warn-rwx-segments -T test/bench.ld -o
D68 = -DD68AT=0x60000 -DLVSAT=0x200000 -DWKAT=0x280000 -DREFAT=0x300000 -DLV4AT=0x2F0000
LIBO = $(filter-out $O/engine68.o,$(OBJ))
# the same positions as check, in assembly
check68: $(OUT)/r68 $(OBJ) $O/pos_old tables
	$O/pos_old $T.gen.lex $T.gen.lvs $T.wk 0 $(GAMES) $O/ref
	$(CC68) $(F68) $(D68) -DTARGET -DMAIN -DFIRSTG=0 -DGAMES=$(GAMES) -c -o $O/t_pos.o test/pos.c
	$(CC68) $(F68) $(D68) -DMAIN -c -o $O/t_bench.o test/bench68.c
	$(CC68) -m68000 -c -o $O/start.o test/start.s
	$(LINK) $O/pos.elf $O/start.o $O/t_pos.o $O/t_bench.o $O/engine68.o $(filter-out $O/open68.o,$(LIBO)) -lgcc
	$(M68K)objcopy -O binary $O/pos.elf $O/pos.bin
	$(OUT)/r68 $O/pos.bin $O/$(DICT).d68@60000 $T.gen.lvs@200000 $T.wk@280000 $O/ref@300000
# every assembly routine beside its C, in games of the engine with itself
checkasm: $(OUT)/r68 $(OBJ) tables
	$(CC68) $(F68) $(D68) -DLEAF5=1 -DCHECK68 -DGAMES=$(GAMES) -c -o $O/c_bench.o test/bench68.c
	$(CC68) $(F68) $(D68) -DCHECK68 -c -o $O/c_engine.o $O/engine68.c
	$(CC68) -m68000 -c -o $O/start.o test/start.s
	$(LINK) $O/ck.elf $O/start.o $O/c_bench.o $O/c_engine.o $(LIBO) -lgcc
	$(M68K)objcopy -O binary $O/ck.elf $O/ck.bin
	$(OUT)/r68 $O/ck.bin $O/$(DICT).d68@60000 $T.gen.lvs@200000 $O/$(DICT).lv4@2F0000 | tail -1
# clocks a turn in 1 MB; jobs: a simulation, an endgame, one tile in the bag. HZ=8000000 R68=-st
HZ ?= 8000000
bench jobs: $(OUT)/r68 $(OBJ) tables
	$(CC68) $(F68) -DD68AT=0x2C000 -DLVSAT=0xB0000 -DLEAF5=0 -DGAMES=$(GAMES) $(if $(filter jobs,$@),-DJOBS) -c -o $O/b_bench.o test/bench68.c
	$(CC68) -m68000 -c -o $O/start.o test/start.s
	$(LINK) $O/b.elf $O/start.o $O/b_bench.o $O/engine68.o $(LIBO) -lgcc
	$(M68K)objcopy -O binary $O/b.elf $O/b.bin
	$(OUT)/r68 -m 1024 $(R68) $O/b.bin $O/$(DICT).d68@2C000 $O/$(DICT).lv4@B0000 > $O/bench.out
	$(PY) test/turns.py "$(DICT) $(R68)" $(HZ) < $O/bench.out
# what the small leaves cost a turn
loss: $O/engine68.c tables
	cc $(HOSTF) -DLEAVESX -Isrc -o $O/loss test/loss.c $O/engine68.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
	$O/loss $O/$(DICT).d68 $T.gen.lvs $O/$(DICT).lv4 0 $(GAMES)
clean:
	rm -rf $(OUT)
