#include <gb/gb.h>
#include <gb/cgb.h>
void app(void) BANKED; void v_start(void) BANKED;
void main(void) { ENABLE_RAM; rRAMB = 0; if (_cpu == CGB_TYPE) cpu_fast(); v_start(); app(); }
