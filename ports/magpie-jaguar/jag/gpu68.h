/* The search on the fast processors: gpu/search.gas finds the starts and walks, this hands it a search and takes its plays. Included by engine/search68.h, whose lists and order it shares.
   While it runs the 68000 stands still (STOP), so that the bus is the other's; it wakes for a play that is enough, and for the picture's interrupt */
#include <string.h>
#include "search_gpu.h"
#include "search_dsp.h"
/* the graphics processor's numbers; the signal processor's program is the same, with its data at the same distances from another place */
static const struct { u32 code, data, ctrl; const u32 *prog; u16 size; } PROC[2] = {{0xF03000, 0xF03000, 0xF02100, GPUSEARCH, 0x8E0}, {0xF1B000, 0xF1B800, 0xF1A100, DSPSEARCH, 0x10E0}};
static u32 pb;                  /* where the one at work has its data */
#define GV(o) (*(volatile u32 *)(pb + 0x8E0 + (o)))
#define GSQ (pb + 0xA80)
#define GLT ((volatile u32 *)(pb + 0xB80))
#define GSTK (pb + 0x9A0)
#ifdef BENCH
u8 fast68;
#else
u8 fast68 = 1;
#endif
u8 proc_there; u32 gpu_calls;       /* fast68: 0 the 68000 walks, 1 the graphics processor, 2 the signal processor */
typedef struct { u32 *sets; Pre *rest; u32 *last; Start *start; u8 *bucket; St *st; } Room;
void start_over(const Start *z);
static void gpu_play(Sq *line0) { u32 f, e = GV(80), o, at = GV(72); Sq *b = line0; u8 k = GV(88);
  if (!b) { const Start *z = (const Start *)GV(96); u8 n = (z->sq >> 4) + (z->d ? 15 : 0); if (!sqdone68[n]) squares_of(n); b = sqr68[n]; GEN.z = z; GEN.from = b + (z->sq & 15); } else GEN.from = b;
  GEN.cur = (const Pre *)GV(92); GEN.laid = GV(100);
  for (f = GSTK; f < e; f += 32) { o = *(volatile u32 *)(f + 28) >> 24 & 31; if (*(volatile u32 *)f & 1) o |= BLANK; b[(*(volatile u32 *)(f + 24) - GSQ) >> 4].laid = o; }
  if (!(k & 2)) b[(at - GSQ) >> 4].laid = (GV(84) >> 24 & 31) | (k & 1 ? BLANK : 0);
  o = GV(108); GEN.lim = b + ((o - GSQ) >> 4); gpu_calls++;
  record68(b + ((at - GSQ) >> 4), st68 + (full ^ (u8)GV(76)), (s32)GV(68));
  GV(4) = (u32)(s32)GEN.thresh; GV(108) = GEN.lim ? GSQ + ((u32)(GEN.lim - b) << 4) : 0; }
/* a search given to processor w: cmd 1 a board with tiles, 2 the first play, on the squares line0 */
static void fast_start(u8 w, u32 cmd, Sq *line0, const Room *m) { u8 i; u16 n; volatile u32 *to; const u32 *p; volatile u32 *c = (volatile u32 *)PROC[w].ctrl; pb = PROC[w].data;
  if (!(proc_there >> w & 1)) { c[5] = 0; c[0] = 0; for (to = (volatile u32 *)PROC[w].code, p = PROC[w].prog, n = PROC[w].size / 4; n--; ) *to++ = *p++; proc_there |= 1 << w; }
  m->sets[0] = ALL_LETTERS >> 1; m->sets[1] = ~(u32)0; m->rest[0] = side68.rest[0]; *(u32 *)m->rest[0].t = 0; *(u32 *)(m->rest[0].t + 4) = 0;
  for (i = 0; i < 27; i++) GLT[i] = (u32)points[i] << 27 | (u32)(u16)pt68[0][i] << 16 | GEN.slot[i];
  if (cmd == 1) { to = (volatile u32 *)GSTK; for (i = 0; i < 9; i++) { *to++ = *(u32 *)high[i].m; *to++ = high[i].p; if (!high[i].p) break; } to = (volatile u32 *)(GSTK + 72); for (i = 0; i < 8; i++) *to++ = dsum[i]; for (i = 0; i < 8; i++) *to++ = (u32)(s32)keepval[i]; GV(0) = (u32)(PROC[w].prog + (PROC[w].data - PROC[w].code + 0xC00) / 4); GV(60) = nrack; }
  else { to = (volatile u32 *)GSQ; for (i = 0; i < 16; i++) { *to++ = GEN.mask >> 1; *to++ = 0; *to++ = 1; *to++ = ~(u32)0; } GV(0) = 0; }
  GV(104) = cmd; GV(4) = (u32)(s32)GEN.thresh; GV(8) = GEN.mask; GV(12) = full; GV(16) = (u32)m->sets; GV(20) = (u32)m->rest; GV(24) = (u32)m->last; GV(28) = (u32)m->st; GV(32) = (u32)(m->bucket + 252); GV(36) = (u32)m->start;
  GV(40) = (u32)let; GV(44) = (u32)csc; GV(48) = (u32)crs; GV(52) = (u32)bon; GV(56) = line0 ? GSQ + ((u32)(GEN.lim - line0) << 4) : 0; GV(64) = 0; c[4] = PROC[w].code; c[5] = 1; }
static void gpu_run(u32 cmd, Sq *line0) { u32 m; Side *z = &side68; Room own; own.sets = z->sets; own.rest = z->rest; own.last = GEN.lastq; own.start = start; own.bucket = bucket68; own.st = st68; fast_start(fast68 - 1, cmd, line0, &own);
  for (;;) { __asm__ volatile("move.w #0x2700, %%sr" : : : "memory"); m = GV(64); if (!m) { __asm__ volatile("stop #0x2000" : : : "memory"); TICK; if (simcut) GV(104) = 3; continue; } __asm__ volatile("move.w #0x2000, %%sr" : : : "memory");
    if (m == 2) return; if (m == 3) { z->sets[0] = ALL_LETTERS; start_over((const Start *)GV(96)); z->sets[0] = ALL_LETTERS >> 1; GV(4) = (u32)(s32)GEN.thresh; } else gpu_play(line0); GV(64) = 0; } }
#ifdef BENCH
/* the last search once more, with the best equity it found to beat, so that nothing is found: by either processor (which 1, 2) or by both at the same time (3), each with its own lists. Returns half lines */
u32 halves(void); void gpu_same(u8 which, u32 room, u32 *t) { static Start s2[MAXSTART + 1]; static u8 b2[256] __attribute__((aligned(8))); static St y2[128] __attribute__((aligned(8))); u8 w, left = which; u32 t0 = halves(); u16 n = 8000; Room r; if (!onboard) return; GEN.thresh = top[0].eq;
  for (w = 0; w < 2; w++) if (which >> w & 1) { if (w) { r.sets = (u32 *)room; r.rest = (Pre *)(r.sets + n); r.last = r.sets + n - 3; r.start = s2; r.bucket = b2; r.st = y2; memcpy(y2, st68, sizeof st68); } else { r.sets = side68.sets; r.rest = side68.rest; r.last = GEN.lastq; r.start = start; r.bucket = bucket68; r.st = st68; } fast_start(w, 1, 0, &r); }
  while (left) { __asm__ volatile("move.w #0x2700, %%sr" : : : "memory"); for (w = 0; w < 2; w++) if (left >> w & 1) { pb = PROC[w].data; if (GV(64)) { left &= ~(1 << w); t[w] = halves() - t0; } } if (left) __asm__ volatile("stop #0x2000" : : : "memory"); __asm__ volatile("move.w #0x2000, %%sr" : : : "memory"); } t[2] = halves() - t0; }
#endif
