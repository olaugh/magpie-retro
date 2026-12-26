/* genpos LEX LVS WK FROM TO OUT: positions for the timings, from whole games the frozen engine plays with itself. On stdout, how often a rack holds 0, 1, 2 blanks in each phase
   OUT: 'N' a new game; 'M' a play to put on the board (22 bytes, big endian); 'P' phase kind bag, 7 tiles of the rack, 7 of the other's (255: none), equity of the best play (s16)
   kind 0: the game's own rack; 1, 2: drawn from the unseen tiles with one blank, or two. COUNT=1: only the frequencies */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
static u8 *rdf(const char *n) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); return b; }
u8 *lexmem, *lvsmem, *wkmem; static u32 rs = 7; static u32 rn(u32 n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }
static FILE *f; static void w2(int v) { fputc(v >> 8 & 255, f); fputc(v & 255, f); }
static void rack7(const u8 *r) { int i, j, n = 0; for (i = 0; i < 27; i++) for (j = r[i]; j; j--) { fputc(i, f); n++; } while (n++ < 7) fputc(255, f); }
static int phase(void) { return !onboard ? 0 : !inbag ? 4 : inbag > 60 ? 1 : inbag > 25 ? 2 : 3; }
static void pos(int kind) { wanted = 1; generate(); fputc('P', f); fputc(phase(), f); fputc(kind, f); fputc(inbag, f); rack7(rk); rack7(orack); w2(top[0].eq); }
#ifdef SMALL      /* the small table of leaves (magpie-68k/engine), for which engine.c is changed: SMALL its file */
s16 *leaves; static void small(const char *n) { u8 *b = rdf(n); int i; leaves = malloc(62948); for (i = 0; i < 31474; i++) leaves[i] = b[2 * i] << 8 | b[2 * i + 1]; leaves += 10; }
#else
#define small(n)
#endif
int main(int c, char **v) { static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; int g, i, j, few = getenv("COUNT") != 0; static long fr[5][3]; lexmem = rdf(v[1]); lvsmem = rdf(v[2]); wkmem = rdf(v[3]); small(getenv("LV4")); f = fopen(v[6], "wb");
  for (g = atoi(v[4]); g < atoi(v[5]); g++) { static Play p; game_new(g + 1, 0); fputc('N', f); while (!G.over) { game_ready(); fr[phase()][rk[0]]++; pos(0); p = top[0];
      if (!few && inbag) for (j = 1; j < 3; j++) if (!((G.n + j) % (j + 1))) { u8 un[27], r[27]; int t, k = 0; for (i = 0; i < 27; i++) un[i] = dist[i]; for (i = 0; i < 240; i++) if ((t = let[0][i]) != 0) un[t & BLANK ? 0 : t]--; if (un[0] < j) continue; /* no more blanks than there are */ memset(r, 0, 27); r[0] = j; for (i = 1; i < 27; i++) k += un[i];
          for (i = j; i < 7; i++) { t = rn(k--); { int z = 1; while (t >= un[z]) t -= un[z++]; un[z]--; r[z]++; } } rack_set(r); pos(j); }
      game_ready(); if (p.dir <= DOWN) { fputc('M', f); w2(p.eq); w2(p.score); fputc(p.sq, f); fputc(p.dir, f); fputc(p.len, f); fputc(p.n, f); fwrite(p.t, 1, 16, f); } game_commit(&p); } }
  fputc(0, f); fclose(f); for (i = 0; i < 5; i++) printf("%d %ld %ld %ld\n", i, fr[i][0], fr[i][1], fr[i][2]); return 0; }
