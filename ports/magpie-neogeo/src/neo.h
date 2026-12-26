/* The Neo Geo's screen: sprites in chains. Whoever draws a thing (a square, a row of the panel) owns a chain, by a u16 that is 0 at first; n_own() gives back what it had and makes it the owner of what is drawn next.
   Nothing is seen of either before n_flush(), which changes all of it between two pictures */
#ifndef NEO_H
#define NEO_H
#include "engine.h"
void n_own(u16 *chain); void n_free(u16 *chain);        /* free: gives back only */
void n_flush(void);
void n_clear(void);             /* all given back: the owners set their chains to 0 themselves */
void n_sprite(u16 tile, u8 pal, u16 x, u16 y);
u16 n_room(void);               /* sprites left */
void n_cells(u16 x, u16 y, const char *s, u8 n, u8 c);                          /* n letters in their cells */
void n_close(u16 x, u16 y, const char *s, u8 n, u8 c, u8 font, u8 space);       /* closed up: 0 the usual letters, 1 the thin ones, 2 the small ones */
void n_exch(u16 x, u16 y, u8 small, u8 c);      /* exch, 14 wide */
void n_bold(u16 x, u16 y, const char *s, u8 n, u8 c, u8 close);                 /* capitals only */
extern const u8 wids[4][128], lends[2][128], advs[2][128];                       /* tools/mkgfx.py */
void n_sign(u16 x, u16 y, u8 k); void n_heatscale(u16 x, u16 y, u16 w);
void d_rack_none(u8 i);
#define T_WAIT 16               /* a quiet message that breathes while the engine works */
extern volatile u8 busy;
void panel_yield(void); extern u16 zover, zearly;       /* sprites refused: must stay 0; drawings that were seen in two steps, for want of free ones, as when one page follows another */
extern volatile u32 tick60;     /* true 60ths of a second, whatever the pictures are */
void screen_start(void);
extern volatile u32 frames;
void room_play(void), room_review(void); u8 best_arms(u8 turn);            /* main.c */
/* files.c */
extern u8 svlex, svfail;         /* the words of the game in G; the answer to the last save: 0 good */
void opt_store(void); extern u8 optdue;          /* settings that wait to be saved */
void save_home(void); u8 card_ok(void), sv_lost(void);
#endif
