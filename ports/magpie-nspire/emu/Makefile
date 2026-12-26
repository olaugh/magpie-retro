# The machine (nspemu.c), its command line with the robot (build/nsx), and the tests. make; make test
COMMON ?= ../../common
DICT ?= NWL23
WORDS ?= $(COMMON)/build
LLD ?= /Users/john/sources/llvm-mos-dl/llvm-mos/bin/ld.lld
QEMU ?= qemu-system-arm
C := $(abspath $(COMMON))
B = build
ACC = clang --target=armv5te-none-eabi -mcpu=arm926ej-s
AF = -O2 -ffreestanding -fno-builtin -fomit-frame-pointer -Iguest -Itest -w
RT = $(B)/start.o $(B)/rt.o $(B)/sys_emu.o
# the tables nerf.c includes: from COMMON's build, or where a frozen copy has none, from the live one's
NERF = $(firstword $(wildcard $(C)/build/nerf_$(DICT).h ../../common/build/nerf_$(DICT).h))
RF = -O2 -w -DHOST -DDICT_$(DICT) -I$(C)/host -I$(B)/inc
ROBOT = $(addprefix $(B)/r_,robot.o engine.o nerf.o sim.o game.o review.o)
all: $(B)/nsx
$(B)/nspemu.o: nspemu.c nspemu.h
	@mkdir -p $(B)
	clang -O2 -Wall -Wno-parentheses -Wno-unused-function -c -o $@ nspemu.c
$(B)/r_robot.o: $(C)/tools/robot.c $(wildcard $(C)/*.h)
	@mkdir -p $(B)
	clang $(RF) -c -o $@ $<
$(B)/inc/build/nerf_$(DICT).h: $(NERF)
	@mkdir -p $(B)/inc/build
	cp $< $@
$(B)/r_%.o: $(C)/%.c $(wildcard $(C)/*.h) $(B)/inc/build/nerf_$(DICT).h
	@mkdir -p $(B)
	clang $(RF) -c -o $@ $<
$(B)/robot.o: $(ROBOT)
	ld -r -arch arm64 -exported_symbol _robot_run -o $@ $(ROBOT)
$(B)/nsx: nsx.c nspemu.h $(B)/nspemu.o $(B)/robot.o
	clang -O2 -Wall -Wno-misleading-indentation -DROBOT -I$(C)/tools -o $@ nsx.c $(B)/nspemu.o $(B)/robot.o
# programs for the machine
$(B)/%.o: guest/%.s
	@mkdir -p $(B)
	$(ACC) -c -o $@ $<
$(B)/%.o: guest/%.c guest/nspsys.h
	@mkdir -p $(B)
	$(ACC) $(AF) -c -o $@ $<
$(B)/t_%.o: test/%.c guest/nspsys.h
	@mkdir -p $(B)
	$(ACC) $(AF) $(X) -c -o $@ $<
$(B)/%.elf: $(B)/t_%.o $(RT) guest/emu.ld
	$(LLD) -T guest/emu.ld -o $@ $< $(RT)
.SECONDARY:
.PHONY: all
$(B)/t_%.o: $(B)/%.s
	$(ACC) -c -o $@ $<
$(B)/cycs.s: test/cyc.py
	python3 -I $< > $@
$(B)/cyc.elf: $(B)/t_cyc.o $(B)/t_cycs.o $(RT) guest/emu.ld
	$(LLD) -T guest/emu.ld -o $@ $(B)/t_cyc.o $(B)/t_cycs.o $(RT)
# the whole game with a plain console layer (test/mini.c), for the robot
MO = $(addprefix $(B)/m_,app.o big.o engine.o font.o game.o hint.o nerf.o panel.o rackfont.o review.o sim.o tilefont.o)
MF = $(AF) -DCLOCKS -DDICT_$(DICT) -DLEXNAME='"$(DICT)"' -I$(B)/inc -Itest/mini
$(B)/m_%.o: $(C)/%.c $(wildcard $(C)/*.h) test/mini/platform.h $(B)/inc/build/nerf_$(DICT).h
	$(ACC) $(MF) -c -o $@ $<
$(B)/m_mini.o: test/mini.c test/mini/platform.h $(wildcard $(C)/*.h)
	$(ACC) $(MF) -I$(C) -c -o $@ $<
$(B)/mini.elf: $(MO) $(B)/m_mini.o $(RT) guest/emu.ld
	$(LLD) -T guest/emu.ld -o $@ $(MO) $(B)/m_mini.o $(RT)
$(B)/broken%.elf: test/broken.s $(RT) guest/emu.ld
	$(ACC) -Wa,-defsym,WHICH=$* -c -o $(B)/t_broken$*.o $<
	$(LLD) -T guest/emu.ld -o $@ $(B)/t_broken$*.o $(RT)
test: all $(addprefix $(B)/,hello.elf cyc.elf mem.elf mini.elf broken0.elf broken1.elf broken2.elf broken3.elf broken4.elf broken5.elf)
	LEX=$(abspath $(WORDS)) DICT=$(DICT) LLD=$(LLD) QEMU=$(QEMU) test/all.sh
clean:
	rm -rf $(B)
.PHONY: test clean
