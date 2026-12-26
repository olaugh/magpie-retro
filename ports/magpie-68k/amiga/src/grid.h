/* The panel right of the board: lines of letters. A screen is put together in memory and grid_show draws only what is different from what is there. */
#ifndef GRID_H
#define GRID_H
#include "types.h"
#define GROWS_ 36
#define GCOLS 28
#define B_PANEL 0               /* a line's ground */
#define B_SEL 1
#define B_BG 2
extern u8 gr, gc;               /* lines and columns of this screen */
void grid_layout(void);         /* after d_begin */
void grid_reset(void);          /* everything is to be drawn again */
void g_clear(u8 r0, u8 r1, u8 ground);          /* lines r0 to r1 - 1 empty, and nothing to click there */
u8 g_put(u8 r, u8 c, const char *s, u8 color);  /* returns the next column. Past the edge it is counted in grid_cut, which the tests want to be 0 */
void g_right(u8 r, const char *s, u8 color);
u8 g_prow(u8 r, const char *rank, u8 rw, const char *play, const char *fig, u8 color, u8 cf, u8 lines);    /* a play and its figures (draw.h, g_play, which says how many lines it wants) */
void g_line(u8 r, u8 ground, u8 strip);         /* a line's ground, and the color of the strip at its left, 0 none */
void g_rule(u8 r);              /* a line drawn under it */
void g_part(u8 r, u8 part);     /* and this much of it, in 255ths, filled in: a bar that needs no room of its own */
void g_caret(u8 r, u8 c);       /* a bar under column c, where the next letter goes */
void g_eqcolor(u8 r, u8 c);     /* after g_prow: the second of its two figures has a color of its own */
void g_bar(u8 r, u8 part, u8 all);              /* a bar, in place of letters */
void g_hot(u8 r, u8 c0, u8 c1, u16 code);       /* a click on columns c0 to c1 gives this event */
u16 grid_hit(s16 x, s16 y);     /* the event, or 0 */
void grid_show(void);
extern u16 grid_cut;
#endif
