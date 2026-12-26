# MAGPIE for the PSP. See README.md. Tools, words and builds are in $(PSPWORK), as the scripts in tools/ have it; everything built goes to $(WORK)
PSPWORK ?= /private/tmp/claude-501/psp
PSPDEV ?= $(PSPWORK)/dl-pspdev/pspdev
WORK := $(PSPWORK)/build
export PSPDEV
export PATH := $(PSPDEV)/bin:$(PATH)
SDK := $(PSPDEV)/psp/sdk
TOP := $(abspath .)
DEF := -DMAXTOP=48 -DARMS=16 -DNBEST=12 -DMAXPLIES=5 -DSIMMAX=60000 -DSIMFIRST=1000 -DENDPLAY=3000 -DENDREVIEW=6000 -DENDDEEP=60000 -DBAGPLAYS=16 -DBAGTIME=60 -DCLOCKS -DHEATMAP -DBIGMODES -DBACKBUF -DPSPUI -DREPLIES=10 -DCOUNT=u16 -DWIDE="unsigned long long" -DENGINE_C='"$(TOP)/common/engine.c"' -DGAME_C='"$(TOP)/common/game.c"' -DNERF_C='"$(TOP)/common/nerf.c"' -DREVIEW_C='"$(TOP)/common/review.c"'
INC := -Iengine -Ishared -Iscreen -Icommon -Ipsp
ENG := engine/engine_p.c engine/wmp.c engine/data.c engine/game_p.c engine/sim_p.c engine/nerf_p.c engine/nerfc_p.c shared/heat.c
HEAD := $(wildcard engine/*.h shared/*.h screen/*.h dxtiles/*.h common/*.[ch] psp/*.h)
OPT ?= -O2
CCP := psp-gcc $(OPT) -G0 -std=gnu99 -w -D__PSP__ -D_PSP_FW_VERSION=600 $(DEF) $(INC) -I$(SDK)/include
LIBP := -L$(SDK)/lib -specs=$(SDK)/lib/prxspecs -Wl,-q,-T$(SDK)/lib/linkfile.prx $(SDK)/lib/prxexports.o
LIBS := -lpspdebug -lpspdisplay -lpspge -lpspctrl -lpsppower -lpsprtc
HOSTCC := cc -O2 -std=gnu99 -w -DHOST $(DEF) $(INC)
GAME := $(ENG) engine/review_p.c shared/ui.c shared/panel.c shared/show.c shared/text.c shared/files.c screen/fonts.c screen/layout.c dxtiles/dxtiles.c dxtiles/dxdata.c psp/video_psp.c psp/in_psp.c psp/main.c
all: $(WORK)/MAGPIE/EBOOT.PBP $(WORK)/bench/EBOOT.PBP $(WORK)/same
$(WORK)/MAGPIE/EBOOT.PBP: $(GAME) shared/sim.c $(HEAD) Makefile
	mkdir -p $(WORK)/MAGPIE; $(CCP) $(EXTRA) -o $(WORK)/MAGPIE/p.elf $(GAME) $(LIBP) $(LIBS)
	$(call pbp,$(WORK)/MAGPIE/p.elf,MAGPIE,$(WORK)/MAGPIE,0)
$(WORK)/robot/EBOOT.PBP: $(GAME) psp/robot.c shared/sim.c $(HEAD) Makefile
	mkdir -p $(WORK)/robot; $(CCP) -DROBOT -DTESTING -DHEAPKB=20480 -o $(WORK)/robot/p.elf $(GAME) psp/robot.c $(LIBP) $(LIBS)
	$(call pbp,$(WORK)/robot/p.elf,MAGPIE robot,$(WORK)/robot,0)
# $(call pbp,ELF,TITLE,DIR,MEMSIZE)
define pbp
	psp-fixup-imports $(1); psp-prxgen $(1) $(3)/p.prx; mksfoex -d MEMSIZE=$(4) '$(2)' $(3)/PARAM.SFO; pack-pbp $(3)/EBOOT.PBP $(3)/PARAM.SFO $(ICON) NULL NULL NULL NULL $(3)/p.prx NULL > /dev/null
endef
ICON := psp/ICON0.PNG
$(WORK)/bench/EBOOT.PBP: $(ENG) host/same.c shared/sim.c $(HEAD) Makefile
	mkdir -p $(WORK)/bench; $(CCP) -o $(WORK)/bench/p.elf $(ENG) host/same.c $(LIBP) $(LIBS)
	$(call pbp,$(WORK)/bench/p.elf,MAGPIE bench,$(WORK)/bench,0)
$(WORK)/same: $(ENG) host/same.c shared/sim.c $(HEAD) Makefile
	mkdir -p $(WORK); $(HOSTCC) -o $@ $(ENG) host/same.c
$(WORK)/same_old: $(ENG) host/same.c shared/sim.c $(HEAD) Makefile
	$(HOSTCC) -DOLDGRAPH -o $@ $(ENG) host/same.c
$(WORK)/mkgdg: host/mkgdg.c
	mkdir -p $(WORK); cc -O2 -o $@ host/mkgdg.c
$(WORK)/mksav: $(ENG) host/mksav.c shared/sim.c $(HEAD) Makefile
	$(HOSTCC) -o $@ $(ENG) host/mksav.c
$(WORK)/touch: host/touch.c dxtiles/dxtiles.c dxtiles/dxdata.c $(HEAD) Makefile
	mkdir -p $(WORK); $(HOSTCC) -o $@ host/touch.c dxtiles/dxdata.c
$(WORK)/chase/EBOOT.PBP: host/chase.c Makefile
	mkdir -p $(WORK)/chase; $(CCP) -o $(WORK)/chase/p.elf host/chase.c $(LIBP) $(LIBS)
	$(call pbp,$(WORK)/chase/p.elf,chase,$(WORK)/chase,0)
.PHONY: all touch
touch: $(WORK)/touch
	$(WORK)/touch
