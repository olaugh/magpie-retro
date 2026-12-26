/* MAGPIEdx's squares and tiles in 256 colors, for the SVGA modes of the 32-bit program. See DXTILES.md.
   Everything is drawn into memory: p points at the pixel of the square's (or the tile's) upper left corner, pitch is the bytes from a row to the next. Nothing is clipped but dx_drag. */
#ifndef DXTILES_H
#define DXTILES_H
/* one for each mode: dx_size[vid.mode - M_S640] */
typedef struct {
  const char *name;
  short pitch, sq;                      /* from a square to the next, and a square's or tile's side: Layout's sw and tw */
  short rw, rh;                         /* a rack tile: Layout's rw and rh */
  short ring, held, rise;               /* the typing square's ring, inside it; the ring round a held rack tile, outside it, and how far the tile rises */
  short inset, stroke, cstroke;         /* a blank's square: how far in; how thick its line and the circle's are when dx_line is 0 */
  short let, slet, val, lab, star, crd, arrow, rlet, rval, circle, disc, csq, ctile, csqin, cin, crack, crackin, cheld, cframe;        /* numbers of shapes */
  short foot[2], n[2], face[2], band[2], soft, drop, softat;    /* raised tiles, board and rack; the dragged tile's shadow */
} DxSize;
extern const DxSize dx_size[1];

/* The look. Change any of these, then draw everything again; the palette stays. All 0 is MAGPIEdx's default */
extern unsigned char dx_opt;
#define DX_SHARP 1                      /* antialiasing off */
#define DX_NOLABELS 2                   /* premium squares without DL, TL, DW, TW; the star stays, as in MAGPIEdx */
#define DX_NOPOINTS 4                   /* tiles without their values */
#define DX_RAISED 8                     /* Tiles: Raised. Without it Flat */
#define DX_UPPER 16                     /* Blanks' letters: Upper case (E). Without it Lower case (e) */
#define DX_PLAIN 32                     /* Premium squares: Plain, no color. Without it Filled with their colors */
extern unsigned char dx_mark;           /* Blanks marked: */
#define DX_INSET 0                      /* Inset square */
#define DX_CIRCLE 1                     /* Thin circle */
#define DX_COLOR 2                      /* Color only */
#define DX_DISC 3                       /* Tinted disc */
#define DX_TINT 4                       /* Tinted tile */
extern unsigned char dx_line;           /* Blank mark thickness, of the square and the circle: 1 to 4 pixels, or 0, MAGPIEdx's 100% */
extern const unsigned char *dx_points;  /* values of 1 to 26, at most 10 each; English until it is set */

/* the palette: entries DX_FIRST to DX_FIRST + DX_COUNT - 1, for every look, one set for each theme. 0 to 31 stay the panel's, those after are free */
#define DX_FIRST 32
#define DX_COUNT 160
#define DX_GROUND 32                    /* what the board, the coordinates and the rack stand on: fill with it first */
#define DX_MUTED 33
#define DX_ACCENT 34
const unsigned char *dx_colors(int light);              /* chooses the theme and gives its palette: DX_COUNT times red, green, blue, 6 bits each, as the DAC takes them. Load it, then draw everything again: each theme has its own pixel values */
void dx_shades(const unsigned char *dac);               /* works out the dragged tile's shadow from all 256 colors as loaded (768 bytes); after each change of theme */

/* faces of a tile */
#define DX_TILE 0
#define DX_LAST 1                       /* the last play */
#define DX_PLACED 2                     /* being placed, by the first player ... */
#define DX_PLACED2 3                    /* ... and by the second */
/* flags */
#define DX_ACROSS 1                     /* square: the typing arrow */
#define DX_DOWN 2
#define DX_TARGET 4                     /* square or tile: outlined, a dragged tile would go there */
#define DX_HELD 8                       /* tile, rack tile: picked up by a click */
#define DX_MARKED 16                    /* rack tile: chosen for exchange (amber; MAGPIEdx has no such state) */
#define DX_BLANK 0x80                   /* tile: letter 1 to 26, with this for a blank */
#define DX_NONE 255                     /* rack: no tile there */
#define DX_STAR 5                       /* bonus: the center square, before a tile lies on it */

/* The heat map (dxheat.h, tools/mkheat.py): DX_HEAT(n) in dx_square's flags, n 1 (least) to DX_HEATS, gives the square its heat's color, laid at 75% over its own, and its label black or white. It has palette entries 192 to 255 */
#define DX_HEATS 11
#define DX_HEAT(n) ((n) << 8)
#define DX_HEATFIRST 192
#define DX_HEATCOUNT 64
const unsigned char *dx_heat_colors(void);              /* for the theme chosen by dx_colors: DX_HEATCOUNT colors, as dx_colors gives them */
void dx_heat_ready(const unsigned char *dac);           /* finds the shades of edges and labels, from all 256 colors as loaded, those of the heat map among them; after each change of theme */
int dx_heat_ink(int n);                                 /* the pixel value of heat n on a plain square, for a scale */

void dx_square(unsigned char *p, int pitch, const DxSize *z, int bonus, int flags);             /* bonus: engine.h's 0 none, 1 DL, 2 TL, 3 DW, 4 TW, or DX_STAR */
void dx_tile(unsigned char *p, int pitch, const DxSize *z, int tile, int face, int flags);
/* The gap of one pixel round a square, with the shadows of raised tiles: after a square or tile is drawn whose place was empty or taken before, and for each square when all is drawn.
   around: which of the 3 x 3 squares round this one, itself in the middle, have tiles: bit 0 upper left, 1 above, 2 upper right, 3 left, 4 itself ... 8 lower right; 0 beyond the board's edge.
   It gives the same whatever the order. Flat, it fills with DX_GROUND, and need not be called */
void dx_gap(unsigned char *p, int pitch, const DxSize *z, int around);
void dx_coords(unsigned char *p, int pitch, const DxSize *z);                                   void dx_coord(unsigned char *p, int pitch, const DxSize *z, int i);
/* dx_coords, p: the board's first square. Needs 14, 18, 22 rows above it and 16, 20, 24 columns left of it */
void dx_rack(unsigned char *p, int pitch, const DxSize *z, int tile, int flags);                /* tile 0: a blank. Clears its place first, held columns and held + rise rows beyond the tile */
void dx_rack_row(unsigned char *p, int pitch, const DxSize *z, int step, const unsigned char tile[7], int held, int marked);    /* all seven; held: 0 to 6 or -1; marked: a bit for each */
void dx_caret(unsigned char *p, int pitch, const DxSize *z, int step, int i);                   /* p: the rack's first tile; a bar before place i, 0 to 7 */

/* The tile under the mouse, its corner at x, y of a picture w by h: clipped, with its shadow. rack: of the rack's size. ok 0: it cannot be dropped here. No value and no blank's mark, as in MAGPIEdx.
   tile: rack 0, a letter 1 to 26, with DX_BLANK for a blank; rack 1, as dx_rack, 0 for a blank, and any tile with DX_BLANK is one too */
void dx_drag(unsigned char *screen, int pitch, int w, int h, const DxSize *z, int x, int y, int tile, int face, int rack, int ok);
void dx_drag_box(const DxSize *z, int x, int y, int rack, int *bx, int *by, int *bw, int *bh);  /* what it covers: save this first, or draw it again after */
#endif
