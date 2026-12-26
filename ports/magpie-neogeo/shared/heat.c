/* The samples behind the heat map: see heat.h */
#include "app.h"
#include "heat.h"
#include <string.h>
extern u8 *const heatlog; extern void *pre68;         /* main.c: in the room that a game's search has for itself; pre68: the search's work space, which nobody needs between two searches: the counting is done there */
/* a record: the play's number, then for each turn the square, and in two bytes a bit for each tile put down, the first letter's the lowest; bit 15: downwards. No tiles: 0. A square of 255: the game was over before */
static u16 head, many, most; static u8 size, turn_, plies_, arms_; static u16 from[ARMS], cnt[ARMS]; static u8 sig[ARMS];
static u8 rec[MAXPLIES * 3], nrec, lim;
void heat_drop(void) { arms_ = 0; }
void heat_begin(void) { u8 i; nrec = 0; lim = sim.plies < MAXPLIES ? sim.plies : MAXPLIES; for (i = 0; i < lim * 3; i += 3) rec[i] = 255; }
void heat_note(const Play *q) { u8 *r, i; u16 m = 0; if (nrec >= lim) return; r = rec + 3 * nrec++; if (q->dir <= DOWN) { for (i = 0; i < q->len; i++) if (q->t[i]) m |= 1 << i; if (q->dir) m |= 0x8000U; } r[0] = q->sq == 255 ? 0 : q->sq; r[1] = m >> 8; r[2] = (u8)m; }     /* also called by the endgame's playouts, where it soon does nothing */
static u8 sign(u8 a) { const Play *p = &arm[a]; u8 i, s = p->sq + p->dir * 3 + p->len; for (i = 0; i < 15; i++) s = (u8)(s * 5 + p->t[i]); return s; }
static u8 fits(u8 a) { return arms_ && a < sim.arms && turn_ == sim.turn && plies_ == sim.plies && arms_ == sim.arms && (u16)(from[a] + cnt[a]) == sim.cnt[a] && sig[a] == sign(a); }
void heat_done(u8 a) { u8 i, *p; for (i = 0; i < sim.arms && fits(i); i++) ;
  if (!sim.n || i < sim.arms) { turn_ = sim.turn; plies_ = sim.plies; arms_ = sim.arms; size = lim * 3 + 1; most = HEATLOG / size; head = many = 0; for (i = 0; i < sim.arms; i++) { from[i] = sim.cnt[i]; cnt[i] = 0; sig[i] = sign(i); } }        /* the first of a new simulation, or of one that goes on without its map */
  cnt[a]++; p = heatlog + head * size; *p++ = a; for (i = 0; i < lim * 3; i++) *p++ = rec[i]; if (++head == most) head = 0; if (many < most) many++; }
u8 heat_of(u8 a) { return sim.n && a < sim.arms && sim.cnt[a] && fits(a) && cnt[a]; }
u16 heat_levels(u8 a, u8 ply, u8 bingo, u8 *lv, u16 *n) { u16 *c = pre68, hot = 0, k, m, b; const u8 *p = heatlog; u8 i, s, d; memset(c, 0, 480); *n = 0;
  for (k = many; k; k--, p += size) { if (*p != a) continue; s = p[ply * 3 + 1]; if (s == 255) continue; ++*n; m = p[ply * 3 + 2] << 8 | p[ply * 3 + 3]; d = m & 0x8000U ? 16 : 1; m &= 0x7FFF; if (bingo) { for (i = 0, b = m; b; b &= b - 1) i++; if (i != 7) continue; } for (; m; m >>= 1, s += d) if (m & 1) c[s]++; }
  for (i = 0; i < 240; i++) if (c[i] > hot) hot = c[i];
  /* MAGPIEdx's level is count / hottest; the steps are even from its floor, 0.04, to 1, and the last is the hottest square's own */
  for (i = 0; i < 240; i++) lv[i] = !c[i] || (u32)c[i] * 25 < hot ? 0 : (u8)(1 + (((u32)c[i] * 25 - hot) * (HEATS - 1) + hot * 12UL) / (hot * 24UL)); return hot; }
