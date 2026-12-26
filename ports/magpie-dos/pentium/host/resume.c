/* resume DATADIR/: simulations stopped, written to MAGPIE.SIM, read back in a fresh review and gone on with come out as those never stopped, sum by sum; a file that is damaged or of another game is not used */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"
#include "sim.h"
#include "data.h"
#include "wmp.h"
u16 v_ticks(void) { return 0; } void think_tick(void) { } u8 data_stop; u8 you, plies = 2; Summary sum; static Best rb[MAXTURNS]; static Kept kp[MAXTURNS]; Best *best_of(u8 n) { return rb + n; } void v_kept(Kept *k, u8 i, u8 s) { if (s) kp[i] = *k; else *k = kp[i]; } void best_keep(u8 n) { }
u16 had[(MAXTURNS + 1) / 2]; u8 hadplies = 2, passed; const char *const lexlist[2] = {"NWL23", "CSW24"}; const u8 nlex = 2; u8 lex_there(u8 i) { return 1; }
static int who(int i) { return G.turn ^ ((G.n - i) & 1); }
static void rate(void) { int i; for (i = 0; i < G.n; i++) if (who(i) == you) { game_analyze(i, NBEST); rb[i].n = ntop; memcpy(rb[i].p, top, sizeof(Play) * ntop); judge_static(i); } }
static void clear(void) { int i; judge_clear(); memset(had, 0, sizeof had); for (i = 0; i < G.n; i++) G.t[i].rank = 0; }
static void to(int i, int n) { goal = n; judge_run(i); }
int main(int c, char **v) { static Kept a[MAXTURNS]; static Judge ja[MAXTURNS]; static Game g0; int i, game, bad = 0, n = 0; data_dir = v[1]; if (!data_load("NWL23", 1, 0)) return 2; endtry = MAXTOP; endrev = ENDREVIEW;
  for (game = 0; game < 3; game++) { game_new(1000 + game * 77, game & 1); you = game & 1; while (!G.over) { game_ready(); generate(); { Play p = top[G.turn == you && ntop > 2 ? G.n % 3 : 0]; game_commit(&p); } } g0 = G;
    clear(); rate(); for (i = 0; i < G.n; i++) if (who(i) == you && G.j[i].how != J_SOLVED) to(i, 300); memcpy(a, kp, sizeof a); memcpy(ja, G.j, sizeof ja);
    G = g0; clear(); rate(); for (i = 0; i < G.n; i++) if (who(i) == you && G.j[i].how != J_SOLVED) { to(i, 37 + i); had[i >> 1] = 100 + i; } if (!sims_save()) { puts("cannot write"); bad++; }
    memset(kp, 0x5A, sizeof kp); G = g0; clear(); if (!sims_load()) { puts("not read"); bad++; } rate(); for (i = 0; i < G.n; i++) if (who(i) == you && G.j[i].how != J_SOLVED) { if (G.j[i].n != 37 + i || had[i >> 1] != 100 + i) { printf("turn %d: %d samples back\n", i, G.j[i].n); bad++; } to(i, 300); }
    for (i = 0; i < G.n; i++) if (who(i) == you && G.j[i].how != J_SOLVED) { n++; if (memcmp(a[i >> 1].win, kp[i >> 1].win, sizeof a[0].win) || memcmp(a[i >> 1].eq, kp[i >> 1].eq, sizeof a[0].eq) || memcmp(a[i >> 1].util, kp[i >> 1].util, sizeof a[0].util) || memcmp(a[i >> 1].cnt, kp[i >> 1].cnt, sizeof a[0].cnt) || memcmp(&ja[i], &G.j[i], 6)) { printf("game %d turn %d differs\n", game, i); bad++; } }
    { FILE *f = fopen("MAGPIE.SIM", "r+b"); int b; fseek(f, 700, 0); b = fgetc(f); fseek(f, 700, 0); fputc(b ^ 4, f); fclose(f); clear(); if (sims_load()) { puts("a damaged file was taken"); bad++; } fopen("MAGPIE.SIM", "r+b"); f = fopen("MAGPIE.SIM", "r+b"); fseek(f, 700, 0); fputc(b, f); fclose(f); if (!sims_load()) { puts("mended, not read"); bad++; } G.t[0].rack[0] ^= 1; if (sims_load()) { puts("another game's file was taken"); bad++; } } }
  printf("resume: %d simulated turns of 3 games, %d wrong\n", n, bad); return bad != 0; }
