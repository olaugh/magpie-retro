/* What outlives the power on the Genesis and the Super NES: the settings, the game, its clocks, the review. See keep.h */
#include "keep.h"
#include "platform.h"
KeepHead hd; Best bests[MAXTURNS]; Kept kepts[KEPTS]; static KeepClock ck; static u16 gid, seq; static u8 slotnow, cknow, which[MAXTURNS / 2];
static u8 *const sets[8] = {&level, &first, &nolabels, &light, &nopoints, &vowels, &clk, &plies};
Best *best_of(u8 n) FAR { return &bests[n]; }
static __attribute__((noinline)) void put(u8 kind, u8 i, void *p) { hd.gid = gid; hd.seq = seq; sv(kind, i, p, SV_PUT); }
/* always over the older of the two: whatever happens on the way, the other is whole */
void v_keep(void) FAR { u8 i; seq++; hd.seed = seed; for (i = 0; i < 8; i++) hd.set[i] = *sets[i]; hd.set[0] |= lev1 << 4; hd.set[1] |= ((pace ^ 1) << 1 | watch) << 2; slotnow ^= 1; put(K_STATE, slotnow, &G); }
static void unpack(void) { lev1 = level >> 4; level &= 15; watch = first >> 2; pace = watch >> 1 ^ 1; watch &= 1; first &= 3; }
u8 v_saved(void) FAR { return G.n && G.n <= MAXTURNS; }
/* the plays and simulations are written before the state whose grades rest on them */
void best_keep(u8 n) FAR { put(K_BEST, n, &bests[n]); }
/* an empty one is only ever saved by judge_clear, for a new game: the new number is enough to make the old records nobody's */
void v_kept(Kept *k, u8 at, u8 save) FAR { u8 n = at; if (at >= KEPTS) { if (!save) k->n = 0; return; } if (!save) { *k = kepts[at]; return; } kepts[at] = *k; if (k->n) { if (!WATCHED) { which[at] ^= 1; n = (at << 1) + which[at]; } put(K_KEPT, n, &kepts[at]); } else if (!at) gid++; }
static __attribute__((noinline)) void clocks(void) { const u8 *a = (const u8 *)G.left; u8 i; for (i = 0; i < 6; i++) ((u8 *)&ck)[i] = a[i]; /* left and frac: Game has them side by side as well */ ck.n = G.n; cknow = !cknow; put(K_CLOCK, cknow, &ck); }
void keep_clock(void) { if (G.left[0] != ck.left[0] || G.left[1] != ck.left[1]) clocks(); }
/* a turn whose analysis is all there need not be analyzed again */
u8 keep_known(u8 i) { Kept *k = &kepts[WATCHED ? i : i >> 1]; if (WATCHED && i >= KEPTS) return 0; return G.t[i].rank && (G.j[i].how == J_SOLVED || (G.j[i].n == k->n && (!k->n || k->plies == plies))); }
#ifdef CONSOLE_SNES     /* the rest is in its hw.s */
static const void *const all[] = {&G, bests, kepts, &hd, &gid, &seq, &seed, &slotnow, which, &level, &first, &nolabels, &light, &nopoints, &vowels, &clk, &plies, &ck, &cknow};
void keep_fill(const void *const *t); void keep_load(void) { keep_fill(all); unpack(); }
#else
/* the newer good one of the pair from number i; 2 if there is none */
static u8 newer(u8 kind, u8 i) { u8 c, r = 2; u16 s = 0; for (c = 0; c < 2 - (kind == K_KEPT && WATCHED); c++) if (sv(kind, i + c, 0, SV_TEST) && (!kind || hd.gid == gid) && (r == 2 || (s16)(hd.seq - s) > 0)) { r = c; s = hd.seq; } return r; }
void keep_load(void) { u8 i, c = newer(K_STATE, 0), p; if (c == 2) { sv_wipe(); return; }
  slotnow = c; sv(K_STATE, c, &G, SV_GET); gid = hd.gid; seq = hd.seq; seed = hd.seed; for (i = 0; i < 8; i++) *sets[i] = hd.set[i]; unpack();
  /* the clocks only run down: the later is the lower */
  if (!G.over) for (i = 0; i < 2; i++) if (sv(K_CLOCK, i, &ck, SV_GET) && hd.gid == gid && ck.n == G.n) for (p = 0; p < 2; p++) if (ck.left[p] < G.left[p]) { G.left[p] = ck.left[p]; G.frac[p] = ck.frac[p]; cknow = i; }
  for (i = 0; i < G.n; i++) { if (G.t[i].rank && !(sv(K_BEST, i, &bests[i], SV_GET) && hd.gid == gid)) { bests[i].n = 0; G.t[i].rank = 0; }
    if (WATCHED ? i < KEPTS : !(i & 1)) { c = newer(K_KEPT, i); if (c != 2) { if (!WATCHED) which[i >> 1] = c; sv(K_KEPT, i + c, &kepts[WATCHED ? i : i >> 1], SV_GET); } } } }
#endif
