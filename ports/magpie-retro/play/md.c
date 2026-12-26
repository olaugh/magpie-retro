/* the Genesis: video, pad, a copy of the screen in memory sent over in the blanks */
#include "../../common/app.h"
#include "../../common/big.h"
#include "screen.h"
#include "../../common/keep.h"
#define VDATA (*(volatile u16 *)0xC00000)
#define VDATAL (*(volatile u32 *)0xC00000)
#define VCTRL (*(volatile u16 *)0xC00004)
#define VCTRLL (*(volatile u32 *)0xC00004)
volatile u32 frames; volatile u8 pad, taps; volatile u8 busy;
u32 shadow[28 * 40 * 8]; static u8 lo[28], hi[28];     /* cells changed in each row */
static const u32 expand[16] = {0,0xF,0xF0,0xFF,0xF00,0xF0F,0xFF0,0xFFF,0xF000,0xF00F,0xF0F0,0xF0FF,0xFF00,0xFF0F,0xFFF0,0xFFFF};
static const u32 solid[16] = {0,0x11111111,0x22222222,0x33333333,0x44444444,0x55555555,0x66666666,0x77777777,0x88888888,0x99999999,0xAAAAAAAA,0xBBBBBBBB,0xCCCCCCCC,0xDDDDDDDD,0xEEEEEEEE,0xFFFFFFFF};
/* ---- the battery RAM: 32 KB in the odd bytes from $200000, over the ROM while $A130F1 says so (1 in, 3 in and write protected, 2 out). SAVES.md
   This code and all it reads are below $20000 or in work RAM. Pieces of 32 words, with interrupts off: a third of a millisecond */
#define SVREG (*(volatile u8 *)0xA130F1)
#ifdef DICT_CSW24
#define SVLEX 0x4357
#else
#define SVLEX 0x4E57
#endif
#define SVAT 64         /* nothing is kept in the first and the last bytes: they are the likeliest to be lost as the power comes and goes */
static u16 s1, s2;
/* n words (even addresses in work RAM) between the battery RAM at byte at and ram. what: SV_TEST just adds them up */
static void svcopy(u16 at, u16 *ram, u16 n, u8 what) { volatile u8 *p = (volatile u8 *)0x200001 + ((u32)at << 1); u16 a = s1, b = s2, d = 0, k, sr;
  while (n) { k = n > 32 ? 32 : n; n -= k; __asm__ volatile("move.w %%sr, %0\n\tmove.w #0x2700, %%sr" : "=d"(sr)); SVREG = what == SV_PUT ? 1 : 3;
    if (what == SV_PUT) do { d = *ram++; __asm__ volatile("movep.w %1, 0(%0)" : : "a"(p), "d"(d) : "memory"); p += 4; a += d; b += a; } while (--k);
    else do { __asm__ volatile("movep.w 0(%1), %0" : "=d"(d) : "a"(p) : "memory"); p += 4; a += d; b += a; if (what == SV_GET) *ram++ = d; } while (--k);
    SVREG = 2; __asm__ volatile("move.w %0, %%sr" : : "d"(sr)); }
  s1 = a; s2 = b; }
u8 sv(u8 kind, u8 i, void *ram, u8 what) { static const struct { u16 at, step, size; } t[4] = {{SVAT, 3072, sizeof(Game)}, {SVAT + 6144, 64, sizeof(KeepClock)}, {SVAT + 6272, sizeof(KeepHead) + sizeof(Best), sizeof(Best)}, {SVAT + 6272 + MAXTURNS * (sizeof(KeepHead) + sizeof(Best)), sizeof(KeepHead) + sizeof(Kept), sizeof(Kept)}};
  u16 at = t[kind].at + i * t[kind].step, n = t[kind].size >> 1; static u16 none[2]; _Static_assert(sizeof(Game) + sizeof(KeepHead) <= 3072 && SVAT + 6272 + MAXTURNS * (2 * sizeof(KeepHead) + sizeof(Best) + sizeof(Kept)) < 32768 && !(sizeof(Game) & 1) && !(sizeof(Best) & 1) && !(sizeof(Kept) & 1), "battery RAM");
  if (what == SV_PUT) svcopy(at, none, 2, SV_PUT); else svcopy(at, hd.sum, 2, SV_GET);
  s1 = SVLEX + KV; s2 = n + (kind << 13) + (i << 1); svcopy(at + 4, &hd.gid, sizeof hd / 2 - 2, what == SV_PUT ? SV_PUT : SV_GET); svcopy(at + sizeof hd, ram, n, what == SV_PUT ? SV_PUT : SV_TEST);
  if (what == SV_PUT) { hd.sum[0] = s1; hd.sum[1] = s2; svcopy(at, hd.sum, 2, SV_PUT); return 1; }
  if (hd.sum[0] != s1 || hd.sum[1] != s2) return 0; if (what == SV_GET) svcopy(at + sizeof hd, ram, n, SV_GET); return 1; }
void sv_wipe(void) { static u16 z[32]; u16 a; for (a = 0; a < 32768; a += 64) svcopy(a, z, 32, SV_PUT); }
static u32 mask(u8 b) { return expand[b >> 4] << 16 | expand[b & 15]; }
static u32 *cell(u16 x, u8 y) { return shadow + (u16)((u16)(y >> 3) * 320 + (x & ~7)) + (y & 7); }
static void touch(u8 y, u8 a, u8 b) { u8 r = y >> 3; if (a < lo[r]) lo[r] = a; if (b > hi[r]) hi[r] = b; }
void g_fill(u16 x, u8 y, u16 w, u8 h, u8 c) { u32 s = solid[c], ml, mr, *p, *q; u8 a, b, i; if (!w) return; a = x >> 3; b = (x + w - 1) >> 3; ml = mask(0xFF >> (x & 7)); mr = mask((u8)(0xFF00 >> (((x + w - 1) & 7) + 1))); if (a == b) ml &= mr; p = cell(x, y);
  while (h--) { if (!(y & 7)) p = cell(x, y); touch(y, a, b); q = p; *q = (*q & ~ml) | (s & ml); if (a != b) { for (i = b - a; --i; ) { q += 8; *q = s; } q += 8; *q = (*q & ~mr) | (s & mr); } p++; y++; } }
void g_bits(u16 x, u8 y, const u8 *f, u8 h, u8 c) { u32 s = solid[c], m; u8 sh = x & 7, a = x >> 3, r; u32 *p = cell(x, y); for (; h--; y++) { if (!(y & 7)) p = cell(x, y); r = *f++; if (r) { touch(y, a, sh ? a + 1 : a); m = mask(r >> sh); *p = (*p & ~m) | (s & m); if (sh && a < 39) { m = mask((u8)(r << (8 - sh))); p[8] = (p[8] & ~m) | (s & m); } } p++; } }
/* sends changed cells, as many as a blank has time for */
static void flush(void) { static u8 r; u8 k; s16 room = 6400; for (k = 0; k < 28; k++) { if (lo[r] <= hi[r]) { u8 a = lo[r], b = hi[r] < 40 ? hi[r] : 39; u16 n = (u16)(b - a + 1) << 4, v = (u16)((u16)r * 40 + a + 1) << 5; u32 s; if (room < n * 2) return; room -= n * 2; s = (u32)(shadow + (u16)((u16)r * 40 + a) * 8) >> 1;
        VCTRL = 0x8154 | 0x20; VCTRL = 0x9300 | (n & 255); VCTRL = 0x9400 | n >> 8; VCTRL = 0x9500 | (s & 255); VCTRL = 0x9600 | (s >> 8 & 255); VCTRL = 0x9700 | (s >> 16 & 127); { static volatile u16 last; last = 0x80 | v >> 14; VCTRL = 0x4000 | (v & 0x3FFF); VCTRL = last; } VCTRL = 0x8164; lo[r] = 255; hi[r] = 0; } r = r == 27 ? 0 : r + 1; } }
u8 v_pad(void) { u32 f = frames; while (frames == f) ; flush(); keep_clock(); return pad; }
void v_work(void) {} u16 v_ticks(void) { return (u16)frames; }
u8 v_held(void) { return taps; }
void v_busy(u8 on) { if (on) { taps = 0; u8 i; for (i = 0; i < 8; i++) v_pad(); } busy = on; }
static u16 rgb(u32 c) { static u8 v[3]; u8 i; for (i = 0; i < 3; i++) { u8 x = c >> 16; c <<= 8; v[i] = light ? (u16)(x * 7 + 127) >> 8 : (u16)(x + 16) >> 5; if (v[i] > 7) v[i] = 7; } return v[2] << 9 | v[1] << 5 | v[0] << 1; }
void v_theme(void) { u8 i; const u32 *c = colors[light << 1]; static u16 p[32]; for (i = 0; i < 32; i++) p[i] = rgb(c[i]); v_pad(); VCTRLL = 0xC0000000; for (i = 0; i < 32; i++) VDATA = p[i]; }
int main(void) { if (*(volatile u8 *)0xA10001 & 0x40) hz = 50; static const u16 regs[] = {0x8004, 0x8154, 0x8230, 0x8300, 0x8407, 0x8578, 0x8700, 0x8AFF, 0x8B00, 0x8C81, 0x8D3C, 0x8F02, 0x9001, 0x9100, 0x9200}; u16 i, j; u8 r;
  for (i = 0; i < sizeof regs / 2; i++) VCTRL = regs[i]; VCTRLL = 0x40000000; for (i = 0; i < 0x4000; i++) VDATAL = 0; 
  /* plane A at C000: every cell its own tile; the panel's columns in the second palette */
  for (j = 0; j < 28; j++) { VCTRLL = 0x40000003 | (u32)(j << 7) << 16; for (i = 0; i < 40; i++) VDATA = (j * 40 + i + 1) | (i >= PANX / 8 ? 0x2000 : 0); }
  for (r = 0; r < 28; r++) { lo[r] = 0; hi[r] = 39; }
  VCTRL = 0x8164; __asm__ volatile("move.w #0x2000, %sr"); keep_load(); v_theme(); app(); return 0; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, unsigned long n) { u8 *a = d; while (n--) *a++ = c; return d; }
