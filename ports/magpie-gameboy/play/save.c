/* What outlives the power on the Game Boy: the settings, the game, its clocks, the review; see SAVES.md. The game that is played (G) is in the cartridge's RAM too, for want
   of room elsewhere, but it is only working memory: what counts are the records here, each with a number and a sum, the game and its clocks in two copies in turn, as
   common/keep.c has them on the other consoles */
#include "../../common/app.h"
#include "../../common/sim.h"
#include "platform.h"
#include <string.h>
#define KV 1                    /* the version: another one, or another length, and old saves are not read */
#ifdef DICT_CSW24
#define SVLEX 0x4357
#else
#define SVLEX 0x4E57
#endif
#define K_STATE 0               /* two in turn: settings and game */
#define K_CLOCK 1               /* two in turn: the clocks, every second */
#define K_BEST 2                /* a turn's best plays */
#define K_KEPT 3                /* a simulation, two in turn: number 2 * place + which; watching, one for each turn */
#define SV_TEST 0
#define SV_GET 1
#define SV_PUT 2
/* sum: of all that follows, the kind, the number, the version and the dictionary; zero while the rest is being written. gid: the game it belongs to; seq: later is newer */
typedef struct { u16 sum[2], gid, seq; } Head;
typedef struct { s16 left[2]; u8 frac[2], n, spare; } Clock;
static struct { u16 seed; u8 set[8]; } st; static Head hd; static Clock ck; static u16 gid, seq, s1, s2; static u8 slotnow, cknow;
/* ke of review.c is the only simulation in work RAM; the plays of one turn are here */
Best cache; static u8 cached = 255;
static u8 bank; static u8 *rp;
/* where a record is. The two of a pair are never in one bank: should the program run wild, or the supply die slowly, with a bank open, the other bank is shut. Bank 0:
   $A000 G, $AB00 simulations, $B000 cross sets, $B800 simulations. 1: plays, clock 0. 2: the picture, state 0, simulations. 3: the board put aside, state 1, clock 1 */
static void place(u8 kind, u8 i) { if (kind == K_STATE) { bank = i ? 3 : 2; rp = (u8 *)(i ? 0xB000 : 0xA900); } else if (kind == K_CLOCK) { bank = i ? 3 : 1; rp = (u8 *)0xBE40; } else if (kind == K_BEST) { bank = 1; rp = (u8 *)0xA000 + (u16)i * (sizeof(Head) + sizeof(Best)); }
  else { u8 t = i >> 1; rp = (u8 *)0xB400; bank = 2; if (i & 1) { bank = 0; rp = (u8 *)0xB800; if (t >= 17) { t -= 17; rp = (u8 *)0xAB00; } } rp += (u16)t * (sizeof(Head) + sizeof(Kept)); } }
/* n bytes of the record, from rp on, to or from ram (in work RAM, or bank 0), and into the sum */
static void pass(u8 *ram, u16 n, u8 what) { static u8 buf[32]; u8 k, i; const u16 *p; while (n) { k = n > 32 ? 32 : (u8)n; n -= k; buf[k - 1 | 1] = 0; if (what == SV_PUT) { rRAMB = 0; memcpy(buf, ram, k); rRAMB = bank; memcpy(rp, buf, k); } else { rRAMB = bank; memcpy(buf, rp, k); if (what == SV_GET) { rRAMB = 0; memcpy(ram, buf, k); } } rp += k; ram += k;
    p = (const u16 *)buf; for (i = (k + 1) >> 1; i; i--) { s1 += *p++; s2 += s1; } } rRAMB = 0; }
/* a record and hd: 1 if it was good. What is not good is not copied to ram */
static u8 sv(u8 kind, u8 i, void *ram, u8 what) { static const u16 size[4] = {sizeof(Game), sizeof(Clock), sizeof(Best), sizeof(Kept)}; u16 n = size[kind]; u8 *from; u8 w = what == SV_PUT ? SV_PUT : SV_TEST;
  place(kind, i); from = rp; rRAMB = bank; if (what == SV_PUT) { ((Head *)from)->sum[0] = 0; ((Head *)from)->sum[1] = 0; } else memcpy(&hd, from, sizeof hd); rRAMB = 0;
  s1 = SVLEX + KV; s2 = (u16)kind << 13 | i; rp += 4; pass((u8 *)&hd.gid, 4, w); if (kind == K_STATE) pass((u8 *)&st, sizeof st, what); pass(ram, n, w);
  if (what == SV_PUT) { rRAMB = bank; ((Head *)from)->sum[0] = s1; ((Head *)from)->sum[1] = s2; rRAMB = 0; return 1; }
  if (hd.sum[0] != s1 || hd.sum[1] != s2) return 0; if (what == SV_GET) { rp = from + sizeof hd; if (kind == K_STATE) rp += sizeof st; pass(ram, n, SV_GET); } return 1; }
static void put(u8 kind, u8 i, void *p) { hd.gid = gid; hd.seq = seq; sv(kind, i, p, SV_PUT); }
/* the newer of a pair, of those with a sum that belong to this game (a state: to any); 2 if there is none */
static u8 newer(u8 kind, u8 i) { u8 c, r = 2; u16 s = 0; for (c = 0; c < 2 - (kind == K_KEPT && WATCHED); c++) { place(kind, i + c); rRAMB = bank; memcpy(&hd, rp, sizeof hd); rRAMB = 0; if ((hd.sum[0] | hd.sum[1]) && (!kind || hd.gid == gid) && (r == 2 || (s16)(hd.seq - s) > 0)) { r = c; s = hd.seq; } } return r; }
/* a record that is not good is nobody's from now on */
static u8 good(u8 kind, u8 i) { if (sv(kind, i, 0, SV_TEST)) return 1; place(kind, i); rRAMB = bank; ((Head *)rp)->sum[0] = 0; ((Head *)rp)->sum[1] = 0; rRAMB = 0; return 0; }

Best *best_of(u8 n) BANKED { if (cached != n) { place(K_BEST, n); rRAMB = bank; memcpy(&cache, rp + sizeof(Head), sizeof(Best)); rRAMB = 0; cached = n; } return &cache; }
/* the plays and simulations are written before the state whose grades rest on them */
void best_keep(u8 n) BANKED { put(K_BEST, n, &cache); }
/* an empty one is only ever saved by judge_clear, for a new game: the new number is enough to make the old records nobody's */
void v_kept(Kept *k, u8 t, u8 save) BANKED { u8 c, i = WATCHED ? t : t << 1; if (save && !k->n) { if (!t) gid++; return; } if (t >= KEPTS) { if (!save) k->n = 0; return; } c = newer(K_KEPT, i); if (save) put(K_KEPT, WATCHED ? i : i + !c, k); else if (c == 2) memset(k, 0, sizeof(Kept)); else { place(K_KEPT, i + c); rRAMB = bank; memcpy(k, rp + sizeof(Head), sizeof(Kept)); rRAMB = 0; } }
/* always over the older of the two: whatever happens on the way, the other is whole */
void v_keep(void) BANKED { u8 *s = st.set; seq++; st.seed = seed; *s++ = level | lev1 << 4; *s++ = first | ((pace ^ 1) << 1 | watch) << 2; *s++ = nolabels; *s++ = light; *s++ = nopoints; *s++ = vowels; *s++ = clk; *s = plies; slotnow ^= 1; put(K_STATE, slotnow, &G); }
u8 v_saved(void) BANKED { return G.n && G.n <= MAXTURNS; }
/* now and then: the clocks, if they have changed */
void keep_clock(void) { if (G.left[0] == ck.left[0] && G.left[1] == ck.left[1]) return; ck.left[0] = G.left[0]; ck.left[1] = G.left[1]; ck.frac[0] = G.frac[0]; ck.frac[1] = G.frac[1]; ck.n = G.n; cknow ^= 1; put(K_CLOCK, cknow, &ck); }
/* a turn whose analysis is all there need not be analyzed again */
u8 keep_known(u8 i) BANKED { const Judge *j = &G.j[i]; const Kept *k; u16 n = 0; u8 c, l = plies; if (!G.t[i].rank) return 0; if (j->how == J_SOLVED) return 1; if (!WATCHED) i &= 0xFE; else if (i >= KEPTS) return 0; c = newer(K_KEPT, i);
  if (c != 2) { place(K_KEPT, i + c); k = (const Kept *)(rp + sizeof(Head)); rRAMB = bank; n = k->n; l = k->plies; rRAMB = 0; } return j->n == n && l == plies; }
/* at the start, before anything is shown. 0: nothing there, and everything is as shipped */
u8 keep_load(void) { u8 i, p, c; const u8 *s = st.set; good(K_STATE, 0); good(K_STATE, 1); c = newer(K_STATE, 0);
  if (c == 2) { for (i = 0; i < 4; i++) { rRAMB = i; memset((u8 *)0xA000, 0, 0x2000); } rRAMB = 0; return 0; }
  slotnow = c; sv(K_STATE, c, &G, SV_GET); gid = hd.gid; seq = hd.seq; seed = st.seed; level = *s++; lev1 = level >> 4; level &= 15; first = *s++; watch = first >> 2; pace = watch >> 1 ^ 1; watch &= 1; first &= 3; nolabels = *s++; light = *s++; nopoints = *s++; vowels = *s++; clk = *s++; plies = *s;
  /* the clocks only run down: the later is the lower */
  if (!G.over) for (i = 0; i < 2; i++) if (sv(K_CLOCK, i, &ck, SV_GET) && hd.gid == gid && ck.n == G.n) for (p = 0; p < 2; p++) if (ck.left[p] < G.left[p]) { G.left[p] = ck.left[p]; G.frac[p] = ck.frac[p]; cknow = i; }
  for (i = 0; i < G.n; i++) if (G.t[i].rank && !(good(K_BEST, i) && hd.gid == gid)) G.t[i].rank = 0;
  for (i = 0; i < MAXTURNS; i++) good(K_KEPT, i); return 1; }
