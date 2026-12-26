/* the NES screen: places, colors, and what hw.s offers. See SCREEN.md */
#ifndef NES_H
#define NES_H
#include "app.h"
/* the board while playing: squares of 11 and a line; while looking back: one cell of 8 a square */
#define PX 16
#define PY 20
#define SX 16
#define SY 24
#define MSGY 202
#define RACKY 211
#define HINTX 144
#define ENDX 248                /* the last column of what is written */
#define PLAYX 200               /* the panel's first column, playing and looking back */
#define STUDYX 144
#define PANY 13
#define PANEND 199
/* colors by number: hw.s finds them in colmap, which v_theme fills */
enum { X_PAGE, X_TEXT, X_QUIET, X_LINE, X_SEL, X_STEXT, X_SQUIET, X_GOOD, X_BAD, X_WARN, X_INK, X_FACE, X_EMPTY, X_RED, X_PINK, X_BLUE, X_CYAN, X_GRID, X_COORD, X_COUNT };
extern u8 colmap[X_COUNT];
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c); void g_bits(u16 x, u8 y, const u8 *rows, u8 h, u8 c); void g_tile(u16 cell, const u8 *b, u8 hue); void g_hue(u16 cell, u8 hue); void g_peek(u16 cell, u8 *to);
void scr_step(void); void scr_whole(u8 col); void scr_forget(void); void scr_blast(void); void wait_frame(void); u16 get_ticks(void); u8 get_pad(void), get_taps(void);
void bk_copy(u8 from, const void *a, u8 to, void *b, u16 n); u16 bk_sum(u8 bank, const void *p, u16 n);
extern volatile u8 busyv, doty, dma, palf, anyd, anydf, taps, hold, rowfrom;       /* in zero page */
#define OAM ((volatile u8 *)0x7F00)
#define PALS ((u8 *)0x7ED0)
#define LOWB ((u8 *)0x06D0)     /* 32 bytes that no bank hides, free when the engine is not at work */
#define SPRCELL 928             /* the cells whose tiles are sprites */
extern const u8 font7[], font7w[], fontbig[], fonttl[], fontsm[], fontrk[], fontpt[], fontlab[];
extern u8 view;                 /* 0 playing, 1 looking back */
u8 txt(u8 x, u8 y, const char *s, u8 c), wid(const char *s); void rtxt(u8 xr, u8 y, const char *s, u8 c);    /* text.c. xr: the last column */
void v_scores(void); u8 fresh(void); void flush(void);      /* all that waits goes to the screen now: before work that leaves it no time */
u8 clocked(void); extern u8 menuwas;
#define RB_BEST 1               /* RAM banks: where what outlives the power is */
#define RB_KEPT 2
#ifdef GAME
#define RB_SAVE 2               /* bank 5 is the engine's, and 3 and 4: ../play/PLAY.md */
#else
#define RB_SAVE 5
#endif
void keep_start(void); void keep_clock(void); void keep_setup(void);
#endif
