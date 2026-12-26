/* Counts for the heat map: see heat.h */
#include "app.h"
#include "heat.h"
#ifdef HEATMAP
#include <string.h>
/* the plays of a sample under way. They are counted when it is whole: one that is interrupted leaves nothing */
static Play rec[MAXPLIES]; static u8 nrec, lim;
void heat_begin(void) { nrec = 0; lim = sim.plies < MAXPLIES ? sim.plies : MAXPLIES; }
void heat_note(const Play *q) { if (nrec < lim) rec[nrec++] = *q; }     /* also called by the endgame's playouts, where it soon does nothing */
static u8 fits(const Heat *h, u8 a) { return h && a < sim.arms && h->turn == sim.turn && h->plies == sim.plies && h->arms == sim.arms && (u16)(h->from[a] + h->cnt[a]) == sim.cnt[a] && same_play(&h->p[a], &arm[a]); }
void heat_done(u8 a) { u8 k, i; Heat *h = heat_room(sim.turn); if (!h) return;
  for (i = 0; i < sim.arms && fits(h, i); i++) ; if (!sim.n || i < sim.arms) { memset(h, 0, sizeof *h); h->turn = sim.turn; h->plies = sim.plies; h->arms = sim.arms; for (i = 0; i < sim.arms; i++) { h->p[i] = arm[i]; h->from[i] = sim.cnt[i]; } }        /* the first of a new simulation, or of one that goes on without its map */
  h->cnt[a]++;
#ifdef HEAT8
  for (k = 0; k < nrec; k++) { const Play *q = &rec[k]; u8 *all = h->c[a][k][0], *seven = h->c[a][k][1], s, d = q->dir ? 16 : 1, sh = h->sh[a][k]; h->turns[a][k]++; if (q->dir > DOWN || (sh && (h->turns[a][k] & ((1 << sh) - 1)))) continue;     /* after n halvings each 2^n-th sample counts */
    for (i = 0, s = q->sq; i < q->len; i++, s += d) if (q->t[i] && all[s] == 255) { u16 j; for (j = 0; j < 480; j++) all[j] >>= 1; h->sh[a][k]++; break; }
    for (i = 0, s = q->sq; i < q->len; i++, s += d) if (q->t[i]) { all[s]++; if (q->n == 7) seven[s]++; } } }
u8 heat_only;
#else
  for (k = 0; k < nrec; k++) { const Play *q = &rec[k]; u16 *all = h->c[a][k][0], *seven = h->c[a][k][1]; u8 s = q->sq, d = q->dir ? 16 : 1; h->turns[a][k]++; if (q->dir <= DOWN) for (i = 0; i < q->len; i++, s += d) if (q->t[i]) { all[s]++; if (q->n == 7) seven[s]++; } } }
#endif
const Heat *heat_of(u8 a) { const Heat *h; if (!sim.n || a >= sim.arms || !sim.cnt[a]) return 0; 
#ifdef HEAT8
  heat_only = 1; h = heat_room(sim.turn); heat_only = 0;
#else
  h = heat_room(sim.turn);
#endif
  return fits(h, a) && h->cnt[a] ? h : 0; }
u16 heat_levels(const Heat *h, u8 a, u8 ply, u8 bingo, u8 *lv) {
#ifdef HEAT8
  const u8 *c = h->c[a][ply][bingo != 0];
#define SH << h->sh[a][ply]
#else
  const u16 *c = h->c[a][ply][bingo != 0];
#define SH
#endif
  u16 hot = 0; u8 i; for (i = 0; i < 240; i++) if (c[i] > hot) hot = c[i];
  /* MAGPIEdx's level is count / hottest; the steps are even from its floor, 0.04, to 1, and the last is the hottest square's own */
  for (i = 0; i < 240; i++) lv[i] = !c[i] || (u32)c[i] * 25 < hot ? 0 : (u8)(1 + (((u32)c[i] * 25 - hot) * (HEATS - 1) + hot * 12UL) / (hot * 24UL)); return hot SH; }
#endif
