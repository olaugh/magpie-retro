/* wtest LEX LVS WK WMP GAMES SEED [positions a blank kind]: games played by the engine; at every turn the graph's best plays and the word map's must be worth the same, for the rack
   there, for two others drawn from the unseen tiles, and for racks of the same kind with one and two of their tiles made blanks; one best play, and a list of 15 or 32 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"
#include "wmp.h"
u8 *lexmem, *lvsmem, *wkmem;
#ifdef DICT_CSW24
u8 lexcsw = 1;
#else
u8 lexcsw;
#endif
 u8 v_pad(void) { return 0; } void think_tick(void) {}
static u8 *rd(const char *n, long *z, int swap) { FILE *f = fopen(n, "rb"); u8 *b, t; long i; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); *z = ftell(f); rewind(f); b = malloc(*z + 4); if (fread(b, 1, *z, f) != (size_t)*z) exit(1); fclose(f); if (swap) for (i = 0; i + 1 < *z; i += 2) { t = b[i]; b[i] = b[i + 1]; b[i + 1] = t; } return b; }
static FILE *wf; static int get(void *p, u32 n) { return fread(p, 1, n, wf) == n; }
static u32 x = 1; static u32 R(u32 n) { x ^= x << 13; x ^= x >> 17; x ^= x << 5; return x % n; }
static long pos[4], bad; static double tg[4], tw[4], lk[4], ht[4], sl[4], dn[4], st_[4]; static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e6 + t.tv_nsec / 1e3; }
/* a play found by the map must also be a play: laid tile by tile and scored by the engine's own check */
static int sound(const Play *p) { u8 sq[7], tl[7], c[27]; int i, m = 0; Play q; if (p->dir > DOWN) return 1; memcpy(c, rk, 27); for (i = 0; i < p->len; i++) if (p->t[i]) { u8 t = p->t[i] & BLANK ? 0 : p->t[i]; if (!c[t]--) return 0; sq[m] = p->sq + (p->dir ? i * 16 : i); tl[m++] = p->t[i]; } i = check_play(sq, tl, m, &q); return !i && q.score == p->score && q.eq == p->eq; }
static void one(const u8 *r) { static Play g[MAXTOP]; int n, i, k = r[0] > 2 ? 2 : r[0], w; double a, b, c; static const u8 ws[3] = {1, 15, 32}; if (pos[k] % 512 == 0) rack_set(r); rack_set(r); pos[k]++;
  for (w = 0; w < 3; w++) { if (w && R(4)) continue; wanted = ws[w]; a = now(); generate_g(); b = now(); n = ntop; memcpy(g, top, sizeof(Play) * n); if (!w) st_[k] += steps; w_looks = w_hits = w_slots = w_done = 0; c = now(); generate_w(); if (!w) { tw[k] += now() - c; tg[k] += b - a; lk[k] += w_looks; ht[k] += w_hits; sl[k] += w_slots; dn[k] += w_done; }
    if (n != ntop) { bad++; printf("%d plays and %d\n", n, ntop); continue; } for (i = 0; i < n; i++) { if (top[i].eq != g[i].eq) { if (bad++ < 10) { printf("wanted %d, bag %d, place %d: graph %d (dir %d sq %02x len %d n %d) map %d (dir %d sq %02x len %d n %d)\n", wanted, inbag, i, g[i].eq, g[i].dir, g[i].sq, g[i].len, g[i].n, top[i].eq, top[i].dir, top[i].sq, top[i].len, top[i].n); } break; } if (!sound(&top[i])) { bad++; printf("place %d is no play\n", i); break; } if (i && same_play(&top[i], &top[i - 1])) { bad++; printf("a play twice\n"); break; } } } wanted = 1; }
int main(int c, char **v) { long z; int g, i, j, k; const char *e; if (c < 7) return 1; lexmem = rd(v[1], &z, 1); lvsmem = rd(v[2], &z, 1); wkmem = rd(v[3], &z, 0); wf = fopen(v[4], "rb"); fseek(wf, 0, SEEK_END); z = ftell(wf); rewind(wf); { u8 *m; double t = now(); if (posix_memalign((void **)&m, 32, wmp_need(z))) return 1; if ((e = wmp_load(m, wmp_need(z), get, 0)) != 0) { puts(e); return 1; } printf("%s: file %ld, in memory %u, asked %u; loaded in %.0f ms\n", v[4], z, wmp_used, wmp_need(z), (now() - t) / 1e3); } x = atoi(v[6]) * 2654435761u + 1;
  for (g = 0; g < atoi(v[5]); g++) { game_new((u16)R(65535), 0); while (!G.over) { Play p; u8 r[27], q[27], un[27], bag[100]; int nu = 0; game_ready(); memcpy(r, G.rack[G.turn], 27); one(r);
      for (i = 0; i < 27; i++) for (j = 0; j < G.rack[0][i] + G.rack[1][i]; j++) bag[nu++] = i; for (i = 0; i < G.nbag; i++) bag[nu++] = G.bag[i]; (void)un;
      for (k = 0; k < 2; k++) { memset(q, 0, 27); for (i = 0; i < 7 && i < nu; i++) { j = i + R(nu - i); u8 t = bag[i]; bag[i] = bag[j]; bag[j] = t; q[bag[i]]++; } one(q); }
      for (k = 1; k < 3; k++) { memcpy(q, r, 27); for (i = 0; i < 27; i++) if (q[0] < k && i) { while (q[0] < k) { j = 1 + R(26); int t = 0; for (int y = 1; y < 27; y++) t += q[y]; if (!t) break; if (q[j]) { q[j]--; q[0]++; } } break; } if (q[0] == k) one(q); }
      game_ready(); wanted = 1; generate_g(); p = top[0]; game_commit(&p); } }
  for (k = 0; k < 3; k++) if (pos[k]) printf("%d blanks: %ld positions; on this Mac graph %.0f us, map %.0f us; a position: %.0f nodes; %.0f slots, %.0f searched, %.0f looked up, %.0f found\n", k, pos[k], tg[k] / pos[k], tw[k] / pos[k], st_[k] / pos[k], sl[k] / pos[k], dn[k] / pos[k], lk[k] / pos[k], ht[k] / pos[k]);
  printf("%ld positions, %ld wrong\n", pos[0] + pos[1] + pos[2], bad); return bad != 0; }
