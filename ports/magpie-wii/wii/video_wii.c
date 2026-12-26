/* The Wii's screen behind screen/vid.h: a flat canvas in memory with a byte a pixel, as the Pentium's 256 color modes are. The board's part of it is larger than it is shown, the panel is shown dot for dot. The pieces that were marked become
   textures in full colors, through a palette of our own, and the drawing chip puts them on the television with the models over them (t3.c). 0 to 15 are the board's colors, of which 2 to 12 are used for the buttons' signs, 16 to 31 the
   panel's, 32 to 255 dxtiles' */
#include <string.h>
#include "hw.h"
#include "app.h"
#include "../screen/vid.h"
#include "../screen/big.h"
#include "../dxtiles/dxtiles.h"
#include "t3.h"
#define W (vid.l->w)
#define WMAX 1004
#define H 768
Vid vid; u8 vid_banked, vid_hush, vid_mute, d_opt, d_heat; u16 vid_epoch; u8 ipat[48][4], iidx[32]; void (*vid_touch)(void);
u8 *vid_ram; u32 vid_rgba[256]; static u32 marks[2][H / 8];     /* a bit for each 32 x 8 pixels: the board's side, 712 wide, and the panel's */
#define SIDE 712
/* RRGGBB: MAGPIEdx's colors as in screen/video.c. Board, panel */
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
/* the buttons' signs in the pad's own colors: green, red, gray, purple, yellow; in the panel, and darker on the tiles, which are the same in both themes */
static const u32 signs_[2][5] = {{0x35c06c, 0xf0555c, 0xc4c8d2, 0x9a7bf0, 0xf2c640}, {0x14864a, 0xc42430, 0x6a7080, 0x5b3fc0, 0xb98a00}}, signt[5] = {0x12783f, 0xb4202a, 0x565c6a, 0x5a3cb4, 0xa06c00};
void vid_rgb(u8 i, u8 *o) { u32 c = i < 32 ? full[vid.light][i] : 0; o[0] = c >> 16; o[1] = c >> 8; o[2] = c; }
u8 vid_dirty(void) { u8 i; for (i = 0; i < H / 8; i++) if (marks[0][i] | marks[1][i]) return 1; return 0; }
static u32 span(s16 x, s16 x1, s16 w) { if (x < 0) x = 0; if (x1 > w) x1 = w; return x >= x1 ? 0 : (2U << ((x1 - 1) >> 5)) - (1U << (x >> 5)); }
void g_mark(s16 x, s16 y, s16 w, s16 h) { s16 x1 = x + w, y1 = y + h; u32 m, k; if (vid_hush) return; if (y < 0) y = 0; if (y1 > H) y1 = H; m = span(x, x1, SIDE); k = span(x - SIDE, x1 - SIDE, W - SIDE); if (!(m | k) || y >= y1) return; for (y >>= 3, y1 = (y1 - 1) >> 3; y <= y1; y++) { marks[0][y] |= m; marks[1][y] |= k; } }
void vid_dac(u8 first, u16 n, const u8 *p) { for (; n--; p += 3) vid_rgba[first++] = (u32)(p[0] * 255 / 63) << 24 | (u32)(p[1] * 255 / 63) << 16 | (u32)(p[2] * 255 / 63) << 8 | 255; g_mark(0, 0, W, H); }
void vid_theme(u8 light) { u8 i; vid.light = light != 0; vid_epoch++; for (i = 0; i < 32; i++) { u32 c = full[vid.light][i]; iidx[i] = i; vid_rgba[i] = c << 8 | 255; } for (i = 0; i < 5; i++) { vid_rgba[2 + i] = signs_[vid.light][i] << 8 | 255; vid_rgba[8 + i] = signt[i] << 8 | 255; } g_mark(0, 0, W, H); t3_colors(); }
u16 vid_detect(void) { vid.card = CARD_VGA; vid.hasvga = 1; if (!vid_ram) { vid_ram = room(WMAX * H); } return vid.modes = 3; }
u8 vid_best(void) { return 0; }
void vid_steady(u8 on) { (void)on; t3_wanted(); }
/* the setting: 0 as the console's own menu says, 1 16:9, 2 4:3 */
u8 vid_shape(void) { return opt.mode == 1 ? 0 : opt.mode == 2 ? 1 : !tv_wide; }
u8 vid_set(u8 m) { m = vid_shape(); vid.mode = m; vid.bpp = 8; vid.l = &layouts[m]; memset(vid_ram, 0, WMAX * H); t3_shape(m); vid_theme(vid.light); vid_steady(opt.steady); return 1; }
void vid_leave(void) { }
u16 vid_linear(void) { return 1; }
/* t3.c asks for it when the chip rests: what is new in the flat picture goes to its texture, in one piece for each row of marks */
void vid_new(void) { s16 b, i, j, k; for (k = 0; k < 2; k++) for (b = 0; b < H / 8; b++) { u32 m = marks[k][b]; s16 x0 = k ? SIDE : 0, end = k ? W : SIDE, n = (end - x0 + 31) >> 5; if (!m) continue; marks[k][b] = 0; for (i = 0; i < n; i = j) { s16 e; if (!(m >> i & 1)) { j = i + 1; continue; } for (j = i; j < n && (m >> j & 1); j++) ; e = x0 + j * 32; t3_dots(x0 + i * 32, b * 8, e > end ? end : e, b * 8 + 8); } } }
void vid_flush(void) { if (vid_dirty()) t3_wanted(); t3_tick(); }
#define INK(x, c) ((c) & 0x80 ? (c) & 0x7F : (x) < vid.l->panx ? (c) : (c) | 16)       /* 0x80: a sign's color */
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
