/* The tiles and the rack as models, and the whole picture on the television: t3.c */
#ifndef T3_H
#define T3_H
#include "engine.h"
#define FBW 720                 /* dots of the picture */
#define FBH 480
/* Where things stand on the television. A unit is a line high and as wide as it is high: a dot is 1 / ux units wide, 1.22 on a 16:9 screen and .91 on a 4:3 one */
typedef struct { float ux, ww; float bx, by, sq; float rx, ry, rp, rw, rh, rk; s16 px, py; } Geo; extern Geo geo;     /* ww: how wide the picture is; board, a square's pitch; rack, its tiles' pitch and size, how much larger than for squares of 25; the panel's corner in dots */
void t3_shape(u8 full);         /* 16:9 or 4:3 */
extern u8 *vid_ram; extern u32 vid_rgba[256];   /* the flat canvas, a byte a dot, and its colors, RRGGBBFF */
void t3_colors(void); void t3_init(void);
void t3_dots(s16 x0, s16 y0, s16 x1, s16 y1);   /* these dots of the canvas are new: multiples of 4. Only while the chip rests */
void t3_wanted(void);                           /* the screen is to be drawn again, at the next t3_tick() */
u8 t3_tick(void);                               /* what moves goes on: once a picture. 1 while something does */
/* what show.c tells: a square's tile (0 none) and its face, dxtiles' DX_TILE, DX_LAST or DX_PLACED; the rack, its places as they are (255 empty), the one that is held, those marked, the button that is held for the seven others */
void t3_set(u8 square, u8 tile, u8 kind); void t3_rack(const u16 *w, u8 held, u8 marked, u8 chord); void t3_clear(void); void t3_show_rack(u8 on);
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i, u8 chord);
/* the hand: its place in units, how far the remote is turned (radians, clockwise), whether it is there; and the tile it carries */
void t3_pointer(u8 on, float x, float y, float roll); void t3_drag(u8 on, u8 tile, u8 slot, u8 square); void t3_canvas(float x, float y, s16 *cx, s16 *cy);
void t3_hover(s16 x, s16 y, s16 w, s16 h);      /* a piece of the panel that is lit up under the pointer; w 0: none */
extern u32 t3_n, t3_cpu, t3_all, t3_worst;      /* pictures drawn; the processor's time for the last one, all of the last one, the longest, in counts */
#endif
