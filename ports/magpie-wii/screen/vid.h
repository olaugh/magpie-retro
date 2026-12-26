/* The screen on a PC: eight modes behind the consoles' two drawing calls. See ../SCREEN.md. */
#ifndef VID_H
#define VID_H
#include "vmem.h"
#define T_BLANK 14              /* two of the panel's colors in the 256 color modes, beside big.h's: a blank's letter in a play by weight, and in a muted line. With fewer colors it is T_BAD (panel.c, by_weight.h) */
#define T_BLANKM 15
#define GY u16                  /* for big.h */
#define GROWS const u8 VDATA
#define M_CGA4 0                /* 320x200, 4 colors */
#define M_CGA2 1                /* 640x200, 2 */
#define M_HERC 2                /* 720x348, 2 */
#define M_EGA 3                 /* 640x350, 16 of 64 */
#define M_VGA 4                 /* 640x480, 16 of 262144 */
#ifdef N64UI                    /* the PSP has one mode, drawn as those of 256 colors are */
#define M_WIDE 0
#define M_FULL 1
#define M_S640 0
#define PANBOT (vid.mode ? 440 : 368)   /* the panel's height: under a wide one lies the rack */
#else
#define M_S640 5                /* these three, in 256 colors, are for the 32-bit program only (BIGMODES) */
#define M_S800 6
#define M_S1024 7
#endif
#ifdef N64UI
#define NMODES 2
#elif defined BIGMODES
#define NMODES 8
#else
#define NMODES 5
#endif
#define CARD_NONE 0             /* text only: an MDA */
#define CARD_CGA 1
#define CARD_HERC 2
#define CARD_EGA 3
#define CARD_VGA 4
typedef struct { u8 w, h, stride, first, n, size, stem; const u8 VDATA *bits; } Font;
/* where things go, in pixels: one line of the table in layout.c for each mode */
typedef struct {
  const char *name; u16 w, h;
  u16 bx, by; u8 sw, sh, tw, th;                /* the board's corner, a square's pitch, a tile's size (the rest is the gap) */
  u8 lx, ly, lx0, ly0, px, py;                  /* the letter's cell in the tile, with points and without; free columns and rows right of and under the points */
  u16 rx, ry; u8 rp, rw, rh, rlx, rly, rlx0, rly0, rpx, rpy;    /* the same for the rack */
  u16 panx, panw, panh; u8 adv, fh, rowh, menuh, scoreh, pad, cols, histn;      /* the panel: screen.h's PANX, PANW, PANH, ADV, FONTH, ROWH, MENUH, SCOREH, PAD, COLS, HISTN */
  const Font VDATA *text, VDATA *tile, VDATA *pts, VDATA *rack, VDATA *rpts, VDATA *coord, VDATA *wide, VDATA *pair;       /* wide: the W of DW and TW; pair: 10 to 15 */
#ifndef NOWEIGHTS
  const Font VDATA *placed, VDATA *through, VDATA *odd;       /* plays by weight: tiles put down, letters played through; odd: one letter to take instead of text's. 0: not in this mode, for want of a color */
#define HASWEIGHTS vid.l->placed
#else
#define HASWEIGHTS 0
#endif
} Layout;
#define IS_PAIR(ch) ((u8)((ch) - '[') < 6)      /* 10 to 15, at [ \\ ] ^ _ `: a letter of the font pair, half as wide again as the others */
extern const Layout layouts[NMODES];
typedef struct { u8 card, mode, bpp, light, hasvga; u16 modes; const Layout *l; } Vid;
extern Vid vid;
extern u8 vid_banked;           /* set before vid_set: no linear frame buffer even if there is one */
u16 vid_detect(void);           /* finds the card; returns, and keeps in vid.modes, a bit for each mode it has */
u8 vid_best(void);              /* the mode to start with: the most pixels that the card has, up to 800x600; NMODES if there is none */
u8 vid_set(u8 mode);            /* 1 if done: the screen is clear, the palette set */
void vid_theme(u8 light);       /* the palette. In the CGA and Hercules modes everything must be drawn again after it */
void vid_leave(void);           /* back to text */
void vid_rgb(u8 i, u8 *rgb);    /* what color a pixel value is, in the modes of 16 and 256 colors */
u16 vid_linear(void);           /* 1 if the frame buffer is linear */
/* Colors are the consoles' (big.h): 0 to 15 are the board's left of the panel, and the panel's from vid.l->panx on */
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c);
void g_bits(u16 x, u16 y, const u8 VDATA *rows, u8 h, u8 c);                    /* h rows of 8 pixels, set bits in color c */
void g_glyph(u16 x, u16 y, const u8 VDATA *rows, u8 w, u8 h, u8 c);             /* any width: rows of (w + 7) / 8 bytes */
void g_char(u16 x, u16 y, const Font VDATA *f, char ch, u8 c);
u16 g_text(u16 x, u16 y, const char *s, u8 c);                                  /* the panel's letters; returns the next x */
/* a piece of the picture kept (put = 0) or put back (1), as it is in video memory: x and w whole bytes there (8 pixels, 4 in CGA4). Bytes needed: g_blocksize. Not in the 256 color modes */
void g_block(u16 x, u16 y, u16 w, u16 h, u8 VDATA *b, u8 put); u16 g_blocksize(u16 w, u16 h);
#ifdef BACKBUF                  /* the 256 color modes are drawn in memory, and shown by vid_flush: only what has been marked */
extern u8 *vid_ram; void g_mark(s16 x, s16 y, s16 w, s16 h); void vid_flush(void); void vid_dac(u8 first, u16 n, const u8 *rgb6); u8 vid_dirty(void); extern u8 vid_hush;      /* hush: drawings do not mark */
#endif
extern void (*vid_touch)(void); /* if not 0, called before anything is drawn: what floats over the picture (the pointer) is taken off then */
u8 g_get(u16 x, u16 y);         /* a pixel read back from video memory, for tests */
/* the board and the rack (draw.c) */
#ifdef HEATMAP                  /* the heat of the empty square drawn next: 0 none, 1 to 11 a mixture of two colors' dots, D_COLD a plain one beside them. With 2 and 4 colors the premium squares' own patterns
                                   would look like heat: beside it they are drawn with their labels only */
#define D_COLD 255
extern u8 d_heat; void d_dots(u16 x, u16 y, u8 w, u8 h, u8 n, u8 cool, u8 hot, u8 lit);
#endif
#define D_NOLABELS 1
#define D_NOPOINTS 2
#define D_LOWER 4               /* a blank's letter in lower case */
extern u8 d_opt; extern u16 vid_epoch;        /* counts palettes and modes: squares kept ready drawn are stale (draw.c) */
#define KEEP 5248               /* bytes for them: 59 squares of 11 rows twice, or of 19 rows once, 4 bytes a row */
#define D_CUR 1                 /* the cursor is on it, */
#define D_DOWN 2                /* running down, */
#define D_TARGET 8              /* outlined: a dragged tile would go there */
#define D_ALT 4                 /* in the other color: the rack has the keys */
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags);    /* tile: 0 none, 1 to 26, 0x80 a blank; kind: app.h's Q_; bonus: engine.h's */
#define R_SEL 1
#define R_MARK 2
void d_rack(u8 i, u8 tile, u8 flags);   /* 255: an empty place; 0: a blank */
void d_coords(void);            /* A to O and 1 to 15 */
void d_loose(u16 x, u16 y, u8 tile);    /* a tile of the board's size anywhere, as when it is dragged; no points */
#ifdef VTAP                     /* the tests listen to every drawing */
void tap_fill(u16 x, u16 y, u16 w, u16 h, u8 ink); void tap_glyph(u16 x, u16 y, const u8 VDATA *rows, u8 w, u8 h, u8 ink); u8 ink_pixel(u8 ink, u16 x, u16 y);
#endif
extern const Font VDATA f_bold320, VDATA f_light8x12, VDATA f_odd8x12, VDATA f_bold8x14, VDATA f_light10, VDATA f_bold12, VDATA f_odd12;
extern const Font VDATA f_pair320, VDATA f_pair640, VDATA f_pair8x12, VDATA f_pair8x14, VDATA f_pair10, VDATA f_pair12;
extern const Font VDATA f_thin320, VDATA f_wide320, VDATA f_wide640, VDATA f_wide12, VDATA f_wide14, VDATA f_wide18, VDATA f_wide22;
extern const Font VDATA f_text320, VDATA f_crd320, VDATA f_crd640, VDATA f_tile320, VDATA f_pts320, VDATA f_rack320, VDATA f_text640, VDATA f_tile640, VDATA f_pts640, VDATA f_rack640, VDATA f_text8x12, VDATA f_tileherc, VDATA f_pts5x7, VDATA f_rackherc, VDATA f_rpts8x9,
  VDATA f_tileega, VDATA f_rackega, VDATA f_text8x14, VDATA f_tilevga, VDATA f_pts5x7v, VDATA f_rackvga, VDATA f_rpts7x10, VDATA f_text10, VDATA f_tile800, VDATA f_pts800, VDATA f_rack800, VDATA f_rpts800, VDATA f_text12, VDATA f_tile1024, VDATA f_pts1024, VDATA f_rack1024, VDATA f_rpts1024;
#endif
