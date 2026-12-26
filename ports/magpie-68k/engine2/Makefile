# MAGPIE's engine for the 68000, second version: make tables lib plan check check68 checkasm again bench. DESIGN.md
# COMMON: common/ or a frozen copy of it, only read. TAB: where engine/ made its tables, which are the same
COMMON ?= ../../common
OUT ?= build
DICT ?= NWL23
TAB ?= ../engine/build
M68K ?= m68k-elf-
CC68 = $(M68K)gcc
PY = python3 -I
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); the programs are checked where they are linked
F68 = -m68000 -O2 -fno-late-combine-instructions -fno-builtin -ffreestanding -fomit-frame-pointer -w -DASM68 -DCLOCKS -DDICT_$(DICT) -Isrc -I$(COMMON)
O = $(OUT)/$(DICT)
T = $(COMMON)/build/$(DICT)
OBJ = $(addprefix $O/,engine68.o open68.o game.o nerf.o sim.o search68.o setup68.o load68.o leaves4.o leaves68.o)
HOSTF = -O2 -DHOST -w -DDICT_$(DICT) -I$(COMMON)
GAMES ?= 6
R68 ?=
RUN = COMMON=$(abspath $(COMMON)) TAB=$(abspath $(TAB)) W=$(abspath $(OUT)) test/run.sh
.PHONY: all tables lib plan check check68 checkasm again bench clean
all: tables lib
tables: $O/$(DICT).d68 $O/$(DICT).lv4 $O/$(DICT).lvs $O/$(DICT).wk
lib: $O/libmagpie68.a
$O/ok:
	mkdir -p $O; touch $@
$O/$(DICT).d68 $O/$(DICT).lv4 $O/$(DICT).lvs: $O/%: $(TAB)/$(DICT)/% $O/ok
	cp $< $@
$O/$(DICT).wk: $T.wk $O/ok
	cp $< $@
$O/engine68.c: $(COMMON)/engine.c tools/patch.py $O/ok
	$(PY) tools/patch.py $< $@
$O/engine68.o: $O/engine68.c $(wildcard src/*.h)
	$(CC68) $(F68) -O1 -c -o $@ $<
# the ST's disk of CSW24 has little room for the program beside a saved game, so what a turn does not wait for is made small; -O1 above takes 1.4 KB less than -O2 and 0.4% more time
$O/open68.o: src/open68.c src/magpie68.h $O/ok
	$(CC68) $(F68) -Os -c -o $@ $<
$O/game.o $O/nerf.o $O/sim.o: $O/%.o: $(COMMON)/%.c $O/ok
	$(CC68) $(F68) -Os -c -o $@ $<
$O/search68.o $O/setup68.o $O/load68.o $O/leaves4.o $O/leaves68.o: $O/%.o: src/%.s $O/ok
	$(CC68) -m68000 -c -o $@ $<
$O/libmagpie68.a: $(OBJ)
	rm -f $@
	$(M68K)ar rcs $@ $(OBJ)
# the host: the frozen engine writes its answers for some games of positions, the new one compares, in both forms, with much work space and little. GAMES=300: 50000 searches
$O/pos_old: test/pos.c $O/engine68.c
	cc $(HOSTF) -DFROZEN -I$(COMMON)/host -o $@ test/pos.c $(COMMON)/engine.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
$O/pos_new: test/pos.c src/open68.c $O/engine68.c $(wildcard src/*.h)
	cc $(HOSTF) -Isrc -o $@ test/pos.c src/open68.c $O/engine68.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
$O/ref$(GAMES): $O/pos_old
	$O/pos_old $T.gen.lex $T.gen.lvs $T.wk 0 $(GAMES) $@
check: $O/pos_new $O/ref$(GAMES) $O/$(DICT).d68
	for v in "FORM=3" "FORM=3 PRES=1000" "FORM=4 PRES=21600" "FORM=4 PRES=3240 SPLIT=420000"; do echo "$(DICT) $$v"; env $$v $O/pos_new $O/$(DICT).d68 $T.gen.lvs $T.wk 0 $(GAMES) $O/ref$(GAMES) || exit 1; done
# what m68_plan says for every size of one and two blocks of memory
plan: $O/ok
	cc -O2 -DHOST -w -I$(COMMON) -Isrc -o $(OUT)/plan test/plan.c src/open68.c && $(OUT)/plan 4
$(OUT)/r68: tools/r68.cpp tools/mkr68.sh
	tools/mkr68.sh $(OUT)
KNOW = $(if $(filter CSW24,$(DICT)),262144,131072)
# the same positions in assembly, in 2 MB
check68: $(OUT)/r68 $O/ref$(GAMES)
	for f in "3 -DROOM=64800" "4 -DROOM=250000"; do KB=2048 T=$(abspath test/pos.c) XTRA=$(abspath test/bench68.c) LVF=$(abspath $(TAB))/$(DICT)/$(DICT).lvs $(RUN) check68 $(DICT) "-DTARGET -DMAIN -DFIRSTG=0 -DGAMES=$(GAMES) -DLV=402750 -DKNOW=$(KNOW) -DFORM=$$f" "$(R68)" $(abspath $O/ref$(GAMES)) || exit 1; cat $(OUT)/b_check68/out; done
# every assembly routine beside its C, in games of the engine with itself
checkasm: $(OUT)/r68
	for f in "3 -DROOM=30000" "4 -DROOM=250000"; do KB=2048 T=$(abspath test/bench68.c) $(RUN) checkasm $(DICT) "-DCHECK68 -DGAMES=$(GAMES) -DFORM=$$f" || exit 1; grep -v ^T $(OUT)/b_checkasm/out; done
# changing the lexicon, all ways of loading, what must be refused
again: $(OUT)/r68
	KB=2048 SZ=720000 MA=300000 MB=1100000 SB=710000 T=$(abspath test/again.c) XTRA=$(abspath test/bench68.c) LVF=$(abspath $(TAB))/NWL23/NWL23.lv4 ARGS2="-d $(abspath $(TAB))/CSW24/CSW24.d68 -d $(abspath $(TAB))/CSW24/CSW24.lv4" $(RUN) again NWL23 -DMAIN; cat $(OUT)/b_again/out
# seconds a turn beside engine/. KB=2048, R68="-am 2" HZ=7093790 for an Amiga with 2 bitplanes, FLAGS=-DKNOW=262144 to keep room for the rated players
HZ ?= 8021247
KB ?= 1024
R68B = $(or $(R68),-st)
$O/$(DICT).pos: test/genpos.c $O/ok
	cc $(HOSTF) -I$(COMMON)/host -o $O/genpos $< $(COMMON)/engine.c $(COMMON)/game.c $(COMMON)/nerf.c test/stub.c
	$O/genpos $T.gen.lex $T.gen.lvs $T.wk 100 130 $@ > $O/genpos.txt
	COUNT=1 $O/genpos $T.gen.lex $T.gen.lvs $T.wk 0 1000 /dev/null > $O/freq.txt
bench: $(OUT)/r68 $O/$(DICT).pos
	ENGINE=engine KB=2048 $(RUN) old$(DICT) $(DICT) "" "$(R68B)" & KB=$(KB) $(RUN) new$(DICT) $(DICT) "$(FLAGS)" "$(R68B)"; wait
	cd $(OUT) && $(PY) ../test/sum.py $(DICT) $(HZ) old$(DICT) new$(DICT) && $(PY) ../test/same.py old$(DICT):new$(DICT) && grep ^L b_new$(DICT)/out
clean:
	rm -rf $(OUT)
# a change of the compiler's options makes everything again
$(OBJ): Makefile
