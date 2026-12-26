#include <gb/gb.h>
#include <gb/cgb.h>
#include "../../common/engine.h"
void bench(void) BANKED; u8 v_pad(void) BANKED { return 0; } void board_stash(u8 s) BANKED { s; }
void main(void) { ENABLE_RAM; if (_cpu == CGB_TYPE) cpu_fast(); bench(); for (;;) ; }
