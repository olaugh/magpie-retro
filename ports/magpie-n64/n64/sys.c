/* The Nintendo 64's own chips: start, interrupts, clock, cartridge, save memory, pad, picture. See hw.h */
#include "hw.h"
#include "libc.h"
extern char __bss_end[], vector[], vector_end[];
u32 ram_size, ram_top; u8 tv_type; volatile u32 fields; static u32 at_; static volatile u64 base64_; static volatile u32 last32_;
#define SR(x) __asm__ volatile("mtc0 %0, $12\n\tnop\n\tnop\n\tnop" : : "r"(x))
static inline u32 off(void) { u32 s; __asm__ volatile("mfc0 %0, $12" : "=r"(s)); SR(s & ~1u); return s; }
#define ON(s) SR(s)
/* ---- caches ---- */
#define CACHE(op, p, n) { u32 a = (u32)(p) & ~15u, e = (u32)(p) + (n); for (; a < e; a += 16) __asm__ volatile("cache " #op ", 0(%0)" : : "r"(a)); }
void cache_out(const void *p, u32 n) { if (n >= 16384) { u32 a = 0x80000000u, e = a + 8192; for (; a < e; a += 16) __asm__ volatile("cache 0x01, 0(%0)" : : "r"(a)); return; } CACHE(0x19, p, n) }        /* all of it is only 8 KB */
void cache_drop(void *p, u32 n) { CACHE(0x11, p, n) }
static void cache_code(const void *p, u32 n) { u32 a = (u32)p & ~31u, e = (u32)p + n; for (; a < e; a += 32) __asm__ volatile("cache 0x10, 0(%0)" : : "r"(a)); }
/* ---- memory ---- */
void *room(u32 n) { u32 a = at_; n = (n + 63) & ~63u; if (n > ram_top - at_) { out("no room for %lu, %lu left", n, ram_top - at_); return 0; } at_ += n; return (void *)a; }
u32 room_left(void) { return ram_top - at_; } u32 room_mark(void) { return at_; } void room_back(u32 m) { at_ = m; }
/* ---- time ---- */
u64 count64(void) { u32 s = off(), c = count_(); u64 t; if (c < last32_) base64_ += (u64)1 << 32; last32_ = c; t = base64_ + c; ON(s); return t; }
u32 now_us(void) { return (u32)(count64() * 64 / 3000); } u32 now_ms(void) { return (u32)(count64() / 46875); }
/* ---- texts out: a debugger's window at 0x13FF0000; on a cartridge without one it writes into nothing ---- */
static u8 isv = 255;
static void io_wait(void) { while (REG(0xA4600010) & 3) ; }
static void io_write(u32 a, u32 v) { io_wait(); REG(a) = v; } static u32 io_read(u32 a) { io_wait(); return REG(a); }
void out(const char *f, ...) { static char b[520]; va_list a; int n, i; if (isv == 255) { io_write(0xB3FF0000, 0x49533634); isv = io_read(0xB3FF0000) == 0x49533634; } if (!isv) return; va_start(a, f); n = vsprintf(b, f, a); va_end(a); b[n++] = '\n'; b[n] = b[n + 1] = b[n + 2] = 0;
  for (i = 0; i < n; i += 4) io_write(0xB3FF0020 + i, (u32)(u8)b[i] << 24 | (u32)(u8)b[i + 1] << 16 | (u32)(u8)b[i + 2] << 8 | (u8)b[i + 3]); io_write(0xB3FF0014, n); io_wait(); }
void crash(const char *why) { out("CRASH %s", why); off(); for (;;) ; }
void crashed(u32 cause, u32 epc, u32 bad, u32 ra) { out("EXCEPTION %lu at %08lx, address %08lx, called from %08lx", cause >> 2 & 31, epc, bad, ra); { u32 f, v; __asm__ volatile("cfc1 %0, $31\n\tmfc1 %1, $f16" : "=r"(f), "=r"(v)); out("fpu %08lx f16 %08lx", f, v); } for (;;) ; }
/* ---- the cartridge ---- */
u8 pi_busy(void) { return (REG(0xA4600010) & 3) != 0; } void pi_wait(void) { while (pi_busy()) ; }
void pi_begin(void *to, u32 rom, u32 n) { cache_drop(to, n); pi_wait(); REG(0xA4600000) = PHYS(to); REG(0xA4600004) = 0x10000000 | rom; REG(0xA460000C) = n - 1; }
void pi_read(void *to, u32 rom, u32 n) { u8 *p = to; while (n) { u32 k = n > 0x100000 ? 0x100000 : n; pi_begin(p, rom, k); pi_wait(); p += k; rom += k; n -= k; } }
void sram_read(void *to, u32 at, u32 n) { cache_out(to, n); cache_drop(to, n); pi_wait(); REG(0xA4600000) = PHYS(to); REG(0xA4600004) = 0x08000000 + at; REG(0xA460000C) = n - 1; pi_wait(); }
void sram_write(const void *from, u32 at, u32 n) { cache_out(from, n); pi_wait(); REG(0xA4600000) = PHYS(from); REG(0xA4600004) = 0x08000000 + at; REG(0xA4600008) = n - 1; pi_wait(); }
#define FILES 0x00100000        /* tools/mkrom.py puts the list there */
static RomFile files[32] ALIGN16;
const RomFile *rom_file(const char *name) { int i; if (!files[0].name[0]) pi_read(files, FILES, sizeof files); for (i = 0; i < 32 && files[i].name[0]; i++) if (!strcmp(files[i].name, name)) return &files[i]; return 0; }
/* ---- the pad ---- */
static u8 si_out[64] ALIGN16, si_in[64] ALIGN16; static volatile u8 si_step; volatile Pad pad_now; volatile u8 pad_there; static u16 ring[64]; static volatile u8 rin, rout;
#ifdef ROBOT
extern u16 robot_keys(void);
#endif
#define FAR_ 42                 /* the stick counts as a button from here on, and until it is back behind NEAR_. A worn stick reaches some 60, a new one 80 */
#define NEAR_ 28
static void pad_in(const u8 *r) { static u16 was; u16 k; s8 x, y; u8 ok = !(r[2] & 0xC0); pad_there = ok; if (!ok) { k = 0; x = y = 0; } else { k = (u16)r[4] << 8 | r[5]; x = (s8)r[6]; y = (s8)r[7]; k &= 0xFF3F; }
  { static u16 st; u16 s = 0; int a = x < 0 ? -x : x, b = y < 0 ? -y : y; u16 h = x < 0 ? B_LEFT : B_RIGHT, v = y < 0 ? B_DOWN : B_UP; if (a > (st & h ? NEAR_ : FAR_) && a >= b) s |= h; if (b > (st & v ? NEAR_ : FAR_) && b > a) s |= v; st = s; k |= s; }        /* one way at a time: the arrow goes from square to square */
#ifdef ROBOT
  k = robot_keys();
#endif
  pad_now.keys = k; pad_now.x = x; pad_now.y = y; if (k != was) { u8 n = (rin + 1) & 63; if (n != rout) { ring[rin] = k; rin = n; was = k; } } }
u8 pad_next(u16 *k) { if (rout == rin) return 0; *k = ring[rout]; rout = (rout + 1) & 63; return 1; }
static void si_go(void) { static const u8 ask[8] = {0xFF, 1, 4, 1, 0xFF, 0xFF, 0xFF, 0xFF}; if (REG(0xA4800018) & 3) return; memset(si_out, 0, 64); memcpy(si_out, ask, 8); si_out[8] = 0xFE; si_out[63] = 1; cache_out(si_out, 64); si_step = 1; REG(0xA4800000) = PHYS(si_out); REG(0xA4800010) = 0x1FC007C0; }
static void si_done(void) { REG(0xA4800018) = 0; if (si_step == 1) { si_step = 2; cache_drop(si_in, 64); REG(0xA4800000) = PHYS(si_in); REG(0xA4800004) = 0x1FC007C0; } else if (si_step == 2) { si_step = 0; pad_in(si_in); } }
/* ---- the picture ---- */
void *volatile vi_shown; static void *volatile vi_next; static u16 vw, vh; static u8 vsteady, von;
/* NTSC, PAL and PAL-M as in libdragon's vi.c: total, leap, lines, burst, burst's lines, left edge, first line */
static const u32 tv[3][6] = {{0x00150C69, 0x0C6F0C6E, 625, 0x0404233A, 0x0009026B, 0}, {0x00000C15, 0x0C150C15, 525, 0x03E52239, 0x000E0204, 0}, {0x00000C12, 0x0C190C19, 525, 0x04651E39, 0x000E0204, 0}}; static const u16 tvx[3] = {128, 108, 108}, tvy[3] = {45 + 48, 35, 35};
static void vi_origin(void) { u32 o = PHYS(vi_shown), s = 1024; if (vsteady) s = 2048 | 512 << 16; else { s = 2048; if (!(REG(0xA4400010) & 1)) o += vw * 2; } REG(0xA4400004) = o; REG(0xA4400034) = s; }       /* a field is every second line: in the one that lies lower the picture begins a line later. Steady: 240 lines, each the mean of two */
void vi_start(void *p, u16 w, u16 h, u8 steady) { const u32 *t = tv[tv_type > 2 ? 1 : tv_type]; u16 x = tvx[tv_type > 2 ? 1 : tv_type] + (640 - w) / 2, y = tvy[tv_type > 2 ? 1 : tv_type] + (480 - h) / 2; vi_shown = vi_next = p; vw = w; vh = h; vsteady = steady;
  REG(0xA4400008) = w; REG(0xA440000C) = 2; REG(0xA4400014) = t[3]; REG(0xA4400018) = steady ? t[2] : t[2] - 1; REG(0xA440001C) = t[0]; REG(0xA4400020) = t[1]; REG(0xA4400024) = (u32)x << 16 | (x + w); REG(0xA4400028) = (u32)y << 16 | (y + h); REG(0xA440002C) = t[4]; REG(0xA4400030) = 1024; vi_origin();
  REG(0xA4400000) = 0x3000 | 0x0200 | 2 | (steady ? 0 : 0x40); von = 1; }       /* 16 bits a dot, "resample": what libdragon calls safe at this width */
void vi_show(void *p) { vi_next = p; }
/* ---- the drawing chip ---- */
volatile u8 rdp_busy;
void rdp_run(const void *from, const void *to) { rdp_wait(); cache_out(from, (u32)to - (u32)from); rdp_busy = 1; REG(0xA410000C) = 0x15; while (REG(0xA410000C) & 0x600) ; REG(0xA4100000) = PHYS(from); REG(0xA4100004) = PHYS(to); }
void rdp_wait(void) { u32 t = count_(); while (rdp_busy) if (count_() - t > 46875000u * 2) { out("the drawing chip hangs: status %08lx", REG(0xA410000C)); rdp_busy = 0; } }
/* ---- interrupts ---- */
void interrupt(u32 cause) { u32 m = REG(0xA4300008) & REG(0xA430000C); u32 c = count_(); (void)cause; if (c < last32_) base64_ += (u64)1 << 32; last32_ = c;
  if (m & 8) { REG(0xA4400010) = 0; vi_shown = vi_next; vi_origin(); fields++; si_go(); }
  if (m & 2) si_done(); if (m & 32) { REG(0xA4300000) = 0x800; rdp_busy = 0; } if (m & 16) REG(0xA4600010) = 2; if (m & 4) REG(0xA450000C) = 0; if (m & 1) REG(0xA4040010) = 8; }
void boot(u32 size, u32 entropy, u32 type) { static const u16 v[4] = {0, 0x80, 0x100, 0x180}; int i; ram_size = size; tv_type = (u8)type; ram_top = 0x80000000u + size - 0x10000; at_ = ((u32)__bss_end + 63) & ~63u;     /* 64 KB of stack */
  for (i = 0; i < 4; i++) memcpy((void *)(0x80000000u + v[i]), vector, vector_end - vector); cache_out((void *)0x80000000, 0x200); cache_code((void *)0x80000000, 0x200); (void)entropy;
  REG(0xA4600024) = 5; REG(0xA4600028) = 0xC; REG(0xA460002C) = 0xD; REG(0xA4600030) = 2;       /* the save memory's timing */
  REG(0xA4600010) = 2; REG(0xA4800018) = 0; REG(0xA430000C) = 0x999;       /* pad, picture, drawing chip */
  SR(0x34000401); main_(); for (;;) ; }
