/* A 16 color screen drawn in memory: 8 x 8 cells, SCRW wide, 224 high. The console supplies the two drawing calls. */
#ifndef BIG_H
#define BIG_H
#include "engine.h"
#ifndef GY                      /* a height on the screen: 16 bits where there are more than 256 lines */
#define GY u8
#define GROWS const u8
#endif
void g_fill(u16 x, GY y, u16 w, GY h, u8 c) FAR;
void g_bits(u16 x, GY y, GROWS *rows, u8 h, u8 c) FAR;   /* h rows of 8 pixels, set bits in color c */
/* the board's palette: the columns left of PANX, and the rack */
#define C_BG 0
#define C_EMPTY 1
#define C_TW 2
#define C_DW 3
#define C_TL 4
#define C_DL 5
#define C_TWL 6
#define C_DWL 7
#define C_TLL 8
#define C_DLL 9
#define C_IVORY 10
#define C_INK 11
#define C_AMBER 12
#define C_RED 13
#define C_BLUE 14
#define C_GRAY 15
/* the panel's: columns from PANX on */
#define T_BG 0
#define T_PANEL 1
#define T_LINE 2
#define T_TEXT 3
#define T_MUTED 4
#define T_BLUE 5
#define T_SEL 6
#define T_GOOD 7
#define T_BAD 8
#define T_P1 9
#define T_P2 10
#define T_AMBER 11
#define T_ORANGE 12
#define T_BUSY 13
#define T_BLANK 14      /* a blank's letter in a play drawn by weight (plays.c), and in a line of muted text */
#define T_BLANKM 15
extern const u32 colors[4][16];         /* RRGGBB: board and panel, dark; board and panel, light */
#endif
