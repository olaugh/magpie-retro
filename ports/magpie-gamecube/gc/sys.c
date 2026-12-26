/* The GameCube's chips but the drawing: memory, time, interrupts, disc, pads, the picture's timing. See hw.h */
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include "hw.h"
extern u8 _end[], _heapend[]; extern const u8 vector_irq[], vector_irq_end[], vector_bad[], vector_bad_end[];
/* ---- memory ---- */
static u32 heap_;
void *room(u32 n) { u32 a = heap_; n = (n + 31) & ~31u; if (n > (u32)_heapend - a) return 0; heap_ += n; return (void *)a; }
u32 room_left(void) { return (u32)_heapend - heap_; } u32 room_mark(void) { return heap_; } void room_back(u32 m) { heap_ = m; }
/* ---- time ---- */
u64 count64(void) { u32 h, l, k; do { __asm__ volatile("mftbu %0\n\tmftb %1\n\tmftbu %2" : "=r"(h), "=r"(l), "=r"(k)); } while (h != k); return (u64)h << 32 | l; }
u32 now_us(void) { return (u32)(count64() * 2 / 81); } u32 now_ms(void) { return (u32)(count64() / 40500); }
u32 irq_off(void) { u32 m; __asm__ volatile("mfmsr %0" : "=r"(m)); __asm__ volatile("mtmsr %0" : : "r"(m & ~0x8000u) : "memory"); return m; }
void irq_back(u32 m) { __asm__ volatile("mtmsr %0" : : "r"(m) : "memory"); }
void cache_out(const void *p, u32 n) { u32 a = (u32)p & ~31u, e = (u32)p + n; for (; a < e; a += 32) __asm__ volatile("dcbst 0,%0" : : "r"(a)); __asm__ volatile("sync"); }
void cache_drop(void *p, u32 n) { u32 a = (u32)p & ~31u, e = (u32)p + n; for (; a < e; a += 32) __asm__ volatile("dcbi 0,%0" : : "r"(a)); __asm__ volatile("sync"); }
static void flush_code(void *p, u32 n) { u32 a = (u32)p & ~31u, e = (u32)p + n; for (; a < e; a += 32) __asm__ volatile("dcbst 0,%0\n\tsync\n\ticbi 0,%0" : : "r"(a)); __asm__ volatile("sync\n\tisync"); }
/* ---- texts ---- */
void out(const char *f, ...) {
#ifdef TEXTS
  static char b[1200]; va_list a; int n; va_start(a, f); n = vsprintf(b, f, a); va_end(a); b[n] = '\n'; b[n + 1] = 0; cache_out(b, n + 2); R32(0x30F0) = PHYS(b);
#endif
}
/* the last words: the emulator gets them as text, a television a picture of one colour */
void crash(const char *why) { irq_off(); out("CRASH %s", why); if (vi_shown) { u32 i; for (i = 0; i < 640 * 480 / 2; i++) ((volatile u32 *)UNCACHED(vi_shown))[i] = 0x30703090; } for (;;) ; }
void bad_(u32 where, u32 pc, u32 lr, u32 dar) { static char b[100]; sprintf(b, "exception %lx at %lx, from %lx, address %lx", where & 0xFFFF00, pc, lr, dar); crash(b); }
/* ---- interrupts ---- */
volatile u32 fields; void (*volatile at_field)(void); static void pads(void);
void irq_(void) { u32 c = R32(0x3000) & R32(0x3004); if (c & 0x100) { static const u8 di[4] = {0x30, 0x34, 0x38, 0x3C}; u8 i, me = 0; for (i = 0; i < 4; i++) if (R16(0x2000 | di[i]) & 0x8000) { R16(0x2000 | di[i]) &= 0x7FFF; if (!i) me = 1; } if (me) { fields++; pads(); if (at_field) at_field(); } } }
/* ---- the disc drive: commands of three words, answers by DMA ---- */
#define DI(n) R32(0x6000 + (n) * 4)
static u8 drv_state; static u8 *dto; static u32 dat_, dleft, dnow, dtry; static RomFile files[24] ALIGN32;
static void drv_go(void) { dnow = dleft > 0x40000 ? 0x40000 : dleft; cache_drop(dto, dnow); DI(0) = 0x54; DI(1) = 0; DI(2) = 0xA8000000; DI(3) = dat_ >> 2; DI(4) = dnow; DI(5) = PHYS(dto); DI(6) = dnow; DI(7) = 3; }
void cd_begin(void *to, u32 at, u32 n) { dto = to; dat_ = at; dleft = (n + 31) & ~31u; dtry = 0; drv_state = 0; drv_go(); }
u8 cd_wait(void) { u32 s; if (drv_state) return drv_state; if (DI(7) & 1) return 0; s = DI(0); if ((s & 4) || DI(6)) { if (++dtry > 5) return drv_state = 2; drv_go(); return 0; } dto += dnow; dat_ += dnow; dleft -= dnow; if (!dleft) return drv_state = 1; drv_go(); return 0; }
u8 cd_read(void *to, u32 at, u32 n) { u8 k; u32 t = now_ms(); cd_begin(to, at, n); while (!(k = cd_wait())) if (now_ms() - t > 20000 + n / 500) return 0; return k == 1; }
u8 cd_start(void) { static u32 h[8] ALIGN32; if (!cd_read(h, 0x400, 32) || h[0] != 0x4D475049) return 0; return cd_read(files, h[1], sizeof files); }       /* "MGPI" and where the list is */
const RomFile *rom_file(const char *n) { u8 i; for (i = 0; i < 24 && files[i].name[0]; i++) if (!strcmp(files[i].name, n)) return &files[i]; return 0; }
/* ---- the pads: the serial chip asks them by itself, twice a field ---- */
#define SI(n) R32(0x6400 + (n) * 4)
volatile Pad pad_now; volatile u8 pad_there; static u16 ring[64]; static volatile u8 rin, rout; static s8 cen[4]; static u8 centred; static u8 quiet;
static s8 off_(u8 v, s8 c) { int x = (int)v - 128 - c; return x < -127 ? -127 : x > 127 ? 127 : x; }
#ifdef ROBOT
extern u16 robot_keys(void);
static void pads(void) { u16 k = robot_keys(); pad_there = 1; if (k != pad_now.keys) { pad_now.keys = k; if ((u8)(rin - rout) < 60) { ring[rin & 63] = k; rin++; } } }
static void pads_(void)
#else
static void pads(void)
#endif
{ u32 st = SI(14), a, b; u16 k; Pad p; u16 was = pad_now.keys; if (st & 0x08000000) { SI(14) = 0x0F000000; pad_there = 0; pad_now.keys = 0; centred = 0; if (++quiet > 30) quiet = 0; if (was) { ring[rin & 63] = 0; rin++; } return; } if (!(st & 0x20000000)) return;
  a = SI(1); b = SI(2); if (a & 0x80000000) return; pad_there = 1; k = a >> 16 & 0x1F7F; if (!centred) { centred = 1; cen[0] = (s8)((a >> 8 & 255) - 128); cen[1] = (s8)((a & 255) - 128); cen[2] = (s8)((b >> 24) - 128); cen[3] = (s8)((b >> 16 & 255) - 128); { u8 i; for (i = 0; i < 4; i++) if (cen[i] > 40 || cen[i] < -40) cen[i] = 0; } }     /* where the sticks rest when the pad is found, as Nintendo's manual tells players: hands off when it is switched on */
  p.x = off_(a >> 8, cen[0]); p.y = off_(a, cen[1]); p.cx = off_(b >> 24, cen[2]); p.cy = off_(b >> 16, cen[3]);
  /* over 45 a stick is a button, until it comes back under 30: no trembling at the edge */
#define WAY(v, bit, sign) if ((sign (v)) > (was & bit ? 30 : 45)) k |= bit;
  { u16 s = 0; int ax = p.x < 0 ? -p.x : p.x, ay = p.y < 0 ? -p.y : p.y; (void)s; if (ax >= ay) { WAY(p.x, B_LEFT, -) WAY(p.x, B_RIGHT, +) } else { WAY(p.y, B_DOWN, -) WAY(p.y, B_UP, +) } ax = p.cx < 0 ? -p.cx : p.cx; ay = p.cy < 0 ? -p.cy : p.cy; if (ax >= ay) { WAY(p.cx, B_CL, -) WAY(p.cx, B_CR, +) } else { WAY(p.cy, B_CD, -) WAY(p.cy, B_CU, +) } }
  { static u8 lr[2]; u8 i; for (i = 0; i < 2; i++) { u8 v = i ? b & 255 : b >> 8 & 255; if (v > (lr[i] ? 110 : 150)) { lr[i] = 1; k |= i ? B_R : B_L; } else lr[i] = 0; } }        /* L and R pressed most of the way do as well as to the click */
  pad_now.x = p.x; pad_now.y = p.y; pad_now.cx = p.cx; pad_now.cy = p.cy; if (k != was) { pad_now.keys = k; if ((u8)(rin - rout) < 60) { ring[rin & 63] = k; rin++; } } }
u8 pad_next(u16 *k) { if (rin == rout) return 0; *k = ring[rout & 63]; rout++; return 1; }
static void pad_start(void) { SI(0) = 0x00400300; SI(14) = 0x80000000; while (SI(14) & 0x80000000) ; SI(12) = 0x00F70280; SI(13) = 0x80000000; }        /* the whole state of a pad; from line 247 on, twice a field; the first pad only */
/* ---- the picture's timing: the values of libogc2's video.c for its modes 0 (NTSC), 4 (PAL), 8 (PAL-M), 2 (whole pictures of 480 lines) ---- */
u8 tv_type, tv_prog; void *volatile vi_shown; static void *volatile vi_next; static u8 prog_;
#define VI(n) R16(0x2000 + (n) * 2)
typedef struct { u8 equ; u16 acv, prbo, prbe, psbo, psbe; u8 bs1, bs2, bs3, bs4; u16 be1, be2, be3, be4, lines, hlw; u8 hsy, hcs, hce, hbe; u16 hbs; } Tim;
static const Tim tim[4] = {{6, 240, 0x18, 0x19, 3, 2, 12, 13, 12, 13, 0x208, 0x207, 0x208, 0x207, 0x20D, 0x1AD, 0x40, 0x47, 0x69, 0xA2, 0x175}, {5, 288, 0x21, 0x22, 1, 0, 13, 12, 11, 10, 0x26B, 0x26A, 0x269, 0x26C, 0x271, 0x1B0, 0x40, 0x4B, 0x6A, 0xAC, 0x17C}, {6, 240, 0x18, 0x19, 3, 2, 16, 15, 14, 13, 0x206, 0x205, 0x204, 0x207, 0x20D, 0x1AD, 0x40, 0x4E, 0x70, 0xA2, 0x175}, {12, 480, 0x30, 0x30, 6, 6, 24, 24, 24, 24, 0x40E, 0x40E, 0x40E, 0x40E, 0x41A, 0x1AD, 0x40, 0x47, 0x69, 0xA2, 0x175}};
static void vi_at(void *p) { u32 a = PHYS(p), b = prog_ ? a : a + 1280; VI(14) = 0x1000 | (a >> 21 & 0xFF); VI(15) = a >> 5; VI(18) = 0x1000 | (b >> 21 & 0xFF); VI(19) = b >> 5; }
static void vi_irq(void) { if (vi_next) { vi_at(vi_next); vi_shown = vi_next; vi_next = 0; } }
void vi_show(void *p) { vi_next = p; }
static const u16 taps[] = {0x1F0, 0x1DC, 0x1AE, 0x174, 0x129, 0xDB, 0x8E, 0x46, 0x0C, 0xE2, 0xCB, 0xC0, 0xC4, 0xCF, 0xDE, 0xEC, 0xFC, 8, 15, 19, 19, 15, 12, 8, 1};
void vi_start(void *p, u16 h, u8 prog) { const Tim *t = &tim[prog ? 3 : tv_type]; u16 acv, extra, i; u32 was = irq_off(), sp = prog ? 1 : 2; (void)i; prog_ = prog; VI(1) = 2; for (i = 0; i < 2000; i++) __asm__ volatile("nop"); VI(1) = 0;
  acv = prog ? h : h / 2; extra = t->acv - acv; VI(2) = t->hcs << 8 | t->hce; VI(3) = t->hlw; VI(4) = t->hbs << 1; VI(5) = t->hbe << 7 | t->hsy; VI(0) = acv << 4 | t->equ;
  VI(6) = t->psbo + extra; VI(7) = t->prbo + extra; VI(8) = t->psbe + extra; VI(9) = t->prbe + extra; { u16 f = extra & 1; (void)f; }
  VI(10) = t->be3 << 5 | t->bs3; VI(11) = t->be1 << 5 | t->bs1; VI(12) = t->be4 << 5 | t->bs4; VI(13) = t->be2 << 5 | t->bs2; VI(24) = 0x1000 | (t->lines / 2 + 1); VI(25) = t->hlw + 1; VI(26) = 0; VI(28) = 0; VI(30) = 0;
  VI(36) = 40 << 8 | 40 * sp; VI(37) = 0x100;   /* 640 dots a line; the lines of one half picture are two apart */
  VI(38) = taps[1] >> 6 | taps[2] << 4; VI(39) = taps[0] | taps[1] << 10; VI(40) = taps[4] >> 6 | taps[5] << 4; VI(41) = taps[3] | taps[4] << 10; VI(42) = taps[7] >> 6 | taps[8] << 4; VI(43) = taps[6] | taps[7] << 10; VI(44) = taps[11] | taps[12] << 8; VI(45) = taps[9] | taps[10] << 8; VI(46) = taps[15] | taps[16] << 8; VI(47) = taps[13] | taps[14] << 8; VI(48) = taps[19] | taps[20] << 8; VI(49) = taps[17] | taps[18] << 8; VI(50) = taps[23] | taps[24] << 8; VI(51) = taps[21] | taps[22] << 8;
  VI(54) = prog; VI(56) = 640; vi_at(p); vi_shown = p; vi_next = 0; VI(1) = (prog ? 0 : tv_type == 1 ? 1 : tv_type == 2 ? 2 : 0) << 8 | (prog ? 5 : 1); at_field = vi_irq; irq_back(was); }
/* ---- the start ---- */
void boot_(void) { u32 v; const u32 *tv = (const u32 *)0x800000CC; memcpy((void *)0x80000500, vector_irq, vector_irq_end - vector_irq); for (v = 0x100; v < 0x1800; v += 0x100) if (v != 0x500 && v != 0x900) { memcpy((void *)(0x80000000 + v), vector_bad, vector_bad_end - vector_bad); } *(u32 *)0x80000900 = 0x4C000064;       /* the decrementer: back at once */
  flush_code((void *)0x80000100, 0x1700); heap_ = ((u32)_end + 31) & ~31u; tv_type = *tv == 1 ? 1 : *tv == 2 ? 2 : 0; tv_prog = VI(55) & 1; if (tv_type == 1) tv_prog = 0;
  R32(0x3004) = 0x100; R32(0x3000) = 1; pad_start(); irq_back(irq_off() | 0x8000); main_(); for (;;) ; }
