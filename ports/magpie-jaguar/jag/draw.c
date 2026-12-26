/* The board and the rack. The other small screens' look (magpie-dos/screen/draw.c, the Genesis's tiles), with what 16 bits a dot allow: the heat map has colors of its own instead of dots of two */
#include "app.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "heat.h"
#define L vid.l
u8 d_opt, d_heat; extern u16 vid_ink(u8 c), rgb16(u8 r, u8 g, u8 b); extern void p_fill(u16 x, u16 y, u16 w, u16 h, u16 ink);
static const char *const nm[5] = {"", "DL", "TL", "DW", "TW"};
static const u8 bg[5] = {C_EMPTY, C_DL, C_TL, C_DW, C_TW}, lab[5] = {0, C_DLL, C_TLL, C_DWL, C_TWL};
/* from the plain square's color by way of amber to red: 1 to HEATS */
u16 heat_ink(u8 n) { static const u8 to[2][3][3] = {{{0x3a, 0x34, 0x34}, {0xd8, 0x92, 0x2c}, {0xe0, 0x2a, 0x20}}, {{0xee, 0xdc, 0xbc}, {0xf0, 0xa0, 0x3c}, {0xc4, 0x1c, 0x1c}}}; const u8 (*t)[3] = to[vid.light]; u8 i, c[3], k = n > 6; u16 f = k ? n - 6 : n - 1, m = 5; for (i = 0; i < 3; i++) c[i] = (u8)((t[k][i] * (m - f) + t[k + 1][i] * f) / m); return rgb16(c[0], c[1], c[2]); }
static void frame(u16 x, u16 y, u8 w, u8 h, u8 c) { g_fill(x, y, w, 1, c); g_fill(x, y + h - 1, w, 1, c); g_fill(x, y + 1, 1, h - 2, c); g_fill(x + w - 1, y + 1, 1, h - 2, c); }
/* points: the last digit against (x, y), its lower right corner */
static void digits(const Font *f, u16 x, u16 y, u8 p, u8 c) { y -= f->h; x -= f->w; if (p >= 10) { g_fill(x - 2, y, 1, f->h, c); p -= 10; } g_char(x, y, f, '0' + p, c); }
static void corners(u16 x, u16 y, u8 w, u8 h) { g_fill(x, y, 1, 1, C_BG); g_fill(x + w - 1, y, 1, 1, C_BG); g_fill(x, y + h - 1, 1, 1, C_BG); g_fill(x + w - 1, y + h - 1, 1, 1, C_BG); }
static const u8 ar[2][18] = {{0, 0, 0x04, 0, 0x06, 0, 0xFF, 0, 0xFF, 0x80, 0xFF, 0, 0x06, 0, 0x04, 0, 0, 0}, {0x1C, 0, 0x1C, 0, 0x1C, 0, 0x1C, 0, 0xFF, 0x80, 0x7F, 0, 0x3E, 0, 0x1C, 0, 0x08, 0}};
void d_square(u8 row, u8 col, u8 tile, u8 kind, u8 bonus, u8 flags) { u16 x = L->bx + (u16)col * L->sw, y = L->by + (u16)row * L->sh; u8 tw = L->tw, th = L->th, no = d_opt & D_NOPOINTS;
  if (tile) { u8 b = tile & BLANK, face = kind == Q_LAST ? C_AMBER : C_IVORY, ink = b ? C_RED : C_INK, pt = b ? C_RED : C_GRAY;
    if (kind == Q_SIM) { face = C_BLUE; if (b) ink = C_AMBER; else if (vid.light) ink = C_IVORY; no = 1; }
    g_fill(x, y, tw, th, face); if (kind == Q_PEND) frame(x, y, tw, th, C_BLUE); corners(x, y, tw, th);
    g_char(x + (no ? L->lx0 : L->lx), y + (no ? L->ly0 : L->ly), L->tile, (b && (d_opt & D_LOWER) ? 'Z' : '@') + (tile & 31), ink); if (!no) digits(L->pts, x + tw - L->px, y + th - L->py, b ? 0 : points[tile & 31], pt);
    if (flags & D_CUR) frame(x, y, tw, th, flags & D_ALT ? C_AMBER : C_BLUE); return; }
  if (d_heat && d_heat != D_COLD) p_fill(x, y, tw, th, heat_ink(d_heat)); else g_fill(x, y, tw, th, bg[bonus]);
  if (flags & D_TARGET) { frame(x, y, tw, th, C_BLUE); return; }
  if (flags & D_CUR) { u8 k = flags & D_ALT ? C_AMBER : C_BLUE; frame(x, y, tw, th, k); g_glyph(x + 2, y + 2, ar[(flags & D_DOWN) != 0], 9, 9, k); return; }
  if (bonus && !(d_opt & D_NOLABELS)) { const Font *f = L->text; u8 a = L->adv, w = 2 * a - 1 + (bonus > 2 ? L->wide->w - (a - 1) : 0), hot = d_heat && d_heat != D_COLD, c = hot ? vid.light && d_heat < 7 ? C_INK : C_IVORY : lab[bonus]; u16 lx = x + (tw - w) / 2, ly = y + (th - f->h + 1) / 2; g_char(lx, ly, f, nm[bonus][0], c); g_char(lx + a, ly, bonus > 2 ? L->wide : f, nm[bonus][1], c); } }
/* the tile picked: a blue frame. One marked for exchange: amber */
void d_rack(u8 i, u8 tile, u8 flags) { u16 x = L->rx + (u16)i * L->rp, y = L->ry; u8 w = L->rw, h = L->rh, no = d_opt & D_NOPOINTS, face = flags & R_MARK ? C_AMBER : C_IVORY;
  if (tile == 255) { g_fill(x, y, w, h, C_EMPTY); if (flags & R_SEL) frame(x, y, w, h, C_BLUE); return; }
  g_fill(x, y, w, h, face); if (flags & R_SEL) { frame(x, y, w, h, C_BLUE); frame(x + 1, y + 1, w - 2, h - 2, C_BLUE); } corners(x, y, w, h);
  if (tile) g_char(x + (no ? L->rlx0 : L->rlx), y + (no ? L->rly0 : L->rly), L->rack, '@' + tile, C_INK); if (!no) digits(L->rpts, x + w - 1 - L->rpx, y + h - 1 - L->rpy, points[tile], C_GRAY); }
void d_coords(void) { const Font *f = L->coord, *t = L->text; u8 i; for (i = 0; i < 15; i++) { g_char(L->bx + (u16)i * L->sw + (L->tw - f->w + 1) / 2, L->by - f->h - 1, f, 'A' + i, C_GRAY); g_char(L->bx - 1 - (i < 9 ? L->adv : L->pair->w), L->by + (u16)i * L->sh + (L->th - t->h + 1) / 2, i < 9 ? t : L->pair, i < 9 ? '1' + i : '[' + i - 9, C_GRAY); } }
void d_loose(u16 x, u16 y, u8 tile) { }
