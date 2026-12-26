/* A copy of tools/draw/draw.h (24 December 2026): the ST's five layouts, two more fonts in each, D_AIM and D_SMALL, g_grade.
   Drawing for the Atari ST and the Amiga: the consoles' two calls (common/big.h) and what a big screen needs besides. See ../TOOLS.md.
   The names are those of the DOS version (magpie-dos/screen/vid.h), so that a panel or a board written for one works on the other. */
#ifndef DRAW_H
#define DRAW_H
#include "surf.h"
typedef struct { u8 w, h, stride, first, n, stem; u16 size; const u8 *bits; } Font;    /* stride 1, or even: rows can be read as words */
typedef struct {
  const char *name; u16 w, h;
  u16 bx, by; u8 sw, sh, tw, th;                /* the board's corner, a square's pitch, a tile's size (the rest is the gap) */
  u8 lx, ly, lx0, ly0, px, py;                  /* the letter's cell in the tile, with points and without; free columns and rows right of and under the points */
  u16 rx, ry; u8 rp, rw, rh, rlx, rly, rlx0, rly0, rpx, rpy;    /* the same for the rack */
  u16 panx, panw, panh; u8 adv, fh, rowh, menuh, scoreh, pad, cols, histn;      /* the panel */
  const Font *text, *tile, *pts, *rack, *rpts, *coord; const Font *pair, *placed, *through; const Font *small, *lab; } Layout;       /* small: blanks in small letters; lab: a premium square's label, whole; pair: 10 to 15; placed, through: plays by weight, 0 where brackets stay */
#define NLAYOUTS 5
#define L_HIGH 0                /* ST 640x400 */
#define L_MED50 1               /* ST 640x200 at 50 Hz, at 60 */
#define L_MED60 2
#define L_LOW50 3               /* ST 320x200 */
#define L_LOW60 4
extern const Layout layouts[NLAYOUTS]; extern const Layout *lay;
typedef struct { u8 light, bpp; const Layout *l; } Vid; extern Vid vid;        /* vid.l is lay */
void d_begin(u8 layout, u8 light);      /* the screen scr is open: chooses fonts, colors, and sets the palette */
void d_theme(u8 light);         /* with 2 or 4 colors everything must be drawn again after it */
/* Colors are the consoles': 0 to 15 are the board's left of the panel, and the panel's from vid.l->panx on */
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c);
void g_bits(u16 x, u16 y, const u8 *rows, u8 h, u8 c);          /* h rows of 8 pixels, set bits in color c */
void g_glyph(u16 x, u16 y, const u8 *rows, u8 stride, u8 w, u8 h, u8 c);        /* any width; stride 1 or even */
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c);
void g_charon(u16 x, u16 y, const Font *f, char ch, u8 c, u8 under);            /* the same where the ground's color is known: quicker on an Amiga */
u16 g_text(u16 x, u16 y, const char *s, u8 c);                  /* the panel's letters; returns the next x */
u8 g_get(u16 x, u16 y);         /* the number of a pixel's color, for tests */
/* text.c: the numbers 10 to 15 are one character each, [ to `, drawn as a tight pair of figures about one and a half letters wide (lay->pair) */
#define IS_PAIR(c) ((u8)((c) - '[') < 6)
#define MARGIN (lay->adv == 5 ? 2 : 4)          /* free columns between what stands at the panel's right end and the screen's edge */
u16 g_width(const char *s);                     /* what g_text needs */
u16 g_tight(u16 x, u16 y, const char *s, u8 c, u8 draw);        /* each letter only as wide as it is drawn; 10 to 15 as always. Returns the width; draw 0: only that */
u8 g_ink(const Font *f, char ch, u8 *w);        /* a letter's first drawn column, and its width */
extern u8 cuts; extern char cutword[33]; extern u16 cutroom;    /* text that did not fit in any way: the tests want cuts to stay 0 */
/* plays.c: a play in one line, coordinates in one column, words in the next, figures at the right */
extern u8 d_styled;             /* the setting PLAYS STYLED: letters by weight and a blank by its color, where d_styles() says that the screen can show it; else brackets */
u8 d_styles(void);
extern u8 play_eqw;             /* the equities' column, in figures: as wide as the list's widest (g_eqw) */
#define PL_SMALL 1              /* how: the letters five high, a line every PLAYH rows, where the panel is narrow (lay->adv 5); elsewhere no difference */
#define PL_ONE 2                /* never two lines: brackets, then no brackets, if the word does not fit */
#define PLAYH 7
#define g_playh(how) ((u8)((how) & PL_SMALL && lay->adv == 5 ? PLAYH : lay->rowh))
/* play: 8D TR(AY)NEs, ex ABC, PASS. fig: one text for the right end, or two, a tab between them, as WIN% and EQ. rank: a turn's number in a field of rw figures, or "" and 0.
   lines 0: draws nothing, returns how many lines it needs, 1 or 2; else draws it in so many. y: the first line's letters, as for g_text. The ground is the caller's */
u8 g_play(u16 y, const char *rank, u8 rw, const char *play, const char *fig, u8 c, u8 cf, u8 how, u8 lines);
void g_grade(u16 y, const char *s, const char *fig, u8 c, u8 c1, u8 c2, u8 how);  /* only here: the review's verdict over such a list, a color for each figure */
/* the board and the rack (board.c) */
#define D_NOLABELS 1
#define D_NOPOINTS 2
#define D_SMALL 4               /* blanks in small letters */
extern u8 d_opt;
#define D_CUR 1                 /* the cursor is on it, */
#define D_DOWN 2                /* running down, */
#define D_ALT 4                 /* in the other color: the rack has the keys */
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags);    /* tile: 0 none, 1 to 26, 0x80 a blank; kind: app.h's Q_; bonus: engine.h's */
#define D_AIM 8                 /* a dragged tile would go here */
#define R_SEL 1
#define R_MARK 2
void d_rack(u8 i, u8 tile, u8 flags);   /* 255: an empty place; 0: a blank */
void d_coords(void);            /* A to O and 1 to 15 */
u8 d_hit(s16 x, s16 y);         /* what the mouse is on: 0 to 224 a square, row * 15 + column; 225 to 231 a place of the rack; 255 neither */
/* below the colors: pix.c. An ink is a pattern of four rows, a word for each plane, on the screen's own grid */
typedef struct { u16 p[4][4]; u8 solid; } Ink;
#define NINK 48                 /* board 0-15, panel 16-31, panel on a selected line 32-47 */
extern Ink inks[NINK]; extern const Surf *dst;
void pix_fill(u16 x, u16 y, u16 w, u16 h, const Ink *k);
void pix_glyph(u16 x, u16 y, const u8 *s, u8 stride, u8 w, u8 h, const Ink *k, const Ink *under);   /* under: the ink already there, or 0 if it is not known */
u8 pix_get(u16 x, u16 y);
#include "fonts.h"
#endif
