/* The same positions for two engines, whatever order they find equal plays in: games are played by the first, in alphabet's order, of the best plays; every list is written without its last equity, where the cut falls.
   LEXICON GAMES SEED LEVEL (0, or a rated player 1-4). OLD: the shared engine with the graph of the other consoles */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#include "heat.h"
#include "data.h"
void simshow(u8 n, const Play *q) { } Heat *heat_room(u8 n) { static Heat h; return &h; } u16 v_ticks(void) { return 0; } u8 v_pad(void) { return 0; } void think_tick(void) { } u8 data_stop;
static u32 rx; static u32 R(u32 n) { rx ^= rx << 13; rx ^= rx >> 17; rx ^= rx << 5; return rx % n; }
static int cmp(const void *a, const void *b) { const Play *p = a, *q = b; if (p->eq != q->eq) return q->eq - p->eq; return memcmp(p, q, sizeof *p); }
static void show_(void) { int i, j; qsort(top, ntop, sizeof(Play), cmp); for (i = 0; i < ntop && (!i || ntop < wanted || top[i].eq > top[ntop - 1].eq); i++) { const Play *p = &top[i]; printf(" %d/%d/%d.%02x.", p->eq, p->score, p->dir, p->sq); for (j = 0; j < 16 && (j < p->len || p->t[j]); j++) printf("%c", p->t[j] ? (p->t[j] & BLANK ? 96 : 64) + (p->t[j] & 31) : '.'); } printf("\n"); }
int main(int c, char **v) { int games = atoi(v[2]), g, i, j, k, n; data_dir = getenv("DATA"); if (!data_load(v[1], 0, 0)) { printf("no words\n"); return 1; } rx = atoi(v[3]) * 2654435761u + 1;
  for (g = 0; g < games; g++) { static u8 bag[100]; game_new((u16)R(65535), 0); while (!G.over) { u8 r[27], q[27]; int nu = 0; Play p; game_ready(); memcpy(r, G.rack[G.turn], 27); printf("game %d turn %d\n", g, G.n);
      for (i = 0; i < 27; i++) for (j = 0; j < G.rack[0][i] + G.rack[1][i]; j++) bag[nu++] = i; for (i = 0; i < G.nbag; i++) bag[nu++] = G.bag[i];
      for (k = 0; k < 5; k++) { memcpy(q, r, 27); if (k == 1 || k == 2) { memset(q, 0, 27); for (i = 0; i < 7 && i < nu; i++) { u8 x; j = i + R(nu - i); x = bag[i]; bag[i] = bag[j]; bag[j] = x; q[bag[i]]++; } } if (k > 2) { int seen = 0; for (i = 0; i < 240; i++) if (let[0][i] & BLANK) seen++; if (k - 2 > 2 - seen) continue; while (q[0] < k - 2) { n = 0; for (i = 1; i < 27; i++) n += q[i]; if (!n) break; j = 1 + R(26); if (q[j]) { q[j]--; q[0]++; } } if (q[0] != k - 2) continue; }
        rack_set(q); if (atoi(v[4])) { nerf = atoi(v[4]); nseed = g * 77 + G.n; wanted = 1; generate(); nerf = 0; printf("rated"); show_(); } wanted = 48; generate(); printf("list"); show_(); }
      memcpy(rk, r, 27); game_ready(); rack_set(r); wanted = 48; generate(); qsort(top, ntop, sizeof(Play), cmp); p = top[0]; game_commit(&p); } printf("over %d %d\n", G.score[0], G.score[1]); } return 0; }
