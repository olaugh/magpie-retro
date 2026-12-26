#include "app.h"
#include "keep.h"
#include "words.h"
void screen_start(void); extern u32 _bss_end[];
#define STACK 2048      /* tools/stack.sh: how deep it goes */
int main(void) { screen_start(); hz = 60; /* of v_ticks, whatever the frames are */ keep_load(); words_open(LEX, _bss_end, 0x10F300 - STACK - (u32)_bss_end); v_theme(); app(); return 0; }
