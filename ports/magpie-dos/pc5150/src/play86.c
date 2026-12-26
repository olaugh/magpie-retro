/* play86 (its settings in PLAY.CFG, or on the host's command line): the 5150's engine plays games with itself, writes every play found to PLAYS.OUT and what each turn
   took to OUT.TXT, in clocks of 4.77 MHz: rack and leaves, search, endgame, laying the play with its cross checks. See play86.h, host/check.sh */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "sim.h"
#include "load86.h"
#include "play86.h"
#ifndef PREBYTES
#define PREBYTES 65520u
#endif
static Setup s; static FILE *out, *po;
#ifdef COUNTS
u32 followed[196608], fars[2];
#endif
#ifdef HOST
#ifdef FULL      /* the consoles' own leaves */
u8 *lvsmem; s16 leafv(u32 i) { return (s16)(lvsmem[i * 2] << 8 | lvsmem[i * 2 + 1]); }
static u8 load_full(const char *n) { FILE *f = fopen(n, "rb"); lvsmem = malloc(402750); return fread(lvsmem, 1, 402750, f) != 402750; }
#define tables_leaves(n, a) load_full(n)
#endif
static u32 now(void) { return 0; } static void sync(void) {} u16 v_ticks(void) { return 0; }
#else
#include <dos.h>
#include <io.h>
#include <conio.h>
static void sync(void) { fflush(out); _dos_close(dup(fileno(out))); }
/* the timer, 1193182 a second, and the BIOS's count on top of it */
static u32 now(void) { static u32 last; u16 lo; u32 hi, x; volatile u32 __far *bt = MK_FP(0x40, 0x6C); _disable(); outp(0x43, 0); lo = inp(0x40); lo |= inp(0x40) << 8; hi = *bt; _enable(); lo = -lo; x = hi << 16 | lo; if (x < last && last - x < 0x10000UL) x += 0x10000UL; return last = x; }
#include "clock86.h"
#endif
static void keep(void) { u8 i; static Play none; none.eq = -32768; none.len = 255; for (i = 0; i < s.want; i++) fwrite(i < ntop ? &top[i] : &none, sizeof(Play), 1, po); }
#ifdef LAY
#include "lay86.h"
#else
#define lay_all(f)
#endif
static void find(void) { wanted = (u8)s.want; blanks = rk[0] > 1 ? (u8)s.few : 0; generate(); blanks = 0; }
int main(int c, char **v) { u32 t[5], n = 0, over; u8 i, r; static const char *lex[3] = {"WORDS.1", "WORDS.2", 0};
#ifdef HOST
  s16 *p = (s16 *)&s; lex[0] = v[1]; lex[1] = 0; for (i = 0; i < 8; i++) p[i] = c > 5 + i ? (s16)atoi(v[5 + i]) : 0; po = fopen(v[3], "wb"); out = fopen(v[4], "w"); r = tables_words(lex, 0, 0); if (!r) r = tables_leaves(v[2], 0);
#else
  { FILE *f = fopen("PLAY.CFG", "r"); int x; for (i = 0; i < 9; i++) { if (fscanf(f, "%d", &x) != 1) x = 0; ((s16 *)&s)[i] = (s16)x; } fclose(f); } (void)c; (void)v; if (s.time < 2) po = fopen("PLAYS.OUT", "wb"); else po = fopen("NUL", "wb"); out = fopen("OUT.TXT", "w"); outp(0x43, 0x34); outp(0x40, 0); outp(0x40, 0); t[0] = now(); { u32 z = now(); over = z - t[0]; }
  if (!access("B:WORDS.1", 0)) lex[0] = "B:WORDS.1"; r = tables_words(lex, 0, PREBYTES); if (!r) r = tables_leaves("LEAVES.LV8", 0);
#endif
  if (r) { fprintf(out, "tables: error %d\nEND\n", r); return 1; }
#ifndef HOST
  { unsigned z; _dos_allocmem(0xFFFF, &z); fprintf(out, "loaded in %lu ms, %u KB of memory left\n", (now() - t[0]) / 1193, z >> 6); } sync();
#endif
  if (!s.want) s.want = 1; endrev = 0;
  for (; s.from < s.to; s.from++) { game_new(s.from + 1, 0); while (!G.over) { static Play q; u8 b, k; u32 e = 0; r = 0;
      if ((s.one && G.n % s.one == 0) || (s.two && G.n % s.two == 1)) { game_ready(); if (s.one && G.n % s.one == 0 && !rk[0] && vary(1)) { find(); keep(); } if (s.two && G.n % s.two == 1 && rk[0] < 2) { game_ready(); if (vary(2)) { find(); keep(); } } }
      
#ifndef HOST
      if (s.limit && G.nbag) { u32 a; u8 z; game_ready(); a = now(); limit_on(s.limit * 18); find(); z = limit_off(); a = now() - a; keep(); if (z) fprintf(out, "cut %d %d %d %lu\n", s.from, G.n, rk[0], a * 4); }      /* the same with a limit, only to see */
#endif
      t[0] = now(); game_ready(); b = rk[0]; k = nrack; t[1] = now(); find(); t[2] = now(); keep(); q = top[0]; lay_all(po);
      if (s.end && !inbag) { wanted = 1; endticks = s.limit * 18; t[3] = now(); endgame(0, (u8)s.end); e = now() - t[3]; q = top[0]; fwrite(&q, sizeof q, 1, po); q.eq = q.score * 8; r = endused; }
      t[3] = now(); i = G.n; game_commit(&q); t[4] = now(); n++;
      if (s.time) { fprintf(out, "%d %d %d %d %d %lu %lu %lu %lu %lu %d\n", s.from, i, b, k, G.t[i].bag, (u32)(t[1] - t[0]) * 4, (u32)(t[2] - t[1]) * 4, e * 4, (u32)(t[4] - t[3]) * 4, (u32)plays_seen, r); sync(); } } }
#ifdef COUNTS
  { FILE *f = fopen("counts.bin", "wb"); fwrite(followed, 4, 196608, f); fclose(f); fprintf(stderr, "children looked up %u, %.1f%% of them far\n", fars[0] + fars[1], 100. * fars[1] / (fars[0] + fars[1])); }
#endif
  fclose(po); fprintf(out, "%lu turns\nEND\n", (u32)n); fclose(out);
#ifndef HOST
  limit_end(); for (;;) ;
#endif
  return 0; }
u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { (void)q; return 0; } void nerf_finish(void) {}
