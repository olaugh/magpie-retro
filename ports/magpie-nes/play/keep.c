/* What outlives the power. The best plays and the simulations are used where they are kept, in RAM banks 1 and 2; the settings and the game are copied, by turns, to two places
   in bank 2, each with a number and a sum, the sum written last: whenever the power goes, one of them is whole. The clocks, every second, in two small places of their own.
   Bank 1: 0x6000 best plays, 0x7D00 marks of the simulations, 0x7E00 clocks. Bank 2: 0x6000 the two games, 0x75A4 simulations. ../screen/keep.c is the demo's */
#include "../screen/nes.h"
#include "sim.h"
#ifdef DICT_CSW24
#define MAGIC 0x4E33            /* another one, and old saves are not read */
#else
#define MAGIC 0x4E32
#endif
typedef struct { u16 sum, magic, seq; u8 set[8]; u16 seed; } Head; typedef struct { u16 sum, magic, seq; s16 left[2]; u8 frac[2], n, spare; } Ck;
#define SAVELEN (sizeof(Head) + sizeof(Game))
#define PLACE(i) ((u8 *)0x6000 + ((i) ? SAVELEN : 0))    /* the head, then the game */
#define KEPTAT ((u8 *)0x6000 + 2 * SAVELEN)
#define CKPLACE(i) ((u8 *)(0x7E00 + ((u16)(i) << 4)))
_Static_assert(2 * SAVELEN + MAXTURNS / 2 * sizeof(Kept) <= 0x2000, "bank 2"); _Static_assert(MAXTURNS * sizeof(Best) <= 0x1D00, "bank 1");
static Head hd; static Ck ck; static u8 now, cknow; static Best cache; static u8 cached = 255; static u8 *const sets[8] = {&level, &first, &nolabels, &light, &nopoints, &vowels, &clk, &plies};
#define BESTAT(n) ((u8 *)0x6000 + (u16)(n) * sizeof(Best))
Best *best_of(u8 n) { if (cached != n) { cached = n; bk_copy(RB_BEST, BESTAT(n), 0, &cache, sizeof(Best)); } return &cache; }
void best_keep(u8 n) { cached = n; bk_copy(0, &cache, RB_BEST, BESTAT(n), sizeof(Best)); }
/* a simulation is there if its mark, a byte in bank 1, is WHOLE: taken away before the rest is written, put back after it. One byte, for between two of them the power could go */
#define WHOLE 0xA5
#define MARKAT ((u8 *)0x7D00)
static u8 whole(u8 i) { u8 m; bk_copy(RB_BEST, MARKAT + i, 0, &m, 1); return m == WHOLE; }
static void mark(u8 i, u8 m) { bk_copy(0, &m, RB_BEST, MARKAT + i, 1); }
void v_kept(Kept *k, u8 i, u8 save) { u8 *p = KEPTAT + (u16)i * sizeof(Kept); if (!save) { bk_copy(RB_KEPT, p, 0, k, sizeof(Kept)); if (!whole(i)) k->n = 0; return; }
  mark(i, 0); bk_copy(0, k, RB_KEPT, p, sizeof(Kept)); mark(i, WHOLE); }
_Static_assert(sizeof(Kept) == 88 && __builtin_offsetof(Kept, n) == 84, "Kept");
u8 keep_known(u8 i) { static struct { u16 n; u8 plies, spare; } k; bk_copy(RB_KEPT, KEPTAT + (u16)(i >> 1) * sizeof(Kept) + 84, 0, &k, 4); if (!whole(i >> 1)) k.n = 0; return G.t[i].rank && (G.j[i].how == J_SOLVED || (G.j[i].n == k.n && (!k.n || k.plies == plies))); }
u8 v_saved(void) { return G.n && G.n <= MAXTURNS; }
static u16 total(u8 i) { return bk_sum(RB_SAVE, PLACE(i) + 2, sizeof(Head) - 2 + sizeof(Game)) ^ MAGIC; }
void v_keep(void) { u8 i, *p; static const u16 none = 0; now ^= 1; p = PLACE(now); hd.seq++; hd.magic = MAGIC; hd.seed = seed; for (i = 0; i < 8; i++) hd.set[i] = *sets[i];
  bk_copy(0, &none, RB_SAVE, p, 2); bk_copy(0, (u8 *)&hd + 2, RB_SAVE, p + 2, sizeof(Head) - 2); bk_copy(0, &G, RB_SAVE, p + sizeof(Head), sizeof(Game)); hd.sum = total(now); if (!hd.sum) hd.sum = 1; bk_copy(0, &hd.sum, RB_SAVE, p, 2); }
static u16 cksum(const Ck *c) { const u8 *p = (const u8 *)c + 2; u8 i; u16 s = 0x1234; for (i = 0; i < sizeof(Ck) - 2; i++) s = (u16)((s << 1) | (s >> 15)) + p[i]; return s; }
void keep_clock(void) { if (!G.timed || G.over || (G.left[0] == ck.left[0] && G.left[1] == ck.left[1])) return; ck.magic = MAGIC; ck.seq = hd.seq; ck.left[0] = G.left[0]; ck.left[1] = G.left[1]; ck.frac[0] = G.frac[0]; ck.frac[1] = G.frac[1]; ck.n = G.n; ck.sum = cksum(&ck); cknow ^= 1; bk_copy(0, &ck, RB_BEST, CKPLACE(cknow), sizeof(Ck)); }
/* at the start: the later of the good ones */
void keep_start(void) { static Head h[2]; u8 i, c = 2, p; u16 s; for (i = 0; i < 2; i++) { bk_copy(RB_SAVE, PLACE(i), 0, &h[i], sizeof(Head)); if (h[i].magic != MAGIC || !h[i].sum) continue; s = total(i); if (!s) s = 1; if (s == h[i].sum && (c == 2 || (s16)(h[i].seq - h[c].seq) > 0)) c = i; }
  if (c == 2) return; now = c; hd = h[c]; seed = hd.seed; for (i = 0; i < 8; i++) *sets[i] = hd.set[i]; if (level > 4) level = 0; if (first > 2) first = 0; clk &= 3; if (!plies || plies > 4) plies = 2; bk_copy(RB_SAVE, PLACE(c) + sizeof(Head), 0, &G, sizeof(Game));
  if (!G.over) for (i = 0; i < 2; i++) { bk_copy(RB_BEST, CKPLACE(i), 0, &ck, sizeof(Ck)); if (ck.magic == MAGIC && ck.sum == cksum(&ck) && ck.n == G.n && ck.seq == hd.seq) for (p = 0; p < 2; p++) if (ck.left[p] < G.left[p]) { G.left[p] = ck.left[p]; G.frac[p] = ck.frac[p]; } } }
