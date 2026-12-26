/* The Nintendo 64's screen behind screen/vid.h: one mode of 640 x 480, of which 600 x 440 are used, 20 pixels from each edge, for a television hides some of its picture. It is drawn in memory with a byte a pixel,
   as the Pentium's 256 color modes are; vid_flush turns the pieces that were marked into the 16-bit pixels that the video chip shows, through a palette of our own. 0 to 15 the board's colors, 16 to 31 the panel's,
   32 to 255 dxtiles'. The models (t3.c) are then drawn over these by the drawing chip */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#define W 600
#define H 440
Vid vid; u8 vid_banked, vid_hush, vid_mute, d_opt, d_heat; u16 vid_epoch; u8 ipat[48][4], iidx[32]; void (*vid_touch)(void);
u8 *vid_ram; u16 *vid_fb; static u16 pal[256]; static u32 marks[H / 8];     /* a bit for each 32 x 8 pixels: 0 to 12 the board's side, 400 wide, 16 to 22 the panel's, 200 */
#define SIDE 400
#define LEFT_ 0x1FFFu
#define RIGHT_ 0x7F0000u
/* RRGGBB: MAGPIEdx's colors as in screen/video.c. Board, panel */
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
/* 5 bits each, the lowest bit set: the drawing chip takes it for "fully covered" */
static u16 to16(u32 r, u32 g, u32 b) { return (u16)((r * 31 + 127) / 255 << 11 | (g * 31 + 127) / 255 << 6 | (b * 31 + 127) / 255 << 1 | 1); }
void vid_rgb(u8 i, u8 *o) { u32 c = i < 32 ? full[vid.light][i] : 0; o[0] = c >> 16; o[1] = c >> 8; o[2] = c; }
u16 vid_16(u8 i) { return pal[i]; }
u8 vid_dirty(void) { u8 i; for (i = 0; i < H / 8; i++) if (marks[i]) return 1; return 0; }
static u32 span(s16 x, s16 x1, s16 w) { if (x < 0) x = 0; if (x1 > w) x1 = w; return x >= x1 ? 0 : (2U << ((x1 - 1) >> 5)) - (1U << (x >> 5)); }
void g_mark(s16 x, s16 y, s16 w, s16 h) { s16 x1 = x + w, y1 = y + h; u32 m; if (vid_hush) return; if (y < 0) y = 0; if (y1 > H) y1 = H; m = span(x, x1, SIDE) | span(x - SIDE, x1 - SIDE, W - SIDE) << 16; if (!m || y >= y1) return; for (y >>= 3, y1 = (y1 - 1) >> 3; y <= y1; y++) marks[y] |= m; }
void vid_dac(u8 first, u16 n, const u8 *p) { for (; n--; p += 3) pal[first++] = to16(p[0] * 255 / 63, p[1] * 255 / 63, p[2] * 255 / 63); g_mark(0, 0, W, H); }
void vid_theme(u8 light) { u8 i; vid.light = light != 0; vid_epoch++; for (i = 0; i < 32; i++) { u32 c = full[vid.light][i]; iidx[i] = i; pal[i] = to16(c >> 16, c >> 8 & 255, c & 255); } pal[6] = to16(24, 120, 48); pal[9] = to16(150, 82, 0); pal[5] = to16(72, 80, 100);       /* the same in both themes, for the tiles are; nothing uses these three but the buttons' signs on the tiles */ g_mark(0, 0, W, H); t3_colors(); }
u16 vid_detect(void) { vid.card = CARD_VGA; vid.hasvga = 1; if (!vid_ram) { vid_ram = room(W * H + 16); vid_fb = room(FBW * FBH * 2); } return vid.modes = 1; }
u8 vid_best(void) { return 0; }
void vid_steady(u8 on) { vi_start(vid_fb, FBW, FBH, on); }
u8 vid_set(u8 m) { if (m) return 0; vid.mode = 0; vid.bpp = 8; vid.l = &layouts[0]; memset(vid_ram, 0, W * H); memset(UNCACHED(vid_fb), 0, FBW * FBH * 2); vid_theme(vid.light); vid_steady(opt.steady); return 1; }
void vid_leave(void) { }
u16 vid_linear(void) { return 1; }
static inline void solid(u64 *d, u8 c, u8 n) { u64 v = pal[c]; v |= v << 16; v |= v << 32; while (n--) *d++ = v; }
#define FB(x, y) ((u64 *)UNCACHED(vid_fb + (y) * FBW + (x)))
/* until the television's beam has left these lines, so that nobody sees them half done. Not for tall pieces: they would wait too long, and are seldom */
static void beam(s16 y0, s16 y1) { u32 f = fields; if (y1 - y0 > 200) return; for (;;) { s16 y = (s16)(REG(0xA4400010) & 0x3FE) - 35; if (y < y0 + EDGE - 60 || y > y1 + EDGE || fields - f > 1) return; } }
/* the board's side: blocks that lie over one another go together, as wide as the widest, so that what is drawn anew are rectangles that do not overlap */
u32 fl_n, fl_worst, fl_px, fl_tri, fl_cpu; u32 fl_us; static void flushed(u32 t) { t = count_() - t; fl_n++; fl_us += COUNTS_US(t); if (t > fl_worst) { fl_worst = t; fl_px = t3_px; fl_tri = t3_tris; fl_cpu = t3_cpu; } }
static Box todo_[64]; static u8 ntodo; static void add(s16 x0, s16 y0, s16 x1, s16 y1) { Box *b; u8 i; for (i = 0; i < ntodo; i++) if (todo_[i].x0 == x0 && todo_[i].x1 == x1 && todo_[i].y1 == y0) { todo_[i].y1 = y1; return; } if (ntodo == 64) { t3_picture(todo_, 64); ntodo = 0; } b = &todo_[ntodo++]; b->x0 = x0; b->y0 = y0; b->x1 = x1; b->y1 = y1; }
void vid_flush(void) { s16 b, e, i, j, lo = H, hi = 0; u32 t0 = count_(); rdp_wait(); ntodo = 0;
  for (b = 0; b < H / 8; b = e) { u32 m = 0; e = b + 1; if (!(marks[b] & LEFT_)) continue; for (e = b; e < H / 8 && (marks[e] & LEFT_); e++) { m |= marks[e] & LEFT_; marks[e] &= ~LEFT_; } for (i = 0; !(m >> i & 1); i++) ; for (j = 13; !(m >> (j - 1) & 1); j--) ; i *= 32; j = j * 32 > SIDE ? SIDE : j * 32; add(i, b * 8, j, e * 8); if (b * 8 < lo) lo = b * 8; if (e * 8 > hi) hi = e * 8; }
  for (b = 0; b < H / 8; b++) { u32 m = marks[b] >> 16; if (!m) continue; marks[b] = 0; for (i = 0; i < 7; i = j) { if (!(m >> i & 1)) { j = i + 1; continue; } for (j = i; j < 7 && (m >> j & 1); j++) ; add(SIDE + i * 32, b * 8, SIDE + j * 32 > W ? W : SIDE + j * 32, b * 8 + 8); } }
  if (!ntodo) return; if (hi && !opt.flat) beam(lo, hi); t3_picture(todo_, ntodo); flushed(t0); }
#define INK(x, c) ((x) < vid.l->panx ? (c) : (c) | 16)
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u8 *p = vid_ram + y * W + x; if (!w || !h) return; c = INK(x, c); g_mark(x, y, w, h); while (h--) { memset(p, c, w); p += W; } }
void g_glyph(u16 x, u16 y, const u8 *r, u8 w, u8 h, u8 c) { u8 *p = vid_ram + y * W + x, st = (w + 7) >> 3, i, k; c = INK(x, c); g_mark(x, y, st * 8, h); for (; h--; p += W) for (k = 0; k < st; k++) { u8 b = *r++; for (i = 0; b; i++, b <<= 1) if (b & 0x80) p[k * 8 + i] = c; } }
void g_bits(u16 x, u16 y, const u8 *r, u8 h, u8 c) { g_glyph(x, y, r, 8, h, c); }
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) g_glyph(x, y, f->bits + (u16)i * f->size, f->w, f->h, c); }
u16 g_text(u16 x, u16 y, const char *s, u8 c) { for (; *s; s++, x += vid.l->adv) g_char(x, y, vid.l->text, *s, c); return x; }
u8 g_get(u16 x, u16 y) { return vid_ram[y * W + x]; }
/* draw.c's, for the PC's older modes: not used here, dxtiles draws the board */
u16 g_blocksize(u16 w, u16 h) { return w * h; } void g_block(u16 x, u16 y, u16 w, u16 h, u8 *b, u8 put) { }
void d_square(u8 r, u8 c, u8 t, u8 k, u8 b, u8 f) { } void d_rack(u8 i, u8 t, u8 f) { } void d_coords(void) { } void d_loose(u16 x, u16 y, u8 t) { }
void d_dots(u16 x, u16 y, u8 w, u8 h, u8 n, u8 a, u8 b, u8 c) { }
