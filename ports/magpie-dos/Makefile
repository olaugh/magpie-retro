# The DOS screens. COMMON is the portable code's directory: make COMMON=/private/tmp/claude-501/dossnap/common
COMMON ?= ../common
CHESS ?= /Users/john/sources/dec18-mmxchess
WORK ?= /private/tmp/claude-501/dossnap/work/screen
OW ?= ../tools-dl/watcom/ow
DJ := $(CHESS)/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-
B := $(WORK)/c
SCR := screen/video.c screen/pixels.c screen/layout.c screen/fonts.c screen/draw.c
T := $(SCR) test/vtest.c test/demo.c
H := ../samplepos/drawpos.h ../samplepos/samplepos.h screen/vid.h screen/vmem.h screen/ink.h
INC := -Iscreen -I$(COMMON)
all: $(B)/VTEST32.EXE $(B)/VTEST16.EXE $(B)/vsim
$(B)/VTEST32.EXE: $(T) $(H)
	$(DJ)gcc -O2 -march=pentium-mmx -std=gnu99 -Wall -Wextra -Wno-misleading-indentation -DBIGMODES -DVTAP $(INC) -o $@ $(T)
$(B)/vsim: $(T) $(H) screen/vsim.c
	cc -O1 -g -fsanitize=address,undefined -std=gnu99 -Wall -Wextra -Wno-misleading-indentation -DHOST -DVTAP $(INC) -o $@ $(T) screen/vsim.c
# the 5150's: 8086 code, compact model
$(B)/VTEST16.EXE: $(T) $(H)
	mkdir -p $(B)/o16; cd $(B)/o16 && for f in $(abspath $(T)); do WATCOM=$(abspath $(OW)) INCLUDE=$(abspath $(OW))/h $(abspath $(OW))/armo64/wcc -q -0 -ml -ot -oi -s -wx -za99 -DVTAP -I$(abspath screen) -I$(abspath $(COMMON)) -fo=$$(basename $$f .c).obj $$f || exit 1; done
	cd $(B)/o16 && WATCOM=$(abspath $(OW)) $(abspath $(OW))/armo64/wlink op q format dos libpath $(abspath $(OW))/lib286/dos libpath $(abspath $(OW))/lib286 name $(abspath $@) op stack=4096 $(foreach f,$(T),file $(notdir $(f:.c=.obj)))
fonts:
	COMMON=$(COMMON) python3 -I tools/mkfonts.py
.PHONY: all fonts
S := $(SCR) test/speed.c test/demo.c
$(B)/SPEED32.EXE: $(S) $(H)
	$(DJ)gcc -O2 -march=pentium-mmx -std=gnu99 -Wall -Wextra -Wno-misleading-indentation -DBIGMODES $(INC) -o $@ $(S)
$(B)/SPEED16.EXE: $(S) $(H)
	mkdir -p $(B)/s16; cd $(B)/s16 && for f in $(abspath $(S)); do WATCOM=$(abspath $(OW)) INCLUDE=$(abspath $(OW))/h $(abspath $(OW))/armo64/wcc -q -0 -ml -ot -oi -s -wx -za99 -I$(abspath screen) -I$(abspath $(COMMON)) -fo=$$(basename $$f .c).obj $$f || exit 1; done
	cd $(B)/s16 && WATCOM=$(abspath $(OW)) $(abspath $(OW))/armo64/wlink op q format dos libpath $(abspath $(OW))/lib286/dos libpath $(abspath $(OW))/lib286 name $(abspath $@) op stack=4096 $(foreach f,$(S),file $(notdir $(f:.c=.obj)))
$(B)/SHOW32.EXE: $(SCR) test/show.c test/demo.c $(H)
	$(DJ)gcc -O2 -march=pentium-mmx -std=gnu99 -Wall -Wextra -Wno-misleading-indentation -DBIGMODES $(INC) -o $@ $(SCR) test/show.c test/demo.c
speed: $(B)/SHOW32.EXE $(B)/SPEED32.EXE $(B)/SPEED16.EXE
.PHONY: speed
