/* The board and the rack, for every mode by its line of the layout table. In 2 colors, where the consoles use a hue:
   premium squares are patterns (letters checkered, words striped; the double thin, the triple dense), their labels in a clear box; a blank is a tile in negative;
   the last play has a corner folded; a tile laid but not played has a dotted edge, one that a simulation has just put down (SIMSHOW) a wide one, and no points,
   and if it is a blank a line above and below, which no premium square has. In 4 colors the last play is cyan, a blank's letter red;
   a simulation's tile is not filled, only framed. In 16 it is blue, a blank framed in blue. */
#include "vid.h"
#include "app.h"
#include "big.h"
#include "ink.h"
u8 d_opt;
#define L vid.l
#define LOWC (vid.bpp <= 2)
#define BW (vid.bpp == 1)
static const char *const nm[5] = {"", "DL", "TL", "DW", "TW"};
static const u8 bg[5] = {C_EMPTY, C_DL, C_TL, C_DW, C_TW}, lab[5] = {0, C_DLL, C_TLL, C_DWL, C_TWL};
static u8 thick, thickx;        /* a frame's strokes */
static void frame(u16 x, u16 y, u8 w, u8 h, u8 c) { g_fill(x, y, w, thick, c); g_fill(x, y + h - thick, w, thick, c); g_fill(x, y + thick, thickx, h - 2 * thick, c); g_fill(x + w - thickx, y + thick, thickx, h - 2 * thick, c); }
static void strokes(void) { thick = L->sh >= 40 ? 3 : L->sh >= 20 ? 2 : 1; thickx = (u8)((thick * L->sw + L->sh / 2) / L->sh); if (thickx < thick && L->sw > L->sh) thickx = thick; }
/* points: the last digit against (x, y), its lower right corner */
static void digits(const Font VDATA *f, u16 x, u16 y, u8 p, u8 c) { y -= f->h; x -= f->w; if (p >= 10) { g_fill(x - 1 - f->stem, y, f->stem, f->h, c); p -= 10; } g_char(x, y, f, '0' + p, c); }
/* the corner of a tile of the last play, folded */
static void fold(u16 x, u16 y, u8 w, u8 h, u8 c) { u8 n = h / 4 + 1, k = (u8)((L->sw + L->sh / 2) / L->sh), i; for (i = 0; i < n; i++) g_fill(x + w - (n - i) * k, y + i, (n - i) * k, 1, c); }
/* by hand where there are few pixels: across, down */
static const u8 VDATA ar320[2][14] = {{0x04, 0, 0x06, 0, 0xFF, 0, 0xFF, 0x80, 0xFF, 0, 0x06, 0, 0x04, 0}, {0x1C, 0, 0x1C, 0, 0x1C, 0, 0xFF, 0x80, 0x3E, 0, 0x1C, 0, 0x08, 0}};
static const u8 VDATA ar640[2][21] = {{0, 0x60, 0, 0, 0x7C, 0, 0xFF, 0xFF, 0, 0xFF, 0xFF, 0x80, 0xFF, 0xFF, 0, 0, 0x7C, 0, 0, 0x60, 0}, {0x01, 0xC0, 0, 0x01, 0xC0, 0, 0x01, 0xC0, 0, 0x7F, 0xFF, 0, 0x1F, 0xFC, 0, 0x07, 0xF0, 0, 0x01, 0xC0, 0}};
static void arrow(u16 x, u16 y, u8 down, u8 c) { u8 r = (L->th - 2 * thick - 2) * 2 / 5, i, w; u16 cx = x + L->tw / 2, cy = y + L->th / 2; u8 kx = (u8)((L->sw * 2 + L->sh / 2) / L->sh); /* half pixels: kx / 2 columns a row */
  if (L->th == 11) { if (L->tw == 13) g_glyph(x + 2, y + 2, ar320[down != 0], 9, 7, c); else g_glyph(x + 5, y + 2, ar640[down != 0], 17, 7, c); return; }
  if (down) { w = (u8)(r * kx / 4) | 1; g_fill(cx - w / 2, cy - r, w, r, c); for (i = 0; i <= r; i++) { w = (u8)((r - i) * kx) | 1; g_fill(cx - w / 2, cy + i, w, 1, c); } }
  else { u8 s = r / 3, t = (u8)(r * kx / 2); g_fill(cx - t, cy - s, t, 2 * s + 1, c); for (i = 0; i <= r; i++) { w = (u8)((r - i) * kx / 2) + 1; g_fill(cx, cy - i, w, 1, c); if (i) g_fill(cx, cy + i, w, 1, c); } } }
#ifdef HEATMAP
u8 d_heat;
/* heat n of 11 in dots over what is there: more and more of the cool color, then of the hot one in its place, up to all of it. With 2 colors more and more of the dots are lit.
   Ordered dithering: a pixel takes the color if its number in the 4 x 4 pattern is below the color's share of 16 */
void d_dots(u16 x, u16 y, u8 w, u8 h, u8 n, u8 cool, u8 hot, u8 lit) { static const u8 order[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}}, cools[12] = {0, 4, 6, 8, 8, 8, 8, 8, 8, 8, 8, 8}, hots[12] = {0, 0, 0, 0, 2, 4, 6, 8, 10, 12, 14, 16}, lits[12] = {0, 2, 3, 4, 6, 7, 8, 9, 11, 12, 13, 15};
  static u8 VDATA a[4 * 34], b[4 * 34]; u8 r, i, st = (u8)((w + 7) >> 3), nc = BW ? 0 : cools[n], nh = BW ? lits[n] : hots[n]; if (BW) hot = lit;
  for (r = 0; r < h; r++) { u8 VDATA *p = a + r * st, VDATA *q = b + r * st; for (i = 0; i < st; i++) p[i] = q[i] = 0; for (i = 0; i < w; i++) { u8 v = order[r & 3][i & 3]; if (v < nh) q[i >> 3] |= 0x80 >> (i & 7); else if (v < nc) p[i >> 3] |= 0x80 >> (i & 7); } }
  if (nh < nc) g_glyph(x, y, a, w, h, cool); if (nh) g_glyph(x, y, b, w, h, hot); }
#endif
static void square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags) { u16 x = L->bx + (u16)col * L->sw, y = L->by + (u16)row * L->sh; u8 tw = L->tw, th = L->th, no = d_opt & D_NOPOINTS, k; strokes();
  if (tile) { if (thick > L->py) thick = L->py; if (thickx > L->px) thickx = L->px; { u8 b = tile & BLANK, face = kind == Q_LAST ? C_AMBER : C_IVORY, ink = b ? C_RED : C_INK, pt;
    if (BW && b) { face = C_BG; ink = C_IVORY; } else if (kind == Q_LAST && vid.bpp == 2 && vid.light && !b) ink = C_IVORY; pt = LOWC ? ink : C_GRAY;
#ifdef SIMSHOW
    if (kind == Q_SIM) { u8 e = C_BLUE; no = 1; strokes(); if (BW) { e = C_TL; thickx += thickx; } else { face = C_BG; if (LOWC) { if (!b) { ink = C_IVORY; e = C_AMBER; } else e = C_RED; } else if (!b) { face = C_BLUE; if (vid.light) ink = C_IVORY; } else if (!vid.light) ink = C_AMBER; }
      g_fill(x, y, tw, th, e); k = tw - 2 * thickx; if (BW && b) g_fill(x + thickx, y, k, th, C_IVORY); if (face != e) g_fill(x + thickx, y + thick, k, th - 2 * thick, face); }
    else {
#endif
    g_fill(x, y, tw, th, face); if (BW && b) frame(x, y, tw, th, C_IVORY); if (kind == Q_LAST && BW) fold(x, y, tw, th, ink);
    if (kind == Q_PEND) frame(x, y, tw, th, BW ? C_TL : C_BLUE);
#ifdef SIMSHOW
    }
#endif
    g_char(x + (no ? L->lx0 : L->lx - (tw == 27 && th == 11 && tile == 17)), y + (no ? L->ly0 : L->ly), L->tile,         /* CGA 640x200: a pixel between Q and its 10 */
      (b && (d_opt & D_LOWER) ? 'Z' : '@') + (tile & 31), ink);
    if (!no) digits(L->pts, x + tw - L->px, y + th - L->py, b ? 0 : points[tile & 31], pt);
    if (flags & D_CUR) frame(x, y, tw, th, BW ? b ? C_BG : C_INK : flags & D_ALT ? vid.bpp == 2 ? C_BLUE : C_AMBER : C_BLUE); return; } }
  k = LOWC && (flags & (D_CUR | D_TARGET)) ? C_BG : bg[bonus];
#ifdef HEATMAP
  if (d_heat && LOWC) k = C_BG;
#endif
  g_fill(x, y, tw, th, k);
#ifdef HEATMAP
  if (d_heat && d_heat != D_COLD) d_dots(x, y, tw, th, d_heat, C_AMBER, C_RED, C_IVORY);
#endif
  if (flags & D_TARGET) frame(x, y, tw, th, C_BLUE);
  else if (flags & D_CUR) { k = flags & D_ALT ? C_AMBER : C_BLUE; frame(x, y, tw, th, k); arrow(x, y, flags & D_DOWN, k); }
  else if (bonus && !(d_opt & D_NOLABELS)) { const Font VDATA *f = L->text; u8 a = L->adv, sp = f->w == 8, w = 2 * a - 1 + sp + (bonus > 2 ? L->wide->w - (a - 1) : 0); u16 lx = x + (tw - w) / 2, ly = y + (th - f->h + (f->h == 8)) / 2; 
#ifdef HEATMAP
    if (d_heat) { u8 i; if (d_heat != D_COLD) for (i = 0; i < 9; i++) { u16 ox = lx + i % 3 - 1, oy = ly + i / 3 - 1; if (i == 4) continue; g_char(ox, oy, f, nm[bonus][0], k); g_char(ox + a + sp, oy, bonus > 2 ? L->wide : f, nm[bonus][1], k); } } else   /* a line of the square's own color round the label */
#endif
    if (LOWC) g_fill(lx - 1, ly - (f->h == 8), w + 2, f->h + 1, C_BG); g_char(lx, ly, f, nm[bonus][0], lab[bonus]); g_char(lx + a + sp, ly, bonus > 2 ? L->wide : f, nm[bonus][1], lab[bonus]); }
  
#ifdef HEATMAP
  else if (d_heat && d_heat != D_COLD) ;
#endif
  else if ((LOWC || vid.mode == M_EGA) && !bonus) g_fill(x + tw / 2 - thickx / 2, y + th / 2 - thick / 2, thickx, thick, C_GRAY); }
/* In the CGA and Hercules modes every kind of square is kept once drawn, with the gap at its right, and put back as whole bytes: on the 5150 a tile then takes
   a tenth of the time. 27 letters, 27 blanks, 5 empty squares; twice, since a square of 28 bits starts in the middle of every other byte */
#ifdef KEPT_AT                  /* the target finds the room, and may have none: 0. KEEP bytes */
#define kept kept_room
extern u8 VDATA *kept_room;
#else
static u8 VDATA kept[KEEP];
#endif
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags) { static u8 have[118]; static u16 epoch; static u8 opt; u8 i, size; u16 x;
#ifdef HEATMAP
  if (d_heat) { square(row, col, tile, kind, bonus, flags); return; }
#endif
  if (LOWC && !(flags & (D_CUR | D_TARGET)) && (!tile || kind == Q_TILE)) { size = L->th * 4; if (epoch != vid_epoch || opt != d_opt) { epoch = vid_epoch; opt = d_opt; for (i = 0; i < 118; i++) have[i] = 0; }
    i = tile ? tile & BLANK ? 26 + (tile & 31) : (tile & 31) - 1 : 54 + bonus; x = L->bx + (u16)col * L->sw; if (vid.bpp * x & 7) i += 59;
    if (kept && i < 118 && (i + 1U) * size <= KEEP) { u8 VDATA *b = kept + (u16)i * size; u16 y = L->by + (u16)row * L->sh;
      if (have[i]) {
#ifdef VTAP
        vid_mute = 1; square(row, col, tile, kind, bonus, flags); vid_mute = 0;
#endif
        g_cell(x, y, L->sw, L->th, b, 1); return; }
      square(row, col, tile, kind, bonus, flags); g_cell(x, y, L->sw, L->th, b, 0); have[i] = 1; return; } }
  square(row, col, tile, kind, bonus, flags); }
void d_loose(u16 x, u16 y, u8 tile) { u8 b = tile & BLANK, low = b && (d_opt & D_LOWER); strokes(); if (thick > L->py) thick = L->py; if (thickx > L->px) thickx = L->px; g_fill(x, y, L->tw, L->th, C_IVORY); frame(x, y, L->tw, L->th, BW || vid.bpp == 2 ? C_INK : C_BLUE);
  if (tile) g_char(x + L->lx0, y + L->ly0, L->tile, (low ? 'Z' : '@') + (tile & 31), b && !BW ? C_RED : C_INK); }
/* the tile picked: a blue (red) frame, or in negative where there are 2 colors. One marked for exchange: amber (cyan), or its corner folded */
void d_rack(u8 i, u8 tile, u8 flags) { u16 x = L->rx + (u16)i * L->rp, y = L->ry; u8 w = L->rw, h = L->rh, no = d_opt & D_NOPOINTS, face = flags & R_MARK ? C_AMBER : C_IVORY, ink = C_INK; strokes();
  if (tile == 255) { g_fill(x, y, w, h, LOWC ? C_BG : C_EMPTY); if (LOWC && !(flags & R_SEL)) frame(x, y, w, h, C_TL); if (flags & R_SEL) frame(x, y, w, h, C_BLUE); return; }
  if (BW && (flags & R_SEL)) { face = C_BG; ink = C_IVORY; } else if (vid.bpp == 2 && vid.light && (flags & R_MARK)) ink = C_IVORY;
  g_fill(x, y, w, h, face); if (flags & R_SEL) frame(x, y, w, h, BW ? C_IVORY : C_BLUE); if (BW && (flags & R_MARK)) fold(x, y, w, h, ink);
  if (tile) g_char(x + (no ? L->rlx0 : L->rlx), y + (no ? L->rly0 : L->rly), L->rack, '@' + tile, ink);
  if (!no) digits(L->rpts, x + w - L->rpx, y + h - L->rpy, points[tile], LOWC ? ink : C_GRAY); }
void d_coords(void) { const Font VDATA *f = L->coord, VDATA *t = L->text; u8 i; for (i = 0; i < 15; i++) { g_char(L->bx + (u16)i * L->sw + (L->tw - f->w + 1) / 2, L->by > f->h ? L->by - f->h - (f->h == 5) : 0, f, 'A' + i, C_GRAY); g_char(L->bx - (L->bx > 8) - (i < 9 ? L->adv : L->pair->w), L->by + (u16)i * L->sh + (L->th - t->h + (t->h == 8)) / 2, i < 9 ? t : L->pair, i < 9 ? '1' + i : '[' + i - 9, C_GRAY); } }
