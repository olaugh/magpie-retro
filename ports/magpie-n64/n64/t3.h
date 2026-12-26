/* The tiles and the rack as models: t3.c */
#ifndef T3_H
#define T3_H
#include "engine.h"
#define FBW 640
#define FBH 480
#define EDGE 20                 /* the picture's margin */
extern u16 *vid_fb; u16 vid_16(u8 i);
void t3_colors(void);
typedef struct { s16 x0, y0, x1, y1; } Box;
extern u8 *vid_ram; void t3_picture(const Box *a, u8 n);        /* these rectangles of the flat picture to the screen, with what stands on them */
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 chord); void t3_init(void); u8 t3_tick(void);               /* what moves goes on: once a picture. 1 while something does */
/* what show.c tells: a square's tile (0 none) and its face, dxtiles' DX_TILE, DX_LAST or DX_PLACED; the rack, its places as they are (255 empty), the one that is held, those marked, the button that is held for the seven others */
void t3_set(u8 square, u8 tile, u8 kind); void t3_rack(const u16 *w, u8 held, u8 marked, u8 chord); void t3_clear(void); void t3_show_rack(u8 on);
extern u32 t3_px, t3_tris, t3_cpu;      /* of the last drawing: dots, triangles, the processor's time in counts */
#endif
