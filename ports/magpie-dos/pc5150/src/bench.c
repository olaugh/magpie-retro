/* Times the engine on the 5150: replays the turns in TURNS.DAT and writes for each what setting up the rack and searching took, in 8088 clocks (4 a tick
   of the interval timer), and whether the value found is the host's. Words: W0.DAT on B:, W1.DAT on A: (host/mkwords.py) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <io.h>
#include <fcntl.h>
#include <conio.h>
#include "game.h"
#ifndef PREBYTES
#define PREBYTES 65520u
#endif
#include "platform.h"
extern u16 lseg;
typedef struct { u32 node, set; u16 from; u8 mask, t; } Pre;
u8 __far *LP[3]; u16 PS[3]; u8 regions; Pre __far *pre; u16 preseg;
#ifdef LEAF8
signed char __far *lvt;
#else
s16 __far *lvt;
#endif
u16 LS[3]; static FILE *out;
#ifndef TWO
#define TWO 12 /* letters tried when there are two blanks */
#endif
static void sync(void) { fflush(out); _dos_close(dup(fileno(out))); }
static u16 seg(u32 bytes) { unsigned s; if (_dos_allocmem((unsigned)((bytes + 15) >> 4), &s)) { fprintf(out, "no memory for %lu, %u KB left\nEND\n", bytes, s >> 6); exit(1); } return s; }
static void load(int h, u16 s, u32 n) { unsigned k; while (n) { unsigned w = n > 16384 ? 16384 : (unsigned)n; if (_dos_read(h, MK_FP(s, 0), w, &k) || k != w) { fprintf(out, "read\nEND\n"); exit(1); } n -= w; s += w >> 4; } }
/* the timer, free running at 1193182 a second, and the BIOS tick on top of it */
static u32 now(void) { static u32 last; u16 lo; u32 hi, x; volatile u32 __far *bt = MK_FP(0x40, 0x6C); _disable(); outp(0x43, 0); lo = inp(0x40); lo |= inp(0x40) << 8; hi = *bt; _enable(); lo = -lo; x = hi << 16 | lo; if (x < last && last - x < 0x10000UL) x += 0x10000UL; return last = x; }
static void prof(void);
#ifdef PHASES
u32 ph[6]; u32 phnow(void) { return now(); }
#endif
#ifdef PACKED
u16 CS[3], dirseg, midseg, topseg, npop, popo[256], dirb[3]; u8 popr[256]; static int hw; static u8 part;
/* the words' file is cut in two: B:W0.DAT, then A:W1.DAT */
static void rdf(void __far *p, unsigned n) { unsigned k; while (n) { if (hw < 0 && _dos_open(part++ ? "A:W1.DAT" : "B:W0.DAT", O_RDONLY, &hw)) { fprintf(out, "words\nEND\n"); exit(1); } if (_dos_read(hw, p, n, &k)) k = 0; n -= k; p = (u8 __far *)p + k; if (n) { _dos_close(hw); hw = -1; if (part > 1) { fprintf(out, "short\nEND\n"); exit(1); } } } }
static void rd(void *p, unsigned n) { rdf(p, n); }
static void big(u16 s, u32 n) { while (n) { unsigned w = n > 16384 ? 16384 : (unsigned)n; rdf(MK_FP(s, 0), w); n -= w; s += w >> 4; } }
#endif
int main(void) { int h, n = 0, bad = 0; long g = 0; u16 r; u32 t0, t1, t2, a = 0, b = 0, over; unsigned k; Play q, w; u8 hd[4];
  out = fopen("OUT.TXT", "w"); outp(0x43, 0x34); outp(0x40, 0); outp(0x40, 0); t0 = now();
#ifdef PACKED
  { u32 m, nf; unsigned s; u8 x[4]; hw = -1; rd(x, 4); m = *(u32 *)x; rd(x, 4); nf = *(u32 *)x; rd(&npop, 2); rd(x, 4); rd(x, 2); if (*(u16 *)x != 1) return 1; for (r = 0; r < npop; r++) { rd(x, 4); popo[r] = *(u16 *)x; popr[r] = x[2] << 1; }
    s = seg(m); big(s, m); for (r = 0; r < 3; r++) { LS[r] = s + (r << 12); LP[r] = MK_FP(LS[r], 0); dirb[r] = r << 12; } s = seg(m); big(s, m); for (r = 0; r < 3; r++) CS[r] = s + (r << 12); dirseg = seg((m + 31) / 32 * 2); big(dirseg, (m + 31) / 32 * 2); midseg = seg(nf); big(midseg, nf); topseg = seg((nf + 3) / 4); big(topseg, (nf + 3) / 4); _dos_close(hw); regions = 3; }
#else
  for (r = 0; r < 2; r++) { u32 z; if (_dos_open(r ? "A:W1.DAT" : "B:W0.DAT", O_RDONLY, &h)) { fprintf(out, "words\nEND\n"); return 1; } _dos_read(h, hd, 2, &k); z = hd[0] | (u16)hd[1] << 8; if (!z) z = 65536; k = seg(z); LS[r] = k; LP[r] = MK_FP(k, 0); load(h, k, z); PS[r] = seg(z * 2); load(h, PS[r], z * 2); _dos_close(h); } regions = 2;
#endif
  
#ifdef LEAF8
  lvt = MK_FP(seg(31464), 0);
#else
  lvt = MK_FP(seg(62928), 0);
#endif
#ifdef ASM86
  lseg = FP_SEG(lvt);
#endif
  _dos_open("L4.DAT", O_RDONLY, &h);
#ifdef LEAF8
  load(h, FP_SEG(lvt), 31464);
#else
  load(h, FP_SEG(lvt), 62928);
#endif
  _dos_close(h); preseg = seg(PREBYTES); pre = MK_FP(preseg, 0);
  { unsigned s; _dos_allocmem(0xFFFF, &s); fprintf(out, "loaded in %lu ms, %u KB of memory left\n", (now() - t0) / 1193, s >> 6); } sync(); t0 = now(); t1 = now(); over = t1 - t0;
  _dos_open("TURNS.DAT", O_RDONLY, &h); for (;;) { int gm; if (_dos_read(h, &gm, 2, &k) || k != 2 || gm < 0) break; game_new(gm + 1, 0); while (!G.over) { _dos_read(h, &q, sizeof q, &k); _dos_read(h, &w, sizeof w, &k); if (q.len & 0x80) { q.len &= 0x7F; game_ready(); game_commit(&q); continue; }
      t0 = now(); game_ready(); t1 = now(); wanted = 1; blanks = rk[0] > 1 ? TWO : 0; generate(); blanks = 0; t2 = now(); a = t1 - t0 - over; b = t2 - t1 - over; n++; k = top[0].eq != w.eq; bad += k; fprintf(out, "%d %d %d %lu %lu %lu%s\n", gm, G.n, rk[0], a * 4, b * 4, plays_seen, k ? " WRONG" : ""); if (k) fprintf(out, " got %d want %d\n", top[0].eq, w.eq);
#ifdef PHASES
      fprintf(out, "  bounds %lu levels %lu words %lu\n", ph[0] * 4, ph[1] * 4, ph[3] * 4); memset(ph, 0, sizeof ph);
#endif
      sync(); game_commit(&q); } }
  fprintf(out, "%d turns, %d wrong\n", n, bad); prof(); fprintf(out, "END\n"); fclose(out); for (;;) ; }
#ifdef MICRO
void __cdecl __far mnop(void); void __cdecl __far mmul(void); void __cdecl __far mread(void); void __cdecl __far mstos(void); void __cdecl __far mgad(void); void __cdecl __far on86(u16 c, u16 a, u16 r2, u16 left);
extern u8 tmask[256], lim; extern struct { u8 k[18]; } ln;
static u32 best(void (__cdecl __far *f)(void)) { u32 t, a, b = 0xFFFFFFFFUL, o = b; u8 i; for (i = 0; i < 5; i++) { t = now(); a = now() - t; if (a < o) o = a; t = now(); if (f) f(); else on86(0, 1, 0, 0x7F); a = now() - t; if (a < b) b = a; } return (b - o) * 4; }
static void prof(void) { u8 i; fprintf(out, "clocks: 1000 nop %lu, 100 mul cx (5555h) %lu, 500 mov ax,[si] %lu, rep stosw 4096 %lu\n", best(mnop), best(mmul), best(mread), best(mstos));
  _fmemset(MK_FP(LS[0], 0), 1 << 3, 8200); tmask[8] = 0; tmask[0] = tmask[1] = 0; fprintf(out, "4000 gaddag arcs skipped %lu\n", best(mgad)); *(u8 __far *)MK_FP(LS[0], 4000) = 1 << 3 | 4; tmask[12] = 0x80; ln.k[0] = 0; lim = 14; fprintf(out, "4000 dawg arcs skipped %lu\n", best(0)); (void)i; }
#else
static void prof(void) {}
#endif
void nerf_start(void) {} s16 nerf_place(const Play *q) { q = q; return 0; } void nerf_finish(void) {} u8 nerf; u16 nseed; u8 ownat; volatile u8 endrev; s16 endgame(Play *p, u8 n) { p = p; n = n; return 0; }
