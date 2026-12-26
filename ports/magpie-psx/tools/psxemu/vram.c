#include "mednafen/psx/psx.h"
#include "mednafen/psx/gpu.h"
extern PS_GPU GPU; unsigned short vram_at(unsigned i) { return GPU.vram[(i >> 10) * GPU.native_row_stride + (i & 1023) * GPU.upscale_factor]; }
/* 1: the picture is the first half of one, over the second half of the one before (the chip's own field bit turns over at about the moment the screen ends, this does not) */
int field_(void) { return GPU.field_ram_readout; }
