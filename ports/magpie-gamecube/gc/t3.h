/* The tiles and the rack as models, and the whole picture on the television: t3.c */
#ifndef T3_H
#define T3_H
#include "engine.h"
#define FBW 640
#define FBH 480
#define EDGE 20                 /* the picture's margin */
extern u8 *vid_ram; extern u32 vid_rgba[256];   /* the flat picture, a byte a dot, and its colors, RRGGBBFF */
void t3_colors(void); void t3_init(void);
void t3_dots(s16 x0, s16 y0, s16 x1, s16 y1);   /* these dots of the flat picture are new: multiples of 4. Only while the chip rests */
void t3_wanted(void);                           /* the screen is to be drawn again, at the next t3_tick() */
u8 t3_tick(void);                               /* what moves goes on: once a picture. 1 while something does */
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 chord);
/* what show.c tells: a square's tile (0 none) and its face, dxtiles' DX_TILE, DX_LAST or DX_PLACED; the rack, its places as they are (255 empty), the one that is held, those marked, the button that is held for the seven others */
void t3_set(u8 square, u8 tile, u8 kind); void t3_rack(const u16 *w, u8 held, u8 marked, u8 chord); void t3_clear(void); void t3_show_rack(u8 on);
extern u32 t3_n, t3_cpu, t3_all, t3_worst;      /* pictures drawn; the processor's time for the last one, all of the last one, the longest, in counts */
#endif
