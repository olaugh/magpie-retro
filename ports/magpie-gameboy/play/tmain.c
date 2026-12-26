#include <gb/gb.h>
#include <gb/cgb.h>
void timing(void) BANKED;
void main(void) { ENABLE_RAM; if (_cpu == CGB_TYPE) cpu_fast(); timing(); for (;;) ; }
