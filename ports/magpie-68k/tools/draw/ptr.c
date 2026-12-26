#include "ptr.h"
extern Surf scr; u8 ptr_in = 1, ptr_edge = 0;  /* the colors inside and at the edge: theme.c sets them */
/* the arrow, white inside a black edge; on flat screens (640x200) twice as wide and half as high */
static const u16 edge[16] = {0xC000, 0xE000, 0xF000, 0xF800, 0xFC00, 0xFE00, 0xFF00, 0xFF80, 0xFFC0, 0xFFE0, 0xFE00, 0xEF00, 0xCF00, 0x8780, 0x0780, 0x0380},
 fill[16] = {0x0000, 0x4000, 0x6000, 0x7000, 0x7800, 0x7C00, 0x7E00, 0x7F00, 0x7F80, 0x7C00, 0x6C00, 0x4600, 0x0600, 0x0300, 0x0300, 0x0000},
 edgef[9] = {0xF000, 0xFC00, 0xFF00, 0xFFC0, 0xFFF0, 0xFFFC, 0xFFC0, 0xF3F0, 0x01F0}, fillf[9] = {0x0000, 0x3000, 0x3C00, 0x3F00, 0x3FC0, 0x3F00, 0x33C0, 0x00F0, 0x0000};
static u16 save[16 * 2 * 4]; static u16 *sp; static u16 sw, sh; static volatile u8 want; volatile u8 ptr_drawn, ptr_lock; static s16 px, py;
static u8 *rowp(u8 p, u16 wx, u16 y) { return scr.pl[p] + (u32)y * scr.line + wx * scr.step; }
static void erase(void) { u8 p; u16 y, i, *s = save; if (!ptr_drawn) return; ptr_drawn = 0; for (p = 0; p < scr.planes; p++) { u8 *d = rowp(p, (u16)px >> 4, py); for (y = 0; y < sh; y++, d += scr.line) for (i = 0; i < sw; i++) *(u16 *)(d + i * scr.step) = *s++; } }
static void put(s16 x, s16 y) { u8 p, flat = scr.w == 640 && scr.h == 200, n = flat ? 9 : 16, s = x & 15; const u16 *e = flat ? edgef : edge, *f = flat ? fillf : fill; u16 r, i; px = x; py = y; sw = ((u16)x >> 4) + 1 < scr.w >> 4 ? 2 : 1; sh = y + n > scr.h ? scr.h - y : n; sp = save;
  for (p = 0; p < scr.planes; p++) { u8 *d = rowp(p, (u16)x >> 4, y); for (r = 0; r < sh; r++, d += scr.line) { u32 m = (u32)e[r] << 16 >> s, v = (u32)f[r] << 16 >> s; for (i = 0; i < sw; i++) { u16 *q = (u16 *)(d + i * scr.step), o = *q, mm = i ? (u16)m : m >> 16, vv = i ? (u16)v : v >> 16; *sp++ = o; *q = (o & ~mm) | (ptr_in >> p & 1 ? vv : 0) | (ptr_edge >> p & 1 ? mm & ~vv : 0); } } } ptr_drawn = 1; }
void ptr_init(void) { ptr_drawn = 0; ptr_lock = 0; want = 0; }
void ptr_show(u8 on) { ptr_lock++; if (!on) erase(); want = on; ptr_lock--; }
void ptr_move(s16 x, s16 y) { if (ptr_lock || !want || (ptr_drawn && x == px && y == py)) return; erase(); put(x, y); }
void ptr_guard(u16 x, u16 y, u16 w, u16 h) { if (x < (u16)px + 32 && x + w > (u16)(px & ~15) && y < (u16)py + sh && y + h > (u16)py) erase(); }
