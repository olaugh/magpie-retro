# The emulator (../dl/vj, Virtual Jaguar's libretro core) as a library for drive.c, without the files that hold Atari's boot ROMs: they were not fetched
VJ = ../dl/vj
CORE_DIR = $(VJ)
include $(VJ)/Makefile.common
SKIP = %/jagbios.c %/jagbios_m.c %/jagcdbios.c %/jagdevcdbios.c %/jagcd_bios.c %/blitter_simd_scalar.c %/blitter_simd_neon.c %/blitter_simd_sse2.c
SRC = $(sort $(filter-out $(SKIP),$(SOURCES_C)) $(VJ)/src/tom/blitter_simd_neon.c $(SOURCES_LIBCHDR))
OBJ = $(patsubst $(VJ)/%.c,build/%.o,$(SRC))
CF = -O2 -w -std=gnu99 -Istubs $(INCFLAGS) $(LIBCHDR_CFLAGS) -std=gnu99 -D__LIBRETRO__ -DHAVE_NEON=1 -DINLINE=inline
build/libvj.a: $(OBJ) build/stubs.o
	ar rcs $@ $^
build/stubs.o: stubs/stubs.c
	cc $(CF) -c -o $@ $<
build/%.o: $(VJ)/%.c
	@mkdir -p $(@D)
	cc $(CF) -c -o $@ $<
drive: drive.c build/libvj.a
	cc -O2 -w $(INCFLAGS) -o $@ drive.c build/libvj.a -lz -lm -lpthread
play: play.c drive.c build/libvj.a
	cc -O2 -w $(INCFLAGS) $$(sdl2-config --cflags) -o $@ play.c build/libvj.a $$(sdl2-config --libs) -lz -lm -lpthread
