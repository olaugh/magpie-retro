/* what main86.c shares with the timer (clock86.c), the fonts (made by tools/mkfnt.py) and the test's player (robot86.c) */
#ifndef MAIN86_H
#define MAIN86_H
#include "engine.h"
void __cdecl __far bios86(u8 n, void *r);       /* crit86.asm: an interrupt of the BIOS with ax, bx, cx, dx, and the flags after it, as five words at r */
void clock_start(void); void limit_end(void); void searched(void);
extern const u16 fontsat[]; void fonts_set(u8 mode, u16 seg);           /* where each mode's fonts begin in MAGPIE.FNT; and that they are in memory */
extern u16 workroom, preseg;    /* bytes of the table of beginnings */
extern u8 __far *kept_room;
#ifdef ROBOT
void robot_start(void); void robot_end(void); extern u16 robot_seed;
#endif
#endif
