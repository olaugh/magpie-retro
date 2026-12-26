/* The PlayStation's screen behind screen/vid.h: one mode of 640 x 480, of which 600 x 440 are used, 20 pixels from each edge, for a television hides some of its picture. There is a flat picture with a byte a dot, as the
   Pentium's 256 color modes have, but no room for it in the main memory: it lies in the video memory, beside the picture that is shown. Only the panel's side is in the main memory too, where its text is written; the board's
   side is drawn square by square in a small window (vid_win, vid_put). vid_flush has the pieces that were marked put on the screen by the drawing chip, through a palette of our own, with the models over them (t3.c).
   Palette: 0 to 7 the buttons' signs, 16 to 31 the panel's, 32 to 255 dxtiles' */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#include "pad.h"
#define W 600
#define H 440
Vid vid; u8 vid_banked, vid_hush, vid_mute, d_opt, d_heat; u16 vid_epoch; u8 ipat[48][4], iidx[32]; void (*vid_touch)(void);
u8 *vid_ram; static u16 pal[256]; static u8 palnew; static u32 marks[H / 8];     /* a bit for each 32 x 8 pixels: 0 to 12 the board's side, 400 wide, 16 to 22 the panel's, 200 */
#define LEFT_ 0x1FFFu
/* RRGGBB: MAGPIEdx's colors as in screen/video.c. Board, panel; in the board's 2 to 7, which nothing uses here, the signs: plate, cross, circle, square, triangle, letters */
#define SIGNS 0x3E4454, 0x8FB4F8, 0xFF7A78, 0xF29AD8, 0x56D8A0, 0xF2F4F8
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, SIGNS, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, SIGNS, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
/* 5 bits each. A dot of 0 would be left out by the drawing chip: black has the 16th bit */
static u16 to16(u32 r, u32 g, u32 b) { u16 c = (u16)((r * 31 + 127) / 255 | (g * 31 + 127) / 255 << 5 | (b * 31 + 127) / 255 << 10); return c ? c : 0x8000; }
void vid_rgb(u8 i, u8 *o) { u32 c = i < 32 ? full[vid.light][i] : 0; o[0] = c >> 16; o[1] = c >> 8; o[2] = c; }
u16 vid_16(u8 i) { return pal[i]; }
u8 vid_dirty(void) { u8 i; for (i = 0; i < H / 8; i++) if (marks[i]) return 1; return 0; }
static u32 span(s16 x, s16 x1, s16 w) { if (x < 0) x = 0; if (x1 > w) x1 = w; return x >= x1 ? 0 : (2U << ((x1 - 1) >> 5)) - (1U << (x >> 5)); }
void g_mark(s16 x, s16 y, s16 w, s16 h) { s16 x1 = x + w, y1 = y + h; u32 m; if (vid_hush) return; if (y < 0) y = 0; if (y1 > H) y1 = H; m = span(x, x1, SIDE) | span(x - SIDE, x1 - SIDE, W - SIDE) << 16; if (!m || y >= y1) return; for (y >>= 3, y1 = (y1 - 1) >> 3; y <= y1; y++) marks[y] |= m; }
void vid_dac(u8 first, u16 n, const u8 *p) { for (; n--; p += 3) pal[first++] = to16(p[0] * 255 / 63, p[1] * 255 / 63, p[2] * 255 / 63); palnew = 1; g_mark(0, 0, W, H); }
void vid_theme(u8 light) { u8 i; vid.light = light != 0; vid_epoch++; for (i = 0; i < 32; i++) { u32 c = full[vid.light][i]; iidx[i] = i; pal[i] = to16(c >> 16, c >> 8 & 255, c & 255); } palnew = 1; g_mark(0, 0, W, H); t3_colors(); }
u16 vid_detect(void) { vid.card = CARD_VGA; vid.hasvga = 1; if (!vid_ram) vid_ram = room(PANELW * H); return vid.modes = 1; }
u8 vid_best(void) { return 0; }
/* the picture 640 x 480, whose lines come in two halves in turn; or, steady, 640 x 240, each line made of two (t3.c) */
void vid_steady(u8 on) { steady_ = on; gpu_wait(); GP1 = 0x03000001; GP1 = 0x05000000; GP1 = 0x06C60260; GP1 = 0x07040010; GP1 = on ? 0x08000003 : 0x08000027; gpu_wait(); GP0 = 0xE1000400; GP0 = 0xE6000000; GP0 = 0x02000000; GP0 = 0; GP0 = (u32)496 << 16 | FBW; gpu_wait(); g_mark(0, 0, W, H); GP1 = 0x03000000; }
u8 vid_set(u8 m) { if (m) return 0; vid.mode = 0; vid.bpp = 8; vid.l = &layouts[0]; memset(vid_ram, 0, PANELW * H); vid_theme(vid.light); vid_steady(opt.steady); return 1; }
void vid_leave(void) { }
u16 vid_linear(void) { return 1; }
/* when the beam is past this line of ours: the picture begins some 20 lines after the interrupt, and two of its lines make one of the beam's */
u16 vid_line(s16 y) { return (u16)(21 + (y + EDGE) / 2); }
/* ---- the board's side ---- */
static u32 win[26 * 32 / 4 + 40 * 12];
u8 *vid_win(u16 w, u16 h) { gpu_wait(); memset(win, DX_GROUND, w * h); return (u8 *)win; }
u8 *vid_at(void) { gpu_wait(); return (u8 *)win; }
void vid_put(s16 x, s16 y, u16 w, u16 h) { gpu_load(win, FLATX + (x >> 1), FLATY + y, w >> 1, h); }
void vid_get(s16 x, s16 y, u16 w, u16 h) { gpu_fetch(win, FLATX + (x >> 1), FLATY + y, w >> 1, h); }
/* E1's bit 10: otherwise a fill leaves out the lines of the half picture that is being shown */
void vid_ground(void) { gpu_wait(); GP0 = 0xE1000400; GP0 = 0xE6000000; GP0 = 0x02000000 | (DX_GROUND & 31) << 3 | (((DX_GROUND >> 5 | DX_GROUND << 3) & 31) << 11) | (DX_GROUND >> 2 & 31) << 19; GP0 = (u32)FLATY << 16 | FLATX; GP0 = (u32)H << 16 | 208; gpu_wait(); }        /* two dots at once: 0x2020 as if it were a color */
/* ---- to the screen ---- */
u32 fl_n, fl_worst, fl_us; static Box todo_[64]; static u8 ntodo; static void add(s16 x0, s16 y0, s16 x1, s16 y1) { Box *b; u8 i; for (i = 0; i < ntodo; i++) if (todo_[i].x0 == x0 && todo_[i].x1 == x1 && todo_[i].y1 == y0) { todo_[i].y1 = y1; return; } if (ntodo == 64) { t3_picture(todo_, 64, 0, H); ntodo = 0; } b = &todo_[ntodo++]; b->x0 = x0; b->y0 = y0; b->x1 = x1; b->y1 = y1; }
/* the board's side: blocks that lie over one another go together, as wide as the widest, so that what is drawn anew are rectangles that do not overlap */
void vid_flush(void) { s16 b, e, i, j, lo = H, hi = 0; u32 t0 = now_us(); ntodo = 0; if (palnew) { palnew = 0; gpu_load(pal, PALX, PALY, 256, 1); }
  for (b = 0; b < H / 8; b = e) { e = b + 1; if (!(marks[b] >> 16)) continue; for (; e < H / 8 && marks[e] >> 16; e++) ; gpu_load(vid_ram + b * 8 * PANELW, FLATX + SIDE / 2, FLATY + b * 8, PANELW / 2, (e - b) * 8); }
  for (b = 0; b < H / 8; b = e) { u32 m = 0; e = b + 1; if (!(marks[b] & LEFT_)) continue; for (e = b; e < H / 8 && (marks[e] & LEFT_); e++) { m |= marks[e] & LEFT_; marks[e] &= ~LEFT_; } for (i = 0; !(m >> i & 1); i++) ; for (j = 13; !(m >> (j - 1) & 1); j--) ; i *= 32; j = j * 32 > SIDE ? SIDE : j * 32; add(i, b * 8, j, e * 8);
    if (b * 8 < lo) lo = b * 8; if (e * 8 > hi) hi = e * 8; }
  for (b = 0; b < H / 8; b++) { u32 m = marks[b] >> 16; if (!m) continue; marks[b] = 0; for (i = 0; i < 7; i = j) { if (!(m >> i & 1)) { j = i + 1; continue; } for (j = i; j < 7 && (m >> j & 1); j++) ; add(SIDE + i * 32, b * 8, SIDE + j * 32 > W ? W : SIDE + j * 32, b * 8 + 8); if (b * 8 < lo) lo = b * 8; if (b * 8 + 8 > hi) hi = b * 8 + 8; } }
  if (!ntodo) return; for (i = 1; i < ntodo; i++) { Box b_ = todo_[i]; for (j = i; j && todo_[j - 1].y0 > b_.y0; j--) todo_[j] = todo_[j - 1]; todo_[j] = b_; }       /* from the top down, ahead of the beam */
  t3_picture(todo_, ntodo, lo, hi); t0 = now_us() - t0; fl_n++; fl_us += t0; if (t0 > fl_worst) fl_worst = t0; }
/* ---- the panel's drawing ---- */
#define INK(c) ((c) & RAWC ? (c) & 0x7F : (c) | 16)
#define AT_(x, y) (vid_ram + (y) * PANELW + (x) - SIDE)
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u8 *p = AT_(x, y); if (!w || !h || x < SIDE) return; c = INK(c); g_mark(x, y, w, h); while (h--) { memset(p, c, w); p += PANELW; } }
void g_glyph(u16 x, u16 y, const u8 *r, u8 w, u8 h, u8 c) { u8 *p = AT_(x, y), st = (w + 7) >> 3, k; if (x < SIDE) return; c = INK(c); g_mark(x, y, st * 8, h); for (; h--; p += PANELW) for (k = 0; k < st; k++) { u32 b = (u32)*r++ << 24; u8 *q = p + k * 8; for (; b; b <<= 1, q++) if ((s32)b < 0) *q = c; } }
void g_bits(u16 x, u16 y, const u8 *r, u8 h, u8 c) { g_glyph(x, y, r, 8, h, c); }
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) g_glyph(x, y, f->bits + (u16)i * f->size, f->w, f->h, c); }
u16 g_text(u16 x, u16 y, const char *s, u8 c) { for (; *s; s++, x += vid.l->adv) g_char(x, y, vid.l->text, *s, c); return x; }
u8 g_get(u16 x, u16 y) { return x < SIDE ? 0 : *AT_(x, y); }
/* draw.c's, for the PC's older modes: not used here, dxtiles draws the board */
u16 g_blocksize(u16 w, u16 h) { return w * h; } void g_block(u16 x, u16 y, u16 w, u16 h, u8 *b, u8 put) { }
void d_square(u8 r, u8 c, u8 t, u8 k, u8 b, u8 f) { } void d_rack(u8 i, u8 t, u8 f) { } void d_coords(void) { } void d_loose(u16 x, u16 y, u8 t) { }
void d_dots(u16 x, u16 y, u8 w, u8 h, u8 n, u8 a, u8 b, u8 c) { }
