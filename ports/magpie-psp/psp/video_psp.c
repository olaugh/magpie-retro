/* The PSP's screen behind screen/vid.h: one mode, 480 x 272. The picture is drawn in memory with a byte a pixel, as the Pentium's 256 color modes are; vid_flush turns the pieces that were marked into the 32-bit
   pixels that the screen shows, through a palette of our own. 0 to 15 the board's colors, 16 to 31 the panel's, 32 to 255 dxtiles' */
#include <string.h>
#include <pspkernel.h>
#include <pspdisplay.h>
#include "vid.h"
#include "big.h"
#define W 480
#define H 272
#define PITCH 512                       /* a line of video memory, pixels */
#define VRAM ((u32 *)0x44000000)        /* past the data cache */
Vid vid; u8 vid_banked, vid_hush, vid_mute, d_opt, d_heat; u16 vid_epoch; u8 ipat[48][4], iidx[32]; void (*vid_touch)(void);
static u8 mem[W * H] __attribute__((aligned(64))); u8 *vid_ram = mem; static u32 pal[256]; static u16 marks[H / 8];     /* a bit for each 32 x 8 pixels */
/* RRGGBB: MAGPIEdx's colors as in screen/video.c. Board, panel */
static const u32 full[2][32] = {
 {0x14161b, 0x262a34, 0x7e2a34, 0x5c3358, 0x274a90, 0x1f5a68, 0xffb0b0, 0xf0b0d0, 0xa8c8ff, 0x9adcf0, 0xefe3c8, 0x14110c, 0xf5c96a, 0xb41a1a, 0x4f8fea, 0x6c6f7c,
  0x14161b, 0x1c1f26, 0x2e3340, 0xe6e8ee, 0xa3a9b7, 0x4f8fea, 0x2a3a58, 0x5fc27a, 0xf07178, 0x5b9bd5, 0x3fa96b, 0xf5c96a, 0xf0a050, 0x14161b, 0xff7070, 0xd06a6e},
 {0xf4f5f7, 0xd9dce4, 0xf4a4a4, 0xf4c4dc, 0xa4c0f4, 0xb4e4ec, 0x8f2424, 0x7a2e4c, 0x1f4a88, 0x1f5368, 0xecd6a0, 0x14110c, 0xf5b23c, 0xb41a1a, 0x1f5fbf, 0x6c6f7c,
  0xf4f5f7, 0xffffff, 0xc3c8d2, 0x1b1e24, 0x5b6270, 0x1f5fbf, 0xc8dcfa, 0x1f7a3a, 0xb3261e, 0x375d80, 0x266540, 0x9a5c00, 0xb85000, 0xf4f5f7, 0xcc1420, 0xc03038}};
void vid_rgb(u8 i, u8 *o) { u32 c = i < 32 ? full[vid.light][i] : 0; o[0] = c >> 16; o[1] = c >> 8; o[2] = c; }
u8 vid_dirty(void) { u8 i; for (i = 0; i < H / 8; i++) if (marks[i]) return 1; return 0; }
void g_mark(s16 x, s16 y, s16 w, s16 h) { s16 x1 = x + w, y1 = y + h; u16 m; if (vid_hush) return; if (x < 0) x = 0; if (y < 0) y = 0; if (x1 > W) x1 = W; if (y1 > H) y1 = H; if (x >= x1 || y >= y1) return; m = (u16)((2U << ((x1 - 1) >> 5)) - (1U << (x >> 5))); for (y >>= 3, y1 = (y1 - 1) >> 3; y <= y1; y++) marks[y] |= m; }
void vid_dac(u8 first, u16 n, const u8 *p) { for (; n--; p += 3) pal[first++] = 0xFF000000u | (u32)(p[2] << 2 | p[2] >> 4) << 16 | (u32)(p[1] << 2 | p[1] >> 4) << 8 | (p[0] << 2 | p[0] >> 4); g_mark(0, 0, W, H); }
void vid_theme(u8 light) { u8 i; vid.light = light != 0; vid_epoch++; for (i = 0; i < 32; i++) { u32 c = full[vid.light][i]; iidx[i] = i; pal[i] = 0xFF000000u | (c & 255) << 16 | (c & 0xFF00) | c >> 16; } g_mark(0, 0, W, H); }
u16 vid_detect(void) { vid.card = CARD_VGA; vid.hasvga = 1; return vid.modes = 1; }
u8 vid_best(void) { return 0; }
u8 vid_set(u8 m) { if (m) return 0; vid.mode = 0; vid.bpp = 8; vid.l = &layouts[0]; memset(mem, 0, sizeof mem); vid_theme(vid.light); vid_flush(); sceDisplaySetMode(PSP_DISPLAY_MODE_LCD, W, H); sceDisplaySetFrameBuf((void *)VRAM, PITCH, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME); return 1; }
void vid_leave(void) { }
u16 vid_linear(void) { return 1; }
void vid_flush(void) { int b, i, j, y; for (b = 0; b < H / 8; b++) { u32 m = marks[b]; if (!m) continue; marks[b] = 0; for (y = b * 8; y < b * 8 + 8; y++) for (i = 0; i < 15; i = j) { if (!(m >> i & 1)) { j = i + 1; continue; } for (j = i; j < 15 && (m >> j & 1); j++) ; { const u8 *s = mem + y * W + i * 32, *e = s + (j - i) * 32; u32 *d = VRAM + y * PITCH + i * 32; for (; s < e; s += 4, d += 4) { d[0] = pal[s[0]]; d[1] = pal[s[1]]; d[2] = pal[s[2]]; d[3] = pal[s[3]]; } } } } }
#define INK(x, c) ((x) < vid.l->panx ? (c) : (c) | 16)
void g_fill(u16 x, u16 y, u16 w, u16 h, u8 c) { u8 *p = mem + y * W + x; if (!w || !h) return; c = INK(x, c); g_mark(x, y, w, h); while (h--) { memset(p, c, w); p += W; } }
void g_glyph(u16 x, u16 y, const u8 *r, u8 w, u8 h, u8 c) { u8 *p = mem + y * W + x, st = (w + 7) >> 3, i, k; c = INK(x, c); g_mark(x, y, st * 8, h); for (; h--; p += W) for (k = 0; k < st; k++) { u8 b = *r++; for (i = 0; b; i++, b <<= 1) if (b & 0x80) p[k * 8 + i] = c; } }
void g_bits(u16 x, u16 y, const u8 *r, u8 h, u8 c) { g_glyph(x, y, r, 8, h, c); }
void g_char(u16 x, u16 y, const Font *f, char ch, u8 c) { u8 i = (u8)(ch - f->first); if (i < f->n) g_glyph(x, y, f->bits + (u16)i * f->size, f->w, f->h, c); }
u16 g_text(u16 x, u16 y, const char *s, u8 c) { for (; *s; s++, x += vid.l->adv) g_char(x, y, vid.l->text, *s, c); return x; }
u8 g_get(u16 x, u16 y) { return mem[y * W + x]; }
/* draw.c's, for the PC's older modes: not used here, dxtiles draws the board */
u16 g_blocksize(u16 w, u16 h) { return w * h; } void g_block(u16 x, u16 y, u16 w, u16 h, u8 *b, u8 put) { }
void d_square(u8 r, u8 c, u8 t, u8 k, u8 b, u8 f) { } void d_rack(u8 i, u8 t, u8 f) { } void d_coords(void) { } void d_loose(u16 x, u16 y, u8 t) { }
void d_dots(u16 x, u16 y, u8 w, u8 h, u8 n, u8 a, u8 b, u8 c) { }
