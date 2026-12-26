/* pos gen|check|time WORDS LVS FROM TO [FILE]: games of the engine with itself. gen (the frozen engine) writes every play and its value; check (engine86) replays them and compares */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "game.h"
u8 *lvsmem; static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); fread(b, 1, y, f); fclose(f); if (z) *z = y; return b; }
#ifdef VARIANT
int poolmode = 4; static s16 *six; static u8 *full_l, *var_l; static s16 *full_s, *var_s; static int var_p;
s16 leave6(const u8 *t, u8 skip) { static u32 c[27][7]; u32 x = 0; int i, j = 0; if (!c[26][6]) for (i = 0; i < 27; i++) for (j = 1; j < 7; j++) { double z = 1; int k; for (k = 0; k < j; k++) z = z * (i + j - 1 - k) / (k + 1); c[i][j] = (u32)(z + .5); } j = 0; for (i = 0; i < 7; i++) if (i != skip) { j++; x += c[t[i]][j]; } return six[x]; }
static void use(int v) { lvsmem = v ? var_l : full_l; six = v ? var_s : full_s; poolmode = v ? var_p : 4; }
#endif
s16 leafv(u32 i) { return (s16)(lvsmem[i * 2] << 8 | lvsmem[i * 2 + 1]); }
#ifdef DAWG
u8 *LP[3]; u16 *PP[3]; u8 regions; extern u32 n_arcs, n_pre, n_test, n_lay, n_score, n_starts, n_span, n_prearcs; extern u16 maxlev[10];
static void words(const char *n) { u8 *b = rdf(n, 0); long p = 2; int r; regions = b[0]; for (r = 0; r < regions; r++) { long k = b[p] | b[p + 1] << 8; if (!k) k = 65536; p += 2; LP[r] = b + p; PP[r] = malloc(k * 2); memcpy(PP[r], b + p + k, k * 2); p += 3 * k; } }
#else
u8 *lexmem; static void words(const char *n) { lexmem = rdf(n, 0); }
#endif
static int openadj(const Play *p) { int i, v = 0; for (i = 0; i < p->len; i++) { int k = (p->sq & 15) + i, l = p->t[i] & 31; if ((k == 2 || k == 6 || k == 8 || k == 12) && (l == 1 || l == 5 || l == 9 || l == 15 || l == 21)) v -= 6; } return v; }
double kc[2],kx[2];
int main(int c, char **v) { int g, a = atoi(v[4]), b = atoi(v[5]), n = 0, bad = 0, w = 0; words(v[2]); lvsmem = rdf(v[3], 0);
#ifdef VARIANT
  { char nm[200]; full_l = lvsmem; sprintf(nm, "%s.six", v[3]); full_s = (s16 *)rdf(nm, 0); var_l = rdf(getenv("VAR"), 0); sprintf(nm, "%s.six", getenv("VAR")); var_s = (s16 *)rdf(nm, 0); var_p = getenv("POOL") ? atoi(getenv("POOL")) : 4; use(1); }
#endif
#ifndef DAWG
  FILE *f = fopen(v[6], "wb"); double st[2] = {0}; int k[2] = {0};
  for (g = a; g < b; g++) { game_new(g + 1, 0); while (!G.over) { game_ready(); wanted = 1; generate(); fwrite(&top[0], sizeof(Play), 1, f); st[!!rk[0]] += steps; k[!!rk[0]]++; n++; game_commit(&top[0]); } } fclose(f); printf("%d positions, gaddag steps a turn: no blank %.0f, blank %.0f\n", n, st[0] / k[0], st[1] / k[1]);
#else
  FILE *f = fopen(v[6], "rb"); Play q; double s[2][8] = {{0}}, m[2][8] = {{0}}; int k[2] = {0}, i, few = getenv("BLANKS") ? atoi(getenv("BLANKS")) : 0; double lost = 0; u16 ml[2][10] = {{0}};
  u32 *cn[8] = {&n_arcs, &n_prearcs, &n_pre, &n_test, &n_lay, &n_score, &n_starts, &n_span}; static const char *nm[8] = {"arcs", "level arcs", "entries", "tests", "tiles laid", "words scored", "starts", "bound steps"};
  FILE *po = getenv("OUT") ? fopen(getenv("OUT"), "wb") : 0, *pi = getenv("PLAYS") ? fopen(getenv("PLAYS"), "rb") : 0; /* write the plays found; or rate another build's */
  FILE *o = c > 7 ? fopen(v[7], "w") : 0;
  for (g = a; g < b; g++) { game_new(g + 1, 0); while (!G.over) { game_ready(); wanted = 1; for (i = 0; i < 8; i++) *cn[i] = 0; memset(maxlev, 0, sizeof maxlev); blanks = getenv("TWO") ? rk[0] > 1 ? atoi(getenv("TWO")) : 0 : few; {  extern u32 cutat; cutat = getenv("CUT") ? atoi(getenv("CUT")) : 0; } generate(); blanks = 0; simcut = 0; if (po) fwrite(&top[0], sizeof(Play), 1, po); if (pi && fread(&top[0], sizeof(Play), 1, pi) != 1) return 1; if (fread(&q, sizeof q, 1, f) != 1) return 1; n++; w = getenv("ONLY2") ? rk[0] > 1 : !!rk[0]; k[w]++; for (i = 0; i < 8; i++) { s[w][i] += *cn[i]; if (*cn[i] > m[w][i]) m[w][i] = *cn[i]; } for (i = 0; i < 10; i++) if (maxlev[i] > ml[w][i]) ml[w][i] = maxlev[i];
      { extern double bcyc,bimp; static double lc; extern double kc[2],kx[2]; kc[w]+=bcyc-lc; {static FILE*cf;if(!cf)cf=fopen(getenv("CYC"),"w");fprintf(cf,"%d %d %.0f %u %u %u %u %u %.0f\n",rk[0],inbag,bcyc-lc,n_arcs,n_prearcs,n_pre,n_test,n_span,bimp>lc?bimp-lc:0.);} if(bcyc-lc>kx[w])kx[w]=bcyc-lc; lc=bcyc; }
      if (o) fprintf(o, "%d %d %d %u %u %u %u %u %u %u %u\n", g, G.n, w, n_arcs, n_prearcs, n_pre, n_test, n_lay, n_score, n_starts, n_span);
#ifdef VARIANT
      { Play x = top[0]; if (x.dir == PASS) x.eq = q.eq; else { s16 a = x.dir == EXCHANGE ? x.eq : (s16)(x.score * 8) + leave_after(&x), b; use(0); game_ready(); b = x.dir == EXCHANGE ? leave_after(&x) : (s16)(x.score * 8) + leave_after(&x); if (!pi) x.eq += b - a; else x.eq = b + (onboard ? 0 : openadj(&x)); use(1); } top[0] = x; }
#endif
      if (top[0].eq != q.eq) { lost += (q.eq - top[0].eq) / 8.; if (!bad++) printf("first difference: game %d turn %d: %d, frozen engine %d\n", g, G.n, top[0].eq, q.eq); } game_commit(&q); } }
  printf("%d positions, %d differ, %.3f points a turn lost\n", n, bad, lost / n); for (w = 0; w < 2; w++) { printf("%s (%d):", w ? "blank" : "no blank", k[w]); for (i = 0; i < 8; i++) printf(" %s %.0f (most %.0f)", nm[i], s[w][i] / k[w], m[w][i]); printf("; largest levels"); for (i = 1; i < 8; i++) printf(" %d", ml[w][i]); puts(""); }
#endif
  { extern double kc[2],kx[2]; extern int bbad,bstarts; printf("6502 walk: no blank %.0f cycles a turn (most %.0f), blank %.0f (%.0f); %d starts, %d wrong\n",kc[0]/k[0],kx[0],kc[1]/k[1],kx[1],bstarts,bbad); }
  return 0; }
