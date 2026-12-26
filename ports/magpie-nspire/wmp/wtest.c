/* Best plays of many positions, found with the word graph and with the compact word map: must be worth the same. On the Mac, and on the emulated ARM926 (GUEST), where it
   also prints cycles. Positions: 225 + 27 + 27 + 1 bytes each: board by rows (bit 7 a blank), rack, the other rack, tiles in the bag */
#ifdef GUEST
#include "nspsys.h"
typedef unsigned long long U;
static U now(void) { return sys_cycles(); }
void *memcpy(void *, const void *, unsigned long);
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#endif
#ifdef COUNTS
static unsigned long long cwc[2], nodes;
#define CW_COUNT(i, k) (cwc[i] += (k))
#endif
#include "engine.c"
#include "wgen.c"
u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { return 0; } void nerf_finish(void) {}
u8 *lexmem; u8 *lvsmem;
static void setpos(const u8 *p) { int i, d; board_clear(); for (i = 0; i < 225; i++) if (p[i]) { u8 q = (i / 15) << 4 | i % 15; let[0][q] = p[i]; let[1][SWAP(q)] = p[i]; onboard++; } for (d = 0; d < 2; d++) for (i = 0; i < 240; i++) cross(d, i); inbag = p[279]; for (i = 0; i < 27; i++) orack[i] = p[252 + i]; }
#ifndef ONLY
#define ONLY 7       /* 1 the graph, 2 the graph with the map's bounds, 4 the map: for the emulator's own counts of one of them */
#endif
#ifdef GUEST
static void num(U x) { char b[24]; int i = 24; do { b[--i] = '0' + (unsigned)(x % 10); x /= 10; } while (x); sys_write(b + i, 24 - i); }
static void say(const char *s, U x) { sys_puts(s); num(x); }
static u8 *load(const char *n, int *z) { u8 *p = sys_heap; int s = sys_file_size(n); if (s < 0) { sys_puts("no file "); sys_puts(n); sys_exit(2); } sys_file_read(n, p, s, 0); sys_heap += (s + 63) & ~31; sys_heap = (u8 *)(((unsigned)sys_heap + 31) & ~31u); *z = s; return p; }
int main(void) { int z, n, i, bad = 0; u8 *p; U tr = 0, tg = 0, tw = 0, t0, t1, t2, t3, sl = 0, dn = 0, tr1 = 0, tb = 0, t4; sys_heap = (u8 *)(((unsigned)sys_heap + 31) & ~31u); lexmem = load("lex", &z); for (i = 0; i < z; i += 2) { u8 t = lexmem[i]; lexmem[i] = lexmem[i + 1]; lexmem[i + 1] = t; } lvsmem = load("lvs", &z); for (i = 0; i < z; i += 2) { u8 t = lvsmem[i]; lvsmem[i] = lvsmem[i + 1]; lvsmem[i + 1] = t; }
  cw_open(load("cwm", &z)); p = load("pos", &z); n = z / 280;
  for (i = 0; i < n; i++, p += 280) { s16 e; setpos(p); t0 = now(); rack_set(p + 225); t1 = now(); if (ONLY & 1) generate(); t2 = now(); tg += t2 - t1; e = top[0].eq; t2 = now(); if (ONLY & 2) generate_b(); t4 = now(); if (ONLY == 7 && e != top[0].eq) { bad++; say("bounds differ at ", i); sys_puts("\n"); } tb += t4 - t2; t2 = t4; if (ONLY & 4) generate_w(); t3 = now(); if (ONLY == 7 && e != top[0].eq) { bad++; say("differs at ", i); sys_puts("\n"); } tr += t1 - t0; tw += t3 - t2; sl += wslots; dn += wdone; tr1 += wtried; }
  say("positions ", n); say(" wrong ", bad); say("; cycles a position: rack and leaves ", tr / n); say(", graph ", tg / n); say(", graph with the map's bounds ", tb / n); say(", map ", tw / n); say("; slots ", sl / n); say(" searched ", dn / n); say(" words ", tr1 / n); sys_puts("\n"); return bad != 0; }
#else
static u8 *load(const char *n, long *z) { FILE *f = fopen(n, "rb"); u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); *z = ftell(f); rewind(f); b = aligned_alloc(32, (*z + 63) & ~31); fread(b, 1, *z, f); fclose(f); return b; }
int main(int c, char **v) { long z, i, n, bad = 0; double sl = 0, dn = 0, wt = 0, wf = 0, st = 0, sb = 0; u8 *p; lexmem = load(v[1], &z); lvsmem = load(v[2], &z); if (!cw_open(load(v[3], &z))) return 1; p = load(v[4], &z); n = z / 280;
  for (i = 0; i < n; i++, p += 280) { Play g; setpos(p); rack_set(p + 225); generate(); g = top[0]; st += steps; generate_b(); sb += steps; if (g.eq != top[0].eq) { bad++; printf("bounds: %ld differs\n", i); } generate_w(); sl += wslots; dn += wdone; wt += wtried; wf += wfit; if (g.eq != top[0].eq) { if (bad++ < 5) printf("%ld: graph %d (%d points, dir %d sq %02x n %d len %d) map %d (%d points, dir %d sq %02x n %d len %d)\n", i, g.eq, g.score, g.dir, g.sq, g.n, g.len, top[0].eq, top[0].score, top[0].dir, top[0].sq, top[0].n, top[0].len); } }
  printf("%s: %ld positions, %ld differ; nodes read by the graph %.0f, with the map's bounds %.0f; slots %.1f searched %.1f words %.1f fit %.1f", v[4], n, bad, st / n, sb / n, sl / n, dn / n, wt / n, wf / n);
#ifdef COUNTS
  printf("; lines read: words %.1f blanks %.1f", (double)cwc[0] / n, (double)cwc[1] / n);
#endif
  printf("\n"); return bad != 0; }
#endif
