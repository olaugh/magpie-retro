/* rom DICT COMMON FROM TO [level level2 [limit]]: the engine's own ROM (tools/rom.py) plays games on the emulated PC Engine, whole turns by its own C and assembly; the twin on this machine plays the same ones beside it, and every turn is compared.
   What a turn takes, from the call to the play on the board, by blanks. Limit: seconds a search may take (then turns that it cut are not compared, the twin follows the ROM) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#ifndef FEW
#define FEW 20
#endif
#include "../build/engine_n.c"
#include "h6eng.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
extern int64_t h6_prof[];
u8 *wkmem; static u8 *lv8; s16 leaf_at(u32 i) { return (s16)((signed char)lv8[i] * 4); } const u8 *nw; u32 nwplane; u8 nwregions;
static char sn[2000][40]; static int sa[2000], ns; static int sym(const char *s) { int i; for (i = 0; i < ns; i++) if (!strcmp(sn[i], s)) return sa[i]; printf("no %s\n", s); exit(1); }
static u8 *at(const char *s) { return wr0 + sym(s) - 0x2000; }
static void set16(const char *s, int v) { at(s)[0] = v; at(s)[1] = v >> 8; }
static double go(int what) { int64_t t = h6_cycles(h6); h6_seta(h6, what); h6_bench(h6, sym(what ? "t_go" : "t_init")); if (h6_bad(h6) & 15) bad_end(what); return (h6_cycles(h6) - t) / 7159090.; }
static int by(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
static double *C[5]; static int nC[5]; static const char *kn_[5] = {"no blank", "one blank", "two blanks", "one tile in the bag", "bag empty"};
/* FEWSIM=n: a blank as n letters in simulations. SIM=plies,samples[,every[,plays]]: simulations of the ROM and of the twin beside each other, on every so many turns. Half of the way it is put into the video RAM, another is begun over it, and it goes on from there.
   Every third sample is first tried with a button that comes at some moment of it */
extern int bag_value(const Play *p, u8 turn, s16 lead, int *pts, int *n);
static double *CS[2], *TS; static int nCS[2], nTS, simbad, sims, nres, badres; static int ncut_, badcut; static double cutworst; static int nlost; static double lost, worstlost; static int same_;
static u8 fs; static int slots, turnbad, nturns_, maxn, maxside; static u32 rs = 12345; static u32 rn(u32 n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs % n; }
static void sim_both(int seed, int lv) { static int pl, sm, ev = 7, np = 6; int i, b, r; double all = 0; if (!getenv("SIM")) return; sscanf(getenv("SIM"), "%d,%d,%d,%d", &pl, &sm, &ev, &np); if (G.n % ev || inbag < 1 || lv) return; if (!CS[0]) CS[0] = malloc(8000000), CS[1] = malloc(8000000), TS = malloc(800000); b = rk[0] > 0; at("t_plies")[0] = pl; at("t_arms")[0] = np; all = go(3); { char *f = getenv("FEWSIM"); fs = f ? atoi(f) : 0; at("blanks")[0] = fs; }
  game_ready(); blanks = 0; nerf = 0; wanted = np; generate(); sim.plies = pl; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); for (i = 0; i < ntop; i++) sim_add(&top[i]); sims++; blanks = fs;
  for (i = 0; i < sm; i++) { double t = 0; int done = 0; if (i % 3 == 1) { static u8 was[sizeof sim]; memcpy(was, at("sim"), sizeof was); at("cutkeys")[0] = 0x80; h6_poke(h6, 1 + rn(120), 0x97, 0x80); t = go(4); { int64_t pc = h6_poked(h6); h6_poke(h6, 0, 0, 0); wr0[0x97] = 0; at("cutkeys")[0] = 0; if (at("simcut")[0]) { double q = (h6_cycles(h6) - pc) / 7159090.; if (q > cutworst) cutworst = q; ncut_++; if (memcmp(was, at("sim"), 108 + 18 + 2)) badcut++; at("simcut")[0] = 0; } else done = 1; } }
    if (!done) t = go(4); all += t; CS[b][nCS[b]++] = t; r = sim_step(); if (memcmp(&sim, at("sim"), sizeof sim)) { if (simbad++ < 5) printf("simulation: game %d turn %d sample %d differs, bag %d\n", seed, G.n, i, inbag); break; }
    if (i == sm / 2 && slots) { static int sl; u16 keep = sim.seed; at("t_n")[0] = sl; go(6); go(5); go(3); go(5); { int q; for (q = 0; q < np; q++) memset(at("sim") + 4 * q, 0xEE, 4), memset(at("sim") + 36 + 4 * q, 0xEE, 4), memset(at("sim") + 72 + 4 * q, 0xEE, 4), memset(at("sim") + 108 + 2 * q, 0xEE, 2); memset(at("sim") + 126, 0xEE, 2); } memset(at("arm"), 0xEE, 24 * np); go(7); at("blanks")[0] = fs; nres++; if (at("t_done")[0] != 1) badres++; sl = (sl + 1) % slots; memcpy(at("sim") + ((u8 *)&sim.seed - (u8 *)&sim), &keep, 2); } }     /* seed: set anew by every sample, but seen in the comparison if the next is stopped */
  if (nTS < 100000) TS[nTS++] = all; blanks = 0; at("blanks")[0] = 0; go(5); board_stash(0); game_ready(); }
static struct { int n, same; double w, p, ww; } late[2];      /* with a limit: one tile in the bag, bag empty: against the twin without one */
static void lateloss(const u8 *b, const Play *best) { Play q; int e = !inbag, m, n, p0, p1; double w = 0, p = 0; q.eq = b[0] | b[1] << 8; q.score = b[2] | b[3] << 8; memcpy(&q.sq, b + 4, 20); late[e].n++; if (same_play(&q, best)) { late[e].same++; return; }
  if (e) { s16 v; endticks = 0; v = endgame(&q, 24); p = v / 8.; if (p < 0) p = 0; } else { s16 ld = G.score[G.turn] - G.score[1 - G.turn]; m = bag_value(best, G.turn, ld, &p0, &n); w = m - bag_value(&q, G.turn, ld, &p1, &n); w = w * 50 / n; p = (double)(p0 - p1) / n; }
  late[e].w += w; late[e].p += p; if (w > late[e].ww) late[e].ww = w; if (e && p > late[e].ww) late[e].ww = p; game_ready(); }
static int illegal, slowest; static void legal(const Play *p) { u8 sq[7], t[7], n = 0, i; static Play q; if (p->dir > DOWN) return; for (i = 0; i < p->len; i++) if (p->t[i]) { sq[n] = p->sq + i * (p->dir ? 16 : 1); t[n++] = p->t[i]; } i = check_play(sq, t, n, &q); if (i != OK || q.score != p->score || (inbag && q.eq != p->eq)) if (illegal++ < 5) printf("a play that is not right: game turn %d, %d, score %d %d, eq %d %d\n", G.n, i, p->score, q.score, p->eq, q.eq); }
int main(int c, char **v) { long z; char n[300], l[200]; int i, k, g, lev[2] = {0, 0}, turns = 0, bad = 0, cut = 0, was; double lim = c > 7 ? atof(v[7]) : 0, side[2], worst = 0, all = 0; int games = 0; FILE *f; static u8 im[1 << 20]; if (c > 6) { lev[0] = atoi(v[5]); lev[1] = atoi(v[6]); }
  sprintf(n, "build/%s.nw", v[1]); nw = rdf(n, &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; sprintf(n, "build/%s.lv8", v[1]); lv8 = rdf(n, 0); sprintf(n, "%s/build/%s.wk", v[2], v[1]); wkmem = rdf(n, 0);
  sprintf(n, "build/engine_%s.sym", v[1]); f = fopen(n, "r"); while (fgets(l, 200, f)) { char t[8]; if (sscanf(l, "%x %1s %39s", &sa[ns], t, sn[ns]) == 3) ns++; } fclose(f);
  sprintf(n, "build/engine_%s.pce", v[1]); f = fopen(n, "rb"); fread(im, 1, sizeof im, f); fclose(f); slots = (0x7300 - 4 * PRES6 - 1024 - 0x4F00) / 87; if (slots < 0) slots = 0; h6 = h6_new(im, sizeof im); wr0 = h6_ram(h6); vr = h6_vram(h6); go(0); h6_live(h6, 1); memset(wr0 + 0x200, 0xA5, 256); memset(wr0 + 0x1A0, 0xA5, 0x50); for (i = 0; i < 5; i++) C[i] = malloc(1000000 * 8);
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { static Play p; static Game *R; u8 *q; set16("t_seed", g + 1); at("t_level")[0] = lev[0]; at("t_level")[1] = lev[1]; at("t_endlim")[0] = 24; at("t_bag")[0] = 4; set16("t_limit", (int)(lim * 60)); set16("t_endticks", (int)(lim * 60)); set16("t_bagticks", (int)(lim ? lim * 60 : 0)); side[0] = side[1] = 0;
    go(1); game_new(g + 1, 0);
    while (!G.over) { double s; int me = G.turn; if (getenv("ONLY")) { static int64_t keep[1 << 20]; static int in; int z = G.nbag > 1 ? 0 : G.nbag ? 1 : 2; if (in) memcpy(h6_prof, keep, sizeof keep); in = z != atoi(getenv("ONLY")); if (in) memcpy(keep, h6_prof, sizeof keep); } game_ready(); nseed = (u16)((g + 1) * 7 + G.n * 257); nerf = lev[G.turn]; k = nerf || inbag > 1 ? rk[0] : inbag ? 3 : 4; if (k < 3 && k > 2) k = 2; was = at("e_short")[0];
      sim_both(g, lev[G.turn]); was = at("e_short")[0]; nseed = (u16)((g + 1) * 7 + G.n * 257); nerf = lev[G.turn];
      s = go(2); side[me] += s; C[k][nC[k]++] = s; turns++; q = at("top"); if (lim && k > 2 && !lev[me]) { static Play z; blanks = 0; if (!inbag) { endticks = 0; endgame(0, 24); } else onebag(4, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); z = top[0]; game_ready(); lateloss(at("G") + 167 + 35 * G.n, &z); }
      if (at("e_short")[0] != was || (lim && k > 2)) { cut++; p.eq = 0; if (k < 3 && !nerf) { u8 *t = at("G") + 167 + 35 * (G.n); double d; blanks = 0; wanted = 1; generate(); d = (top[0].eq - (s16)(t[0] | t[1] << 8)) / 8.; nlost++; lost += d; if (d > worstlost) worstlost = d; if (!d) same_++; } } else {
        blanks = 0; if (!nerf && !inbag) { endticks = 0; endgame(0, 24); } else if (!nerf && inbag == 1) onebag(4, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); else { wanted = 1; generate(); } blanks = 0; nerf = 0; p = top[0]; }
      nerf = 0; { static u8 a[24]; u8 *b = at("G") ; int o = 100 + 1 + 54 + 4 + 4 + 4; b += o + 35 * (G.n);  /* the turn it kept */ h6_play(a, &p); if (at("e_short")[0] == was && !(lim && k > 2)) { if (memcmp(a, b, 24)) { if (bad++ < 6) { printf("game %d turn %d, %d blanks, bag %d, level %d: eq %d %d, sq %02x %02x, how %d done %d\n", g, G.n, rk[0], inbag, lev[me], (s16)(b[0] | b[1] << 8), p.eq, b[4], p.sq, at("t_how")[0], at("t_done")[0]); } } }
        p.eq = b[0] | b[1] << 8; p.score = b[2] | b[3] << 8; memcpy(&p.sq, b + 4, 20); if (!lev[me] && inbag > 1) legal(&p); } game_commit(&p);
      /* the turn goes into the video RAM, with some grade */
      { u8 *j = at("G") + ((u8 *)0 - (u8 *)0); int jo = 167 + 35 * 50 + 4 + 2 + 1, z; u16 x[3] = {rn(1000), rn(4000), rn(8192)}; j += jo + 8 * (G.n - 1); memcpy(j, x, 6); j[6] = rn(8); j[7] = 0; at("G")[167 + 35 * (G.n - 1) + 32] = rn(100); { u16 l = rn(3000); memcpy(at("G") + 167 + 35 * (G.n - 1) + 33, &l, 2); } go(8); } }
    for (i = 0; i < G.n; i++) { at("t_n")[0] = i; go(9); nturns_++; if (memcmp(at("t_turn"), at("G") + 167 + 35 * i, 35) || memcmp(at("t_judge"), at("G") + 1924 + 8 * i, 8)) if (turnbad++ < 3) { int q; printf("turn %d is not as it was put away\n", i); for (q = 0; q < 35; q++) printf("%02x ", at("t_turn")[q]); puts(""); for (q = 0; q < 35; q++) printf("%02x ", at("G")[167 + 35 * i + q]); puts(""); } }
    if (G.n > maxn) maxn = G.n;
    for (i = 0; i < 2; i++) { all += side[i]; if (side[i] > worst) worst = side[i]; } games++; }
  printf("%s, levels %d %d: %d games, %d turns, %d different, %d cut short or on the clock\n", v[1], lev[0], lev[1], games, turns, bad, cut);
  if (nlost) printf("  %d searches cut (bag over 1): %d had the best play, mean loss %.2f points, worst %.2f\n", nlost, same_, lost / nlost, worstlost); if (ncut_) printf("  %d samples stopped by a button at once: %d not as they should be, at most %.3f s\n", ncut_, badcut, cutworst);
  printf("  %d turns put into the video RAM and read back, %d different; the longest game %d turns\n", nturns_, turnbad, maxn);
  if (late[0].n) printf("  one tile in the bag, %d turns: %d the same play, mean loss %.2f %% of winning, %.2f points, worst %.1f %%\n", late[0].n, late[0].same, late[0].w / late[0].n, late[0].p / late[0].n, late[0].ww); if (late[1].n) printf("  bag empty, %d turns: %d the same play, mean loss %.2f points, worst %.1f\n", late[1].n, late[1].same, late[1].p / late[1].n, late[1].ww);
  if (nres) printf("  %d simulations broken off, another begun, and gone on from the video RAM (%d places), %d could not\n", nres, slots, badres); if (nTS) { double s = 0; for (k = 0; k < nTS; k++) s += TS[k]; qsort(TS, nTS, 8, by); printf("  a turn's simulation: %d, mean %.0f s, median %.0f, worst %.0f\n", nTS, s / nTS, TS[nTS / 2], TS[nTS - 1]); }
  if (illegal) printf("  %d PLAYS NOT RIGHT\n", illegal); if (sims) printf("  %d simulations, %d different\n", sims, simbad); for (i = 0; i < 2; i++) if (nCS[i]) { double s = 0; for (k = 0; k < nCS[i]; k++) s += CS[i][k]; qsort(CS[i], nCS[i], 8, by); printf("  a sample, %s: %d, mean %.2f s, median %.2f, 95%% %.2f, worst %.2f\n", i ? "blank on the rack" : "no blank there", nCS[i], s / nCS[i], CS[i][nCS[i] / 2], CS[i][nCS[i] * 95 / 100], CS[i][nCS[i] - 1]); }
  for (i = 0; i < 5; i++) if (nC[i]) { double s = 0; for (k = 0; k < nC[i]; k++) s += C[i][k]; qsort(C[i], nC[i], 8, by); printf("  %-20s %5d: mean %6.2f s, median %6.2f, 95%% %6.2f, worst %6.2f\n", kn_[i], nC[i], s / nC[i], C[i][nC[i] / 2], C[i][nC[i] * 95 / 100], C[i][nC[i] - 1]); }
  printf("  a side's whole game: mean %.1f s, worst %.1f\n", all / games / 2, worst); { u8 *r = wr0; for (i = 0x200; r[i] == 0xA5; i++) ; printf("  C's stack went down to $%04X", i + 0x2000); for (i = 0x1A0; r[i] == 0xA5; i++) ; printf(", the processor's to $%04X\n", i + 0x2000); f = fopen("build/prof.bin", "wb"); fwrite(h6_prof, 8, 1 << 20, f); fclose(f); } return bad != 0; }
