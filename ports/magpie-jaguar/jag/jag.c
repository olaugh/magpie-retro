/* The machine: the picture, the pad, the blitter, the serial memory */
#include "hw.h"
volatile u32 fields; u16 lines_; u32 objects[4], *list_at; extern u8 hz;
static u32 list[16] __attribute__((aligned(32)));
#define PH(n, hi, lo) { list[2 * (n)] = (hi); list[2 * (n) + 1] = (lo); }
/* The object list. Two branches keep the object processor to the lines of the picture, for on the console it runs on every line; then one object, the whole picture. Its two phrases are written anew at every picture (start.s) */
extern u16 lines_; static u16 vi_;
static void video(void) { u8 ntsc = (R16(0xF14002) & 16) != 0; u16 hmid = ntsc ? 823 : 843, w = ntsc ? 1409 : 1381, vmid = ntsc ? 266 : 322, h = 240, top; u32 stop;
  hz = ntsc ? 60 : 50; lines_ = ntsc ? 524 : 624; top = (vmid - h) & ~1; list_at = list + 4; stop = (u32)(list + 8);
  /* after the last line, before the first: to the stop */
  PH(0, stop >> 11, stop << 21 | 2UL << 14 | (u32)(top + 2 * h) << 3 | 3)
  PH(1, stop >> 11, stop << 21 | 1UL << 14 | (u32)top << 3 | 3)
  objects[0] = FRONT << 8 | stop >> 11; objects[1] = stop << 21 | (u32)h << 14 | (u32)top << 3;
  { u16 x = ((w >> 2) - 320) / 2; objects[2] = 80 >> 4; objects[3] = (u32)(80 & 15) << 28 | 80UL << 18 | 1UL << 15 | 4UL << 12 | x; }
  list[4] = objects[0]; list[5] = objects[1]; list[6] = objects[2]; list[7] = objects[3]; PH(4, 0, 4)
  R16(0xF00038) = hmid - w / 2 + 4; R16(0xF0003A) = hmid - w / 2 + 4; R16(0xF0003C) = (w / 2 - 1) | 0x400; R16(0xF00046) = vmid - h - 1; R16(0xF00048) = 0xFFFF; R16(0xF0002A) = 0; R16(0xF0002C) = 0; R16(0xF00058) = 0;
  { u32 a = (u32)list; R32(0xF00020) = a << 16 | a >> 16; } R16(0xF00026) = 0; R16(0xF0004E) = vi_ = (top + 2 * h) | 1; R16(0xF10020) = 0x0202; R16(0xF000E0) = 0x1F13; R16(0xF00028) = 0x06C7;   /* RGB, 16 bits, dots 4 clocks wide */ }
void jag_start(void) { u32 i; for (i = 0; i < 38400; i++) ((u32 *)FRONT)[i] = 0; video(); __asm__ volatile("move.w #0x2000, %sr"); }
/* ---- time ---- */
/* vi_: the interrupt's line, where the count of pictures goes up */
u32 halves(void) { u32 f; u16 v; do { f = fields; v = R16(0xF00006) & 0x7FF; } while (f != fields); v = v >= vi_ ? v - vi_ : v + lines_ - vi_; return f * lines_ + v; }
u32 now_ms(void) { return fields * 1000UL / hz; }
/* ---- the pad: its rows are asked for one after the other. A press or a release that comes while the engine works is not lost ---- */
#define KEEP 32
static u32 changes[KEEP]; static volatile u8 ch_in, ch_out; static u32 seen, before_;
void pad_read(void) { static const u16 row[4] = {0x81FE, 0x81FD, 0x81FB, 0x81F7}; u32 b = 0; u8 i; for (i = 0; i < 4; i++) { u16 j, k; R16(0xF14000) = row[i]; j = ~R16(0xF14000); k = ~R16(0xF14002); j >>= 8; k &= 3;
    b |= (u32)(j & 15) << (i * 4); if (k & 2) b |= B_A << i; if (i == 0 && (k & 1)) b |= B_PAUSE; }
#ifdef ROBOT
  { extern u32 robot_keys(void); b = robot_keys(); }
#endif
  /* the same in two pictures running: contacts bounce */
  if (b == before_ && b != seen && (u8)(ch_in - ch_out) < KEEP) { changes[ch_in & (KEEP - 1)] = seen = b; ch_in++; } before_ = b; }
u8 pad_next(u32 *b) { if (ch_in == ch_out) return 0; *b = changes[ch_out & (KEEP - 1)]; ch_out++; return 1; }
/* ---- the blitter ---- */
#define A1_BASE R32(0xF02200)
#define A1_FLAGS R32(0xF02204)
#define A1_CLIP R32(0xF02208)
#define A1_PIXEL R32(0xF0220C)
#define A1_STEP R32(0xF02210)
#define A1_FSTEP R32(0xF02214)
#define A1_FPIXEL R32(0xF02218)
#define A2_BASE R32(0xF02224)
#define A2_FLAGS R32(0xF02228)
#define A2_PIXEL R32(0xF02230)
#define A2_STEP R32(0xF02234)
#define B_CMD R32(0xF02238)
#define B_COUNT R32(0xF0223C)
#define B_PATD ((volatile u32 *)0xF02268)
#define PIX16 (4UL << 3)
#define WID320 0x4200UL          /* 1.25 x 2^8 */
void blit_wait(void) { while (!(B_CMD & 1)) ; }
void blit_fill(u32 base, u16 x, u16 y, u16 w, u16 h, u16 c) { u32 p = (u32)c << 16 | c; blit_wait(); A1_BASE = base; A1_FLAGS = PIX16 | WID320; A1_CLIP = 0; A1_PIXEL = (u32)y << 16 | x; A1_FPIXEL = 0; A1_FSTEP = 0; 
  /* by whole phrases the pointer ends at the next phrase's start: back to x of the next line */
  A1_STEP = 1UL << 16 | (u16)(x - ((x + w + 3) & ~3)); B_PATD[0] = p; B_PATD[1] = p; B_COUNT = (u32)h << 16 | w; B_CMD = 1UL << 16 | 1UL << 9; }
void blit_copy(u32 to, u32 from, u16 x, u16 y, u16 w, u16 h) { u32 st = 1UL << 16 | (u16)-w; blit_wait(); A1_BASE = to; A1_FLAGS = PIX16 | WID320; A1_CLIP = 0; A1_PIXEL = (u32)y << 16 | x; A1_FPIXEL = 0; A1_FSTEP = 0; A1_STEP = st;
  A2_BASE = from; A2_FLAGS = PIX16 | WID320; A2_PIXEL = (u32)y << 16 | x; A2_STEP = st; B_COUNT = (u32)h << 16 | w; B_CMD = 0x01800000UL | 1 | 1UL << 9 | 1UL << 10; }
/* ---- the serial memory: 64 words of 16 bits behind three addresses (a 93C46): F14800 a bit in, with its clock; F14000 bit 0 the bit out; F15000 begins ---- */
static void ee_delay(void) { volatile u8 i; for (i = 0; i < 8; i++) ; }
static void ee_bits(u16 v, u8 n) { while (n--) { R16(0xF14800) = v >> n & 1; ee_delay(); } }
static void ee_cs(void) { (void)R16(0xF15000); ee_delay(); }
void ee_read(u16 *to, u8 n) { u8 a, i; u16 v; for (a = 0; a < n; a++) { ee_cs(); ee_bits(0x180 | a, 9); for (v = 0, i = 0; i < 16; i++) { (void)R16(0xF14800); ee_delay(); v = v << 1 | (R16(0xF14000) & 1); } to[a] = v; } }
static void ee_busy(void) { u32 f = fields; ee_cs(); while (!(R16(0xF14000) & 1) && fields - f < 3) ; }
/* only the words that have changed */
void ee_write(const u16 *from, u8 n) { static u16 is[64]; u8 a; ee_read(is, n); ee_cs(); ee_bits(0x130, 9); for (a = 0; a < n; a++) if (is[a] != from[a]) { ee_cs(); ee_bits(0x140 | a, 9); ee_bits(from[a], 16); ee_busy(); } ee_cs(); ee_bits(0x100, 9); }
