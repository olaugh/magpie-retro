TOP := $(abspath .)
B := build
DEF := -DPRES=5400 -DMAXTOP=48 -DARMS=16 -DNBEST=12 -DMAXPLIES=5 -DSIMMAX=60000 -DSIMFIRST=1000 -DENDPLAY=3000 -DENDREVIEW=6000 -DENDDEEP=60000 -DBAGPLAYS=16 -DBAGTIME=60 -DCLOCKS -DHEATMAP -DBIGMODES -DBACKBUF -DN64UI -DREPLIES=10 -DSIMSHOW -DCOUNT=u16 -DWIDE="unsigned long long" -DENGINE_C='"$(TOP)/build/engine_x.c"' -DGAME_C='"$(TOP)/common/game.c"' -DNERF_C='"$(TOP)/common/nerf.c"' -DREVIEW_C='"$(TOP)/common/review.c"'
INC := -Iengine -Ishared -Iscreen -Icommon -Iwii
HOSTCC := cc -O2 -std=gnu99 -w -fcommon -DHOST $(DEF) $(INC)
HEAD := $(wildcard engine/*.h shared/*.h screen/*.h dxtiles/*.h common/*.[ch] host/*.h) shared/sim.c build/engine_x.c Makefile
ENG := engine/engine_p.c engine/game_p.c engine/sim_p.c engine/nerf_p.c engine/nerfc_p.c shared/heat.c
build/engine_x.c: common/engine.c tools/patch.py
	@mkdir -p build; python3 tools/patch.py $< $@
SOLV := engine/eg.c engine/peg.c engine/brain.c
$(B)/genpos $(B)/same $(B)/egtest $(B)/pegtest $(B)/match $(B)/bestplay $(B)/mksav $(B)/simval: $(B)/%: engine/data_host.c $(ENG) $(SOLV) host/%.c $(HEAD)
	$(HOSTCC) -o $@ engine/data_host.c $(ENG) $(SOLV) host/$*.c
include wii/rules.mk
