/* asm DICT COMMON FROM TO [WANTED]: games of the twin with itself; every search, exchange .. done by the assembly on the emulated 6502 too, and compared byte for byte. Cycles by blanks */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "engine.h"
extern u8 blanks; static void both_search(void), both_exch(void);
#define RUNS both_search()
#define RUNX both_exch()
#define board_play tw_play
#define board_clear tw_clear
#define rack_set tw_rack
#include "../build/engine_n.c"
#undef board_play
#undef board_clear
#undef rack_set
#include "game.h"
#include "sim.h"
#include "nes.h"
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
u8 *wkmem; static u8 *lv8; s16 leaf_at(u32 i) { return (s16)((signed char)lv8[i] * 4); } const u8 *nw; u32 nwplane; u8 nwregions;
static int ns, bads, nx, badx, game; static double cyc; static double *C[4]; static int nC[4];
static void show(const char *w, const u8 *p) { int i; printf("  %s eq %d score %d sq %02x dir %d len %d n %d:", w, (s16)(p[0] | p[1] << 8), p[2] | p[3] << 8, p[4], p[5], p[6], p[7]); for (i = 0; i < p[6]; i++) printf(" %02x", p[8 + i]); puts(""); }
static void report(const char *w, int r) { static u8 b[24]; int i; printf("%s: game %d turn %d, %d blanks, %d tiles, bag %d, wanted %d, nerf %d: difference %d, %d plays, %d here, thresh %d, %d\n", w, game, G.n, rk[0], nrack, inbag, wanted, nerf, r, nw0[0x6C3], ntop, G16(0x66C7), thresh); for (i = 0; i < ntop && i < 3; i++) { nes_play(b, &top[i]); show("6502", nw0 + 0x500 + 24 * i); show("twin", b); } }
static int nr, badr, np, badp, nw_, badw, nstash, badst, nback; static double cr, cp, cstash, cback, cw;
static void board_same(const char *w, int *bad) { int d, i, k; u8 *b5 = nw0 + 5 * 8192; for (d = 0; d < 2; d++) for (i = 0; i < 256; i++) { u32 s = 0; for (k = 0; k < 4; k++) s |= (u32)b5[k * 512 + d * 256 + i] << (8 * k); if (nw0[d * 256 + i] != let[d][i] || !let[d][i] && (nw0[0x200 + d * 256 + i] != csc[d][i] || csc[d][i] != 255 && s != crs[d][i])) { if ((*bad)++ < 4) printf("%s: game %d turn %d, dir %d sq %02x: tile %x %x, points %d %d, letters %x %x\n", w, game, G.n, d, i, nw0[d * 256 + i], let[d][i], nw0[0x200 + d * 256 + i], csc[d][i], s, crs[d][i]); return; } } if (nw0[0x6C0] != onboard) (*bad)++; }
void board_clear(void) { tw_clear(); if (!nes) return; nes_go(5); board_same("clear", &badp); }
static Play lastp; void board_play(const Play *p) { lastp = *p; tw_play(p); nes_play(nw0 + 0x780, p); cp += nes_go(3); np++; board_same("play", &badp); }
static u8 kl[2][256], kx[2][256], ko; static u32 kr[2][256];
void board_stash(u8 save) { if (save) { memcpy(kl, let, 512); memcpy(kx, csc, 512); memcpy(kr, crs, sizeof kr); ko = onboard; cstash += nes_go(6); nstash++; } else { memcpy(let, kl, 512); memcpy(csc, kx, 512); memcpy(crs, kr, sizeof kr); onboard = ko; cback += nes_go(7); nback++; board_same("back", &badst); } }
static int cmp16(const char *w, int a, const s16 *v, int n) { int i; for (i = 0; i < n; i++) if (G16(a + 2 * i) != v[i]) { if (badr++ < 6) printf("%s: game %d turn %d, number %d: %d, twin %d. %d tiles, bag %d nerf %d\n", w, game, G.n, i, G16(a + 2 * i), v[i], nrack, inbag, nerf); return 1; } return 0; }
void rack_set(const u8 *r) { int i; u32 m; tw_rack(r); memcpy(nw0 + 0x680, rk, 27); memcpy(nw0 + 0x69B, orack, 27); N8(0x66BF, inbag); N8(0x66C1, nerf); cr += nes_go(2); nr++; m = nw0[0x700] | nw0[0x701] << 8 | nw0[0x702] << 16 | nw0[0x703] << 24;
  if (m != rmask || nw0[0x6BD] != nrack || nw0[0x6BE] != full || memcmp(nw0 + 0x6B6, rtile, nrack) || memcmp(nw0 + 0x6E4, lbase, 27) || memcmp(nw0 + 0x6D9, dsum, 9)) if (badr++ < 6) printf("rack: game %d turn %d differs, mask %x %x tiles %d %d\n", game, G.n, m, rmask, nw0[0x6BD], nrack);
  if (!inbag) cmp16("points left", 0x66E2, &out_bonus, 1); else if (!cmp16("leaves", 0x6400, lval, full + 1)) cmp16("best leaves", 0x66C9, bestleave, 8); }
static void words(void) { int i, k; u8 w[16]; const u8 *o = 0; for (i = 0; i < 40; i++) { u32 a = DROOT; int n = 0, l = 2 + rand() % 14, r; memset(w, 0, 16); while (n < 15) { int c = 0; u32 b = a; while (!(ARC(b) & A_END)) b++, c++; b = a + rand() % (c + 1); w[n++] = ARC(b) & 31; if (n >= l && ARC(b) & A_ACC) break; if (!(a = to(b, ARC(b)))) break; } if (rand() % 3 == 0) w[rand() % n] = 1 + rand() % 26; memcpy(nw0 + 0x798, w, 16); N8(0x67A8, n); cw += nes_go(4); r = nes_a(nes) != 0; nw_++; if (r != (word_ok(w, n) != 0)) badw++; } }
static void both_search(void) { int r; nes_top(); ns++;
#ifdef PROF
  static int64_t keep[1 << 20]; int skip = getenv("ONLY") && (inbag ? rk[0] : 3) != atoi(getenv("ONLY")); if (skip) memcpy(keep, prof, sizeof keep); cyc += nes_go(0); if (skip) memcpy(prof, keep, sizeof keep);
#else
  cyc += nes_go(0);
#endif
  search(); if (nerf) return; r = nes_cmp("search"); if (r && bads++ < 5) report("search", r); }
static void both_exch(void) { int r; if (nerf) { exchanges(); return; } nes_top(); nx++; nes_go(1); exchanges(); r = nes_cmp("exchanges"); if (r && badx++ < 5) report("exchanges", r); }
static int by(const void *a, const void *b) { double x = *(double *)a, y = *(double *)b; return x < y ? -1 : x > y; }
int main(int c, char **v) { long z; int ends = c > 6; char n[300]; int w = c > 5 ? atoi(v[5]) : 1, i, k; sprintf(n, "build/%s.nw", v[1]); nw = rdf(n, &z); nwplane = z / 3; nwregions = (nwplane + 65535) >> 16; sprintf(n, "build/%s.lv8", v[1]); lv8 = rdf(n, 0); nes_start(v[1], v[2]); for (i = 0; i < 4; i++) C[i] = malloc(1000000 * 8);
  for (game = atoi(v[3]); game < atoi(v[4]); game++) { game_new(game + 1, 0); while (!G.over) { words(); game_ready(); k = !inbag ? 3 : rk[0]; blanks = rk[0] > 1 ? 12 : 0; wanted = w; cyc = 0; if (ends && !inbag) endgame(0, 24); else if (ends && inbag == 1) onebag(4, G.turn, G.score[G.turn] - G.score[1 - G.turn], 0, 0); else generate(); blanks = 0; if (!ends && G.n % 4 == 0) { board_stash(1); board_play(&top[0]); board_stash(0); } if (k < 4) C[k][nC[k]++] = cyc / 1789773.; game_commit(&top[0]); } }
  printf("%d searches, %d different; %d times the exchanges, %d different\n", ns, bads, nx, badx);
  printf("%d racks, %d different, %.4f s each; %d plays laid, %d different, %.4f s; %d times put aside and back, %d different, %.4f and %.4f s; %d words, %d wrong, %.5f s\n", nr, badr, cr / nr / 1789773, np, badp, cp / np / 1789773, nstash, badst, cstash / nstash / 1789773, cback / nback / 1789773, nw_, badw, cw / nw_ / 1789773);
  for (i = 0; i < 4; i++) if (nC[i]) { double s = 0; for (k = 0; k < nC[i]; k++) s += C[i][k]; qsort(C[i], nC[i], 8, by); printf("%s (%d): mean %.3f s, median %.3f, 95%% %.3f, 99%% %.3f, worst %.3f\n", i == 3 ? "bag empty" : i ? i > 1 ? "two blanks" : "one blank" : "no blank", nC[i], s / nC[i], C[i][nC[i] / 2], C[i][nC[i] * 95 / 100], C[i][nC[i] * 99 / 100], C[i][nC[i] - 1]); }
#ifdef PROF
  { FILE *f = fopen("build/prof.bin", "wb"); fwrite(prof, 8, 1 << 20, f); fclose(f); }
#endif
  return bads || badx || badr || badp || badst || badw; }
