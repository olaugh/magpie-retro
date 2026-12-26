/* A copy of tools/draw/board.c (24 December 2026). Changed here: longer arrows, D_OUT (a frame only, for the square a tile is dragged to), small letters for blanks, the caret in the rack.
   That was a copy of magpie-dos/screen/draw.c (24 December 2026): other headers, no VDATA, d_hit added, strokes worked out once, letters told what is under them.
   The board and the rack, for every mode by its line of the layout table. In 2 colors, where the consoles use a hue:
   premium squares are patterns (letters checkered, words striped; the double thin, the triple dense), their labels in a clear box; a blank is a tile in negative;
   the last play has a corner folded; a tile laid but not played has a dotted edge. In 4 colors the last play is cyan, a blank's letter red. */
#define GY u16
#define GROWS const u8
#include "engine.h"
#include "app.h"
#include "big.h"
#include "draw.h"
#include "low.h"
#include "board.h"
u8 d_opt;
#define L vid.l
#define LOWC (vid.bpp <= 2)
#define BW (vid.bpp == 1)
static const char *const nm[5] = {"", "DL", "TL", "DW", "TW"};
static const u8 bg[5] = {C_EMPTY, C_DL, C_TL, C_DW, C_TW}, lab[5] = {0, C_DLL, C_TLL, C_DWL, C_TWL};
static u8 thick, thickx;        /* a frame's strokes */
static void frame(u16 x, u16 y, u8 w, u8 h, u8 c) { g_fill(x, y, w, thick, c); g_fill(x, y + h - thick, w, thick, c); g_fill(x, y + thick, thickx, h - 2 * thick, c); g_fill(x + w - thickx, y + thick, thickx, h - 2 * thick, c); }
static const Layout *had; static void strokes(void) { if (had == L) return; had = L; thick = L->sh >= 40 ? 3 : L->sh >= 20 ? 2 : 1; thickx = (u8)((thick * L->sw + L->sh / 2) / L->sh); if (thickx < thick && L->sw > L->sh) thickx = thick; }
/* points: the last digit against (x, y), its lower right corner */
static void digits(const Font *f, u16 x, u16 y, u8 p, u8 c, u8 on) { y -= f->h; x -= f->w; if (p >= 10) { g_fill(x - 1 - f->stem, y, f->stem, f->h, c); p -= 10; } g_charon(x, y, f, '0' + p, c, on); }
/* the letters worth 10 stand at the left edge, for two digits need the room: the columns before a letter's first */
static u8 lead(const Font *f, u8 t) { const u8 *b = f->bits + (u16)(u8)('@' + t - f->first) * f->size; u8 m = 0, i, n = 0; for (i = 0; i < f->h; i++, b += f->stride) m |= *b; while (n < 8 && !(m & 0x80)) { m <<= 1; n++; } return n; }
static void letter(u16 x, u16 y, const Font *f, u8 t, u8 ten, u8 c, u8 on) { if (ten) g_char(x - lead(f, t), y, f, '@' + t, c); else g_charon(x, y, f, '@' + t, c, on); }
/* the corner of a tile of the last play, folded */
static void fold(u16 x, u16 y, u8 w, u8 h, u8 c) { u8 n = h / 4 + 1, k = (u8)((L->sw + L->sh / 2) / L->sh), i; for (i = 0; i < n; i++) g_fill(x + w - (n - i) * k, y + i, (n - i) * k, 1, c); }
static void arrow(u16 x, u16 y, u8 down, u8 c) { u8 r = (L->th * 3 + 5) / 10, i, w; u16 cx = x + L->tw / 2, cy = y + L->th / 2; u8 kx = (u8)((L->sw * 2 + L->sh / 2) / L->sh); /* half pixels: kx / 2 columns a row */
  if (down) { w = (u8)(r * kx / 4) | 1; g_fill(cx - w / 2, cy - r, w, r, c); for (i = 0; i <= r; i++) { w = (u8)((r - i) * kx) | 1; g_fill(cx - w / 2, cy + i, w, 1, c); } }
  else { u8 s = r / 3, t = (u8)(r * kx / 2); g_fill(cx - t, cy - s, t, 2 * s + 1, c); for (i = 0; i <= r; i++) { w = (u8)((r - i) * kx / 2) + 1; g_fill(cx, cy - i, w, 1, c); if (i) g_fill(cx, cy + i, w, 1, c); } } }
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags) { u16 x = L->bx + (u16)col * L->sw, y = L->by + (u16)row * L->sh; u8 tw = L->tw, th = L->th, no = d_opt & D_NOPOINTS, k; strokes();
  if (tile) { u8 t0 = thick, tx0 = thickx; if (thick > L->py) thick = L->py; if (thickx > L->px) thickx = L->px; { u8 b = tile & BLANK, face = kind == Q_LAST ? C_AMBER : C_IVORY, ink = b ? C_RED : C_INK, pt;
    if (BW && b) { face = C_BG; ink = C_IVORY; } else if (kind == Q_LAST && vid.bpp == 2 && vid.light && !b) ink = C_IVORY; pt = LOWC ? ink : C_GRAY;
    g_fill(x, y, tw, th, face); if (BW && b) frame(x, y, tw, th, C_IVORY); if (kind == Q_LAST && BW) fold(x, y, tw, th, ink);
    if (kind == Q_PEND) frame(x, y, tw, th, BW ? C_TL : C_BLUE);
    { const Font *f = L->tile; u8 ch = '@' + (tile & 31), up = 0; if (b && (d_opt & D_LOWER)) { f = f->h == 10 ? &f_lowpal : f->h == 8 ? &f_low640 : f->h == 17 ? &f_lowpalace : &f_lowntlace; ch += 32; up = L->ly + f->h > th ? 1 : 0; }
      if (!b) letter(x + (no ? L->lx0 : L->lx), y + (no ? L->ly0 : L->ly), f, tile & 31, !no && points[tile & 31] >= 10, ink, face); else g_charon(x + (no ? L->lx0 : L->lx), y + (no ? L->ly0 : L->ly) - up, f, ch, ink, face); }
    if (!no) digits(L->pts, x + tw - L->px, y + th - L->py, b ? 0 : points[tile & 31], pt, face);
    if (flags & D_CUR) frame(x, y, tw, th, BW ? b ? C_BG : C_INK : flags & D_ALT ? vid.bpp == 2 ? C_BLUE : C_AMBER : C_BLUE); thick = t0; thickx = tx0; return; } }
  k = LOWC && (flags & D_CUR) ? C_BG : bg[bonus]; g_fill(x, y, tw, th, k);
  if (flags & D_OUT) { frame(x, y, tw, th, C_BLUE); return; }
  if (flags & D_CUR) { k = flags & D_ALT ? C_AMBER : C_BLUE; frame(x, y, tw, th, k); arrow(x, y, flags & D_DOWN, k); }
  else if (bonus && !(d_opt & D_NOLABELS)) { const Font *f = L->text; u8 a = L->adv, sp = f->w == 8, w = 2 * a - 1 + sp; u16 lx = x + (tw - w) / 2, ly = y + (th - f->h + (f->h == 8)) / 2; if (LOWC) g_fill(lx - 1, ly - (f->h == 8), w + 2, f->h + 1, C_BG); g_char(lx, ly, f, nm[bonus][0], lab[bonus]); g_char(lx + a + sp, ly, f, nm[bonus][1], lab[bonus]); }
  else if (LOWC && !bonus) g_fill(x + tw / 2 - thickx / 2, y + th / 2 - thick / 2, thickx, thick, C_GRAY); }
/* the tile picked: a blue (red) frame, or in negative where there are 2 colors. One marked for exchange: amber (cyan), or its corner folded */
void d_rack(u8 i, u8 tile, u8 flags) { u16 x = L->rx + (u16)i * L->rp, y = L->ry; u8 w = L->rw, h = L->rh, no = d_opt & D_NOPOINTS, face = flags & R_MARK ? C_AMBER : C_IVORY, ink = C_INK; strokes();
  if (tile == 255) { g_fill(x, y, w, h, LOWC ? C_BG : C_EMPTY); if (LOWC && !(flags & R_SEL)) frame(x, y, w, h, C_TL); if (flags & R_SEL) frame(x, y, w, h, C_BLUE); return; }
  if (BW && (flags & R_SEL)) { face = C_BG; ink = C_IVORY; } else if (vid.bpp == 2 && vid.light && (flags & R_MARK)) ink = C_IVORY;
  g_fill(x, y, w, h, face); if (flags & R_SEL) frame(x, y, w, h, BW ? C_IVORY : C_BLUE); if (BW && (flags & R_MARK)) fold(x, y, w, h, ink);
  if (tile) letter(x + (no ? L->rlx0 : L->rlx), y + (no ? L->rly0 : L->rly), L->rack, tile, !no && points[tile] >= 10, ink, face);
  if (!no) digits(L->rpts, x + w - L->rpx, y + h - L->rpy, points[tile], LOWC ? ink : C_GRAY, face); }
void d_coords(void) { const Font *f = L->coord, *t = L->text; u8 i; for (i = 0; i < 15; i++) { g_char(L->bx + (u16)i * L->sw + (L->tw - f->w + 1) / 2, L->by - f->h - (f->h == 5), f, 'A' + i, C_GRAY); g_char(L->bx - 1 - (i < 9 ? L->adv : L->pair->w), L->by + (u16)i * L->sh + (L->th - t->h + (t->h == 8)) / 2, i < 9 ? t : L->pair, i < 9 ? '1' + i : '[' + i - 9, C_GRAY); } }
u8 d_hit(s16 x, s16 y) { u16 c, r; if (x >= (s16)L->bx && y >= (s16)L->by) { c = (u16)(x - L->bx) / L->sw; r = (u16)(y - L->by) / L->sh; if (c < 15 && r < 15) return r * 15 + c; } if (x >= (s16)L->rx && y >= (s16)L->ry && y < (s16)(L->ry + L->rh)) { c = (u16)(x - L->rx) / L->rp; if (c < 7 && (u16)(x - L->rx) % L->rp < L->rw) return 225 + c; } return 255; }
/* a bar before place i of the rack (7: after the last), or none there: the ground again */
void d_caret(u8 i, u8 on) { u8 g = L->rp - L->rw, w = g > 3 ? 4 : g; g_fill(i ? L->rx + (u16)i * L->rp - (g + w) / 2 : L->rx - w - 1, L->ry, w, L->rh, on ? C_BLUE : C_BG); }
