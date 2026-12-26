/* rom DICT COMMON FROM TO [level level2 [limit]]: the engine's own ROM (tools/rom.py) plays games on the emulated NES, whole turns by its own C and assembly; the twin on this machine plays the same ones beside it, and every turn is compared.
   What a turn takes, from the call to the play on the board, by blanks. Limit: seconds a search may take (then turns that it cut are not compared, the twin follows the ROM) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "engine.h"
#include "game.h"
#include "sim.h"
#define FEW 12
#define FIRSTFEW 4
static int hurry;
#define HURRY hurry
#include "../build/engine_n.c"
#include "nes.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
u8 *wkmem; static u8 *lv8; s16 leaf_at(u32 i) { return (s16)((signed char)lv8[i] * 4); } const u8 *nw; u32 nwplane; u8 nwregions;
static char sn[2000][40]; static int sa[2000], ns; static int sym(const char *s) { int i; for (i = 0; i < ns; i++) if (!strcmp(sn[i], s)) return sa[i]; printf("no %s\n", s); exit(1); }
static u8 *at(const char *s) { return nw0 + sym(s) - 0x6000; }
static void set16(const char *s, int v) { at(s)[0] = v; at(s)[1] = v >> 8; }
static double go(int what) { int64_t t = nes_cycles(nes); extern void nes_seta(NES *, int); nes_seta(nes, what); nes_bench(nes, sym(what ? "t_go" : "t_init")); if (nes_bad(nes) & 15) bad_end(what); return (nes_cycles(nes) - t) / 1789773.; }
static int by(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
static double *C[5]; static int nC[5]; static const char *kn_[5] = {"no blank", "one blank", "two blanks", "one tile in the bag", "bag empty"};
/* SIM=plies,samples[,every]: simulations of the ROM and of the twin beside each other, on every so many turns */
static double *CS[2]; static int nCS[2], simbad, sims; static int ncut_, badcut; static double cutworst; static int nlost; static double lost, worstlost; static int same_;
static void sim_both(int seed, int lv) { static int pl, sm, ev = 7; int i, b, r; if (!getenv("SIM")) return; sscanf(getenv("SIM"), "%d,%d,%d", &pl, &sm, &ev); if (G.n % ev || inbag < 1 || lv) return; if (!CS[0]) CS[0] = malloc(8000000), CS[1] = malloc(8000000); b = rk[0] > 0; at("t_plies")[0] = pl; go(3);
  game_ready(); blanks = 0; nerf = 0; wanted = 9; generate(); sim.plies = pl; sim_start(G.turn, G.score[G.turn] - G.score[1 - G.turn]); for (i = 0; i < ntop; i++) sim_add(&top[i]); sims++;
  for (i = 0; i < sm; i++) { if (i % 3 == 1) { static u8 was[sizeof sim]; double t; u8 *R = nes_ram(nes); memcpy(was, at("sim"), sizeof was); at("cutkeys")[0] = 0x80; R[0x97] = 0x80; t = go(4); if (t > cutworst) cutworst = t; R[0x97] = 0; at("cutkeys")[0] = 0; ncut_++; if (!at("simcut")[0] || memcmp(was, at("sim"), 108 + 18 + 2)) badcut++; at("simcut")[0] = 0; }
    CS[b][nCS[b]++] = go(4); r = sim_step(); if (memcmp(&sim, at("sim"), sizeof sim)) { if (simbad++ < 5) printf("simulation: game %d turn %d sample %d differs, bag %d\n", seed, G.n, i, inbag); break; } } go(5); board_stash(0); game_ready(); }
static int illegal, slowest; static void legal(const Play *p) { u8 sq[7], t[7], n = 0, i; static Play q; if (p->dir > DOWN) return; for (i = 0; i < p->len; i++) if (p->t[i]) { sq[n] = p->sq + i * (p->dir ? 16 : 1); t[n++] = p->t[i]; } i = check_play(sq, t, n, &q); if (i != OK || q.score != p->score || (inbag && q.eq != p->eq)) if (illegal++ < 5) printf("a play that is not right: game turn %d, %d, score %d %d, eq %d %d\n", G.n, i, p->score, q.score, p->eq, q.eq); }
/* CHECK=1: the turn's best play and seven spoiled ones, as if the player had laid them */
extern u8 badword[16]; static int nchk, badchk, nok; static double cchk, wchk;
static void checks(const Play *p) { int i, m, r; u8 sq[7], t[7], n; static Play q; static u8 a[24]; double s; if (!getenv("CHECK") || p->dir > DOWN) return; for (m = 0; m < 8; m++) { n = 0; for (i = 0; i < p->len; i++) if (p->t[i]) { sq[n] = p->sq + i * (p->dir ? 16 : 1); t[n++] = p->t[i]; }
    if (p->dir == DOWN) for (i = 0; i < n; i++) sq[i] = sq[i]; if (m == 1) { u8 x = t[0]; t[0] = t[n - 1]; t[n - 1] = x; } if (m == 2 && n > 1) n--; if (m == 3) sq[n - 1] += 16; if (m == 4) sq[n - 1]++; if (m == 5 && n > 2) { u8 x = t[1]; t[1] = t[2]; t[2] = x; } if (m == 6) for (i = 0; i < n; i++) sq[i] += 16; if (m == 7) for (i = 0; i < n; i++) sq[i]++;
    for (i = 0; i < n; i++) if ((sq[i] & 15) > 14 || sq[i] >> 4 > 14 || let[0][sq[i]]) break; if (i < n) continue;
    memcpy(at("t_sq"), sq, n); memcpy(at("t_tile"), t, n); at("t_num")[0] = n; s = go(6); cchk += s; if (s > wchk) wchk = s; memset(&q, 0, sizeof q); r = check_play(sq, t, n, &q); nchk++; nok += r == OK; nes_play(a, &q);
    if (r != at("t_ret")[0] || (r == OK && memcmp(a, at("t_play"), 24)) || (r == E_WORD && memcmp(badword, at("badword"), 16))) if (badchk++ < 5) printf("check_play: turn %d way %d: %d here, %d there\n", G.n, m, r, at("t_ret")[0]); } }
int main(int c, char **v) { long z; char n[300], l[200]; int i, k, g, lev[2] = {0, 0}, turns = 0, bad = 0, cut = 0, was; double lim = c > 7 ? atof(v[7]) : 0, side[2], worst = 0, all = 0; int games = 0; FILE *f; static u8 im[16 + (1 << 20)]; if (c > 6) { lev[0] = atoi(v[5]); lev[1] = atoi(v[6]); }
  hurry = lim > 0 && lim <= 8; sprintf(n, "build/%s.nw", v[1]); nw = rdf(n, &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; sprintf(n, "build/%s.lv8", v[1]); lv8 = rdf(n, 0); sprintf(n, "%s/build/%s.wk", v[2], v[1]); wkmem = rdf(n, 0);
  sprintf(n, "build/engine_%s.sym", v[1]); f = fopen(n, "r"); while (fgets(l, 200, f)) { char t[8]; if (sscanf(l, "%x %1s %39s", &sa[ns], t, sn[ns]) == 3) ns++; } fclose(f);
  sprintf(n, "build/engine_%s.nes", v[1]); f = fopen(n, "rb"); fread(im, 1, sizeof im, f); fclose(f); nes = nes_new(im, sizeof im); nw0 = nes_wram(nes); go(0); memset(nes_ram(nes) + 0x200, 0xA5, 256); memset(nes_ram(nes) + 0x1A0, 0xA5, 0x50); for (i = 0; i < 5; i++) C[i] = malloc(1000000 * 8);
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { static Play p; static Game *R; u8 *q; set16("t_seed", g + 1); at("t_level")[0] = lev[0]; at("t_level")[1] = lev[1]; at("t_endlim")[0] = 24; at("t_bag")[0] = 4; set16("t_limit", (int)(lim * 60)); set16("t_endticks", (int)(lim * 60)); set16("t_bagticks", (int)(lim ? lim * 60 : 0)); side[0] = side[1] = 0;
    go(1); game_new(g + 1, 0);
    while (!G.over) { double s; int me = G.turn; if (getenv("ONLY")) { static int64_t keep[1 << 20]; static int in; int z = G.nbag > 1 ? 0 : G.nbag ? 1 : 2; if (in) memcpy(prof, keep, sizeof keep); in = z != atoi(getenv("ONLY")); if (in) memcpy(keep, prof, sizeof keep); } game_ready(); nseed = (u16)((g + 1) * 7 + G.n * 257); nerf = lev[G.turn]; k = nerf || inbag > 1 ? rk[0] : inbag ? 3 : 4; if (k < 3 && k > 2) k = 2; was = at("e_short")[0];
      sim_both(g, lev[G.turn]); was = at("e_short")[0]; nseed = (u16)((g + 1) * 7 + G.n * 257); nerf = lev[G.turn];
      { static Play h; blanks = 0; if (getenv("CHECK") && !lim && !nerf) { wanted = 1; generate(); h = top[0]; checks(&h); } }
      s = go(2); side[me] += s; C[k][nC[k]++] = s; turns++; q = at("top") ;
      if (at("e_short")[0] != was || (lim && k > 2)) { cut++; p.eq = 0; if (k < 3 && !nerf) { u8 *t = at("G") + 167 + 35 * (G.n); double d; blanks = 0; wanted = 1; generate(); d = (top[0].eq - (s16)(t[0] | t[1] << 8)) / 8.; nlost++; lost += d; if (d > worstlost) worstlost = d; if (!d) same_++; } } else {
        blanks = 0; if (!nerf && !inbag) { endticks = 0; endgame(0, 24); } else if (!nerf && inbag == 1) onebag(4, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); else { wanted = 1; generate(); } blanks = 0; nerf = 0; p = top[0]; }
      nerf = 0; { static u8 a[24]; u8 *b = at("G") ; int o = 100 + 1 + 54 + 4 + 4 + 4; b += o + 35 * (G.n);  /* the turn it kept */ nes_play(a, &p); if (at("e_short")[0] == was && !(lim && k > 2)) { if (memcmp(a, b, 24)) { if (bad++ < 6) { printf("game %d turn %d, %d blanks, bag %d, level %d: eq %d %d, sq %02x %02x, how %d done %d\n", g, G.n, rk[0], inbag, lev[me], (s16)(b[0] | b[1] << 8), p.eq, b[4], p.sq, at("t_how")[0], at("t_done")[0]); } } }
        p.eq = b[0] | b[1] << 8; p.score = b[2] | b[3] << 8; memcpy(&p.sq, b + 4, 20); if (!lev[me] && inbag > 1) legal(&p); } game_commit(&p); }
    for (i = 0; i < 2; i++) { all += side[i]; if (side[i] > worst) worst = side[i]; } games++; }
  printf("%s, levels %d %d: %d games, %d turns, %d different, %d cut short or on the clock\n", v[1], lev[0], lev[1], games, turns, bad, cut);
  if (nlost) printf("  %d searches cut (bag over 1): %d had the best play, mean loss %.2f points, worst %.2f\n", nlost, same_, lost / nlost, worstlost); if (ncut_) printf("  %d samples stopped by a button at once: %d not as they should be, at most %.3f s\n", ncut_, badcut, cutworst);
  if (nchk) printf("  %d plays laid and judged (%d good), %d different; mean %.3f s, worst %.3f\n", nchk, nok, badchk, cchk / nchk, wchk);
  if (illegal) printf("  %d PLAYS NOT RIGHT\n", illegal); if (sims) printf("  %d simulations, %d different\n", sims, simbad); for (i = 0; i < 2; i++) if (nCS[i]) { double s = 0; for (k = 0; k < nCS[i]; k++) s += CS[i][k]; qsort(CS[i], nCS[i], 8, by); printf("  a sample, %s: %d, mean %.2f s, median %.2f, 95%% %.2f, worst %.2f\n", i ? "blank on the rack" : "no blank there", nCS[i], s / nCS[i], CS[i][nCS[i] / 2], CS[i][nCS[i] * 95 / 100], CS[i][nCS[i] - 1]); }
  for (i = 0; i < 5; i++) if (nC[i]) { double s = 0; for (k = 0; k < nC[i]; k++) s += C[i][k]; qsort(C[i], nC[i], 8, by); printf("  %-20s %5d: mean %6.2f s, median %6.2f, 95%% %6.2f, worst %6.2f\n", kn_[i], nC[i], s / nC[i], C[i][nC[i] / 2], C[i][nC[i] * 95 / 100], C[i][nC[i] - 1]); }
  printf("  a side's whole game: mean %.1f s, worst %.1f\n", all / games / 2, worst); { u8 *r = nes_ram(nes); for (i = 0x200; r[i] == 0xA5; i++) ; printf("  C's stack went down to $%04X", i); for (i = 0x1A0; r[i] == 0xA5; i++) ; printf(", the processor's to $%04X\n", i); f = fopen("build/prof.bin", "wb"); fwrite(prof, 8, 1 << 20, f); fclose(f); } return bad != 0; }
