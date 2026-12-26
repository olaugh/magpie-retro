/* The tiles and the rack as models: t3.c; the video memory: video_psx.c */
#ifndef T3_H
#define T3_H
#include "engine.h"
#define FBW 640
#define FBH 480
#define EDGE 20                 /* the picture's margin */
#define PANELW 200              /* the panel's side is kept in memory, a byte a dot; the board's side only in the video memory */
#define SIDE 400
/* the video memory, in its own units of 16 bits: the picture 640 x 480 at 0, 0; right of it the flat picture, 600 x 440 with a byte a dot; 48 tiles' faces of 40 x 40; under them the palettes and the wood */
#define FLATX 640
#define FLATY 15                /* so that no square of the board lies over row 256, where a page of texture ends */
#define PALX 640
#define PALY 480
#define WOODX 896
#define WOODY 480
extern u8 *vid_ram; u16 vid_16(u8 i);
u8 *vid_win(u16 w, u16 h);      /* room for a piece of the board's side, w x h dots, w even, filled with the ground's color; */
u8 *vid_at(void);               /* the same room as it is */
void vid_put(s16 x, s16 y, u16 w, u16 h);       /* and there it goes, x even */
void vid_get(s16 x, s16 y, u16 w, u16 h);       /* or comes from there */
void vid_ground(void);          /* all of the board's side */
u8 *t3_scratch(void);           /* 32 KB, until something is drawn */
typedef struct { s16 x0, y0, x1, y1; } Box;
void t3_colors(void); void t3_picture(const Box *a, u8 n, s16 lo, s16 hi);        /* these rectangles of the flat picture to the screen, with what stands on them, when the television's beam is not between lo and hi */
void t3_stamp(u8 *a, u16 stride, u8 h, u8 i); void t3_init(void); u8 t3_tick(void);               /* what moves goes on: once a picture. 1 while something does */
/* what show.c tells: a square's tile (0 none) and its face, dxtiles' DX_TILE, DX_LAST or DX_PLACED; the rack, its places as they are (255 empty), the one that is held, those marked, whether the seven buttons stand for them */
void t3_set(u8 square, u8 tile, u8 kind); void t3_rack(const u16 *w, u8 held, u8 marked, u8 chord); void t3_clear(void); void t3_show_rack(u8 on);
u16 vid_line(s16 y); extern u32 t3_words, t3_us; extern u8 steady_;
#endif
