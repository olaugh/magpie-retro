/* pos WORDS LVS WK FROM TO FILE: boards of games the frozen engine plays with itself, and on every board nine racks: the game's own, and drawn ones, with no blank, one or two,
   whole and at the end of the game, with a blank as a few letters, and the players of a rating. Built with common/engine.c (FROZEN) it writes what it finds: the equities of the
   best plays, and a sum over the cross sets; built with this engine it searches the same and compares */
#ifdef TARGET   /* on the bare 68000 of tools/r68: the tables and the frozen engine's file are in memory */
#include "game.h"
void put_s(const char *), put_n(s32), put_c(char); void *memcpy(void *, const void *, unsigned long), *memset(void *, int, unsigned long); static int memcmp(const void *a, const void *b, unsigned long n) { const u8 *x = a, *y = b; for (; n; n--) if (*x++ != *y++) return 1; return 0; }
static u32 fpos; static long fread_(void *d, long n);
#define fread(d, a, n, f) (fread_(d, (long)(a) * (n)) ? (n) : 0)
#define int long        /* as wide as the host's */
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != y) exit(1); fclose(f); if (z) *z = y; return b; }
#endif
extern u8 blanks;
#ifdef FROZEN
u8 *lexmem, *lvsmem, *wkmem;
static void load(char **v) { lexmem = rdf(v[1], 0); lvsmem = rdf(v[2], 0); wkmem = rdf(v[3], 0); }
#elif defined(TARGET)
#include "disk.h"
#else
#include "magpie68.h"
extern u8 form68, *host4; extern u32 root68, pres68; static u8 *lv; u8 *wknow, leaf5 = 1; s16 *leaves; extern u8 *d68; extern u16 *k68; extern u32 wrap68; extern void *pre68;
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs; static u32 *cn[10] = {&n_arcs, &n_prearcs, &n_pre, &n_test, &n_hit, &n_lay, &n_rec, &n_starts, &n_span, &n_crarcs}; static const char *nm[10] = {"arcs", "level arcs", "entries", "tests", "hits", "tiles laid", "records", "starts", "bound steps", "cross arcs"};
s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
/* FORM 4: m68_load's arithmetic, in the work space of the search; SPLIT: the bytes of the first of two blocks. PRES: entries */
static FILE *wf; static s32 rd(void *to, u32 n) { return fread(to, 1, n, wf); }
static void load(char **v) { u8 *b = rdf(v[1], 0); u32 n = b[1] << 16 | b[2] << 8 | b[3], i; if (getenv("PRES")) pres68 = atoi(getenv("PRES")); pre68 = malloc(20 * pres68 + 64);
  if (getenv("FORM") && atoi(getenv("FORM")) == 4) { static Tables68 t; u32 s = getenv("SPLIT") ? atoi(getenv("SPLIT")) : M68_FAST(n); host4 = malloc(2 << 20); t.mem[0] = host4 + 70000; t.memsize[0] = s; t.mem[1] = host4 + (1 << 20); t.memsize[1] = s >= M68_FAST(n) ? 0 : M68_FAST(n) - s; t.room = malloc(65000); t.roomsize = 65000; wf = fopen(v[1], "rb"); fread(b, 1, 4, wf); if (!m68_load(&t, n, rd) || t.form != 4) { puts("m68_load"); exit(1); } fclose(wf); free(t.room); }
  d68 = b + 4; k68 = malloc(n * 2); b += 4 + n + (n & 1); for (i = 0; i < n; i++) k68[i] = b[2 * i] << 8 | b[2 * i + 1]; wrap68 = (n + 65535) & 0xFFFF0000u; lv = rdf(v[2], 0); wknow = rdf(v[3], 0); }
#endif
#ifndef TARGET
static FILE *f;
#else
static long fread_(void *d, long n) { u8 k = dnum; dnum = 3; dpos = fpos; n = rd(d, n); fpos += n; dnum = k; return n; }
#endif
static long npos, bad, kinds[9], kb[9]; static int game;
/* the file is big endian, as the 68000 is */
static void be(void *d, int n, int w) {
#ifndef TARGET
  u8 *b = d; int i, j; for (i = 0; i < n; i += w) for (j = 0; j < w / 2; j++) { u8 t = b[i + j]; b[i + j] = b[i + w - 1 - j]; b[i + w - 1 - j] = t; }
#endif
}
static void out(const void *p, int n, int kind) {
#ifdef FROZEN
  static u8 c[400]; memcpy(c, p, n); be(c, n, kind == 8 ? 4 : 2); p = c;
#endif
#ifdef FROZEN
  fwrite(p, 1, n, f);
#else
  static u8 b[400]; if (fread(b, 1, n, f) != n) { 
#ifndef TARGET
 puts("file ends"); exit(1);
#endif
 } be(b, n, kind == 8 ? 4 : 2); if (memcmp(b, p, n)) { bad++; if (kind < 9) kb[kind]++;
#ifdef TARGET
 if (bad < 6) { put_n(game); put_n(G.n); put_n(kind); put_n(((s16 *)p)[1]); put_n(((s16 *)b)[1]); put_s("differ\n"); } }
#else
 if (bad < 6) { int i; printf("game %d turn %d kind %d:", game, G.n, kind); if (n < 100) for (i = 0; i < n / 2; i++) printf(" %d/%d", ((s16 *)p)[i], ((s16 *)b)[i]); puts(""); } }
#endif
#endif
}
static void look(const u8 *r, int kind, int want, int few, int level) { s16 e[17]; int i; npos++; kinds[kind]++; nerf = level; nseed = G.n * 77 + game; rack_set(r); wanted = want; blanks = few; generate(); blanks = 0; nerf = 0; memset(e, 0, sizeof e); e[0] = ntop; for (i = 0; i < ntop; i++) e[i + 1] = top[i].eq; out(e, sizeof e, kind); 
#ifndef FROZEN
  /* that the play is worth what it says, and may be played */
  for (i = 0; i < ntop; i++) if (top[i].dir <= DOWN) { u8 sq[7], t[7], n = 0, k; static Play q; for (k = 0; k < top[i].len; k++) if (top[i].t[k]) { sq[n] = top[i].dir ? top[i].sq + 16 * k : top[i].sq + k; t[n++] = top[i].t[k]; } nerf = level; k = check_play(sq, t, n, &q); nerf = 0; if (k || q.eq != top[i].eq || q.score != top[i].score) {
#ifndef TARGET
 printf("play %d of kind %d: error %d, %d %d, really %d %d\n", i, kind, k, top[i].eq, top[i].score, q.eq, q.score);
#endif
 bad++; break; } }
#endif
}
static u32 rs = 1; static u32 rn(u32 n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }
static void deal(u8 *un, u8 *r, int n, int bl) { int i, t, k = 0; memset(r, 0, 27); if (bl > un[0]) bl = un[0]; un[0] -= bl; for (i = 1; i < 27; i++) k += un[i]; r[0] = bl; for (i = bl; i < n && k; i++) { t = rn(k--); { int z = 1; while (t >= un[z]) t -= un[z++]; un[z]--; r[z]++; } } }
#ifdef TARGET
int main(void) { int a = FIRSTG, b = FIRSTG + GAMES;
#else
int main(int c, char **v) { int a = atoi(v[4]), b = atoi(v[5]);
#endif
 static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1}; 
#ifdef TARGET
 load();
#else
 load(v); f = fopen(v[6],
#ifdef FROZEN
  "wb"
#else
  "rb"
#endif
  );
#endif
 for (game = a; game < b; game++) { static Play p; game_new(game + 1, 0); rs = game * 2654435761UL + 1; while (!G.over) { u8 un[27], w[27], r[27], o[27], bag, bl, i; int t; u32 h = 0;
      for (i = 0; i < 27; i++) un[i] = dist[i]; for (t = 0; t < 240; t++) if ((i = let[0][t]) != 0) un[i & BLANK ? 0 : i]--;
      for (t = 0; t < 512; t++) if (!let[0][t] && (t & 15) < 15 && (t & 255) < 240) h = h * 31 + csc[0][t] * 7 + crs[0][t]; out(&h, 4, 8);
      game_ready(); bag = inbag; memcpy(r, rk, 27); look(r, 0, 15, 0, 0); p = top[0];
#ifndef FROZEN
      if (fread(&p, sizeof p, 1, f) != 1) return 1; be(&p, 4, 2);
#else
      { static Play z; z = p; be(&z, 4, 2); fwrite(&z, sizeof z, 1, f); }
#endif
      memcpy(w, un, 27); deal(w, r, 7, 0); if (inbag) look(r, 1, 1, 0, 0);
      if (inbag) { memcpy(w, un, 27); deal(w, r, 7, 1); look(r, r[0] ? 2 : 1, G.n & 1 ? 1 : 10, 0, 0); look(r, 5, 1, G.n % 3 == 0 ? 1 : G.n % 3 == 1 ? 4 : 8, 0); memcpy(w, un, 27); deal(w, r, 7, 2); if (r[0] < 2) look(r, r[0] ? 2 : 1, 1, 0, 0); else if (rn(2) == 0) look(r, 3, 1, 0, 0); look(r, 5, 1, G.n % 3 == 0 ? 4 : G.n % 3 == 1 ? 1 : 8, 0);
        memcpy(w, un, 27); deal(w, r, 7, rn(3) == 0); look(r, 6, 1, 0, 1 + rn(4)); }
      /* near the end and at it: racks of 1 to 7, the bag empty or almost */
      if (onboard > 40) { int n = 1 + rn(7), m = 1 + rn(7); memcpy(w, un, 27); bl = rn(3); if (bl > n) bl = 0; deal(w, r, n, bl); deal(w, o, m, 0); inbag = 0; memcpy(orack, o, 27); look(r, 4, rn(2) ? 1 : 16, 0, 0); { int left = -7, i; for (i = 0; i < 27; i++) left += un[i]; if (left > 0) { memcpy(w, un, 27); inbag = 1 + rn(left < 8 ? left : 8); deal(w, r, 7, rn(2)); look(r, 7, 1, 0, 0); } } }   /* never more in the bag than is unseen: rack_set divides by what is */
      inbag = bag; game_ready(); game_commit(&p); } }
#ifdef TARGET
  { long i; put_n(npos); put_s("searches, "); put_n(bad); put_s("differ; by kind, wrong of searched:"); for (i = 0; i < 9; i++) { put_n(kb[i]); put_s("of "); put_n(kinds[i]); } put_s("\n");
#ifdef CHECK68
 { extern void ck_report(void); ck_report(); }
#endif
 return bad != 0; }
#elif !defined(FROZEN)
  { static const char *w[9] = {"the games' own", "no blank", "one blank", "two blanks", "bag empty, 1-7 tiles, 0-2 blanks", "a blank as 1, 4 or 8 letters", "rated players", "1-8 in the bag", "cross sets"}; int i; printf("%ld searches, %ld differ\n", npos, bad); for (i = 0; i < 9; i++) if (kinds[i] || kb[i]) printf("  %6ld %s: %ld\n", kinds[i], w[i], kb[i]); }
  if (getenv("COUNT")) { int i; for (i = 0; i < 10; i++) printf(" %s %.0f", nm[i], (double)*cn[i] / npos); puts(""); }
#endif
  return bad != 0; }
