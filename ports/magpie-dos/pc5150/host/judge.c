/* judge PLAYS LEX LVS|LV8 FROM TO ONE TWO WANT FEW END: goes through play86's games with the consoles' own engine (the frozen common/engine.c). Every play must be allowed,
   score what it says and be worth as much as the best the consoles' engine finds; with WANT over 1, the values of all of them must be the same.
   SMALL: the consoles' engine with the leaves of leaves86.h, from the 5150's table */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include "sim.h"
#include "../src/play86.h"
u8 *lexmem, *lvsmem, *lv8; s16 leafv(u32 i) { return lvsmem ? (s16)(lvsmem[i * 2] << 8 | lvsmem[i * 2 + 1]) : (s16)((signed char)lv8[i] * 4); }
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); *z = ftell(f); rewind(f); b = malloc(*z + 65536); fread(b, 1, *z, f); fclose(f); return b; }
u16 v_ticks(void) { return 0; } u8 nerf; u16 nseed; void nerf_start(void) {} s16 nerf_place(const Play *q) { return 0; } void nerf_finish(void) {}
static Setup s; static FILE *f; static int bad, seen[3], ties; static Play q; static int cmpd, diff;
static void wrong(const char *w, const Play *p) { if (bad++ < 5) { int i; printf("game %d turn %d, %d blanks: %s: eq %d score %d sq %02x dir %d len %d n %d ", s.from, G.n, rk[0], w, p->eq, p->score, p->sq, p->dir, p->len, p->n); for (i = 0; i < 16; i++) printf(" %x", p->t[i]); printf("; best %d\n", top[0].eq); } }
#ifdef LAY
#include "lay86.h"
static int layn, layd;
static void lay_judge(void) { static char a[600], b[600]; FILE *m = fmemopen(a, sizeof a, "wb"); long z; lay_all(m); fflush(m); z = ftell(m); fclose(m); if (fread(b, 1, z, f) != z) { puts("too short"); exit(1); } layn += z / sizeof(Laid); if (memcmp(a, b, z)) layd++; }
#else
#define lay_judge()
#endif
static void find(void) { static Play mine; u8 i, n = 0, sq[7], ti[7]; int z; wanted = s.want; z = rk[0] > 2 ? 2 : rk[0]; blanks = z > 1 ? s.few : 0; generate(); blanks = 0; seen[z]++;
  for (i = 0; i < s.want; i++) { Play p; if (fread(&p, sizeof p, 1, f) != 1) { puts("too short"); exit(1); } if (!i) q = p; cmpd++; if (i < ntop ? memcmp(&p, &top[i], sizeof p) : p.len != 255) diff++; if (i >= ntop) { if (p.len != 255) wrong("one too many", &p); continue; }
    if (p.eq != top[i].eq) { wrong("value", &p); continue; } if (p.dir == PASS) { if (top[i].dir != PASS) wrong("pass", &p); continue; } if (p.dir == EXCHANGE) { if (leave_after(&p) != p.eq) wrong("exchange", &p); continue; }
    n = 0; for (z = 0; z < p.len; z++) if (p.t[z]) { sq[n] = p.dir ? p.sq + z * 16 : p.sq + z; ti[n++] = p.t[z]; }
    { static u8 c[27]; memcpy(c, rk, 27); for (z = 0; z < n; z++) if (!c[ti[z] & BLANK ? 0 : ti[z]]--) wrong("tiles", &p); }
    if (n != p.n || check_play(sq, ti, n, &mine) != OK || mine.eq != p.eq || mine.score != p.score || mine.len != p.len || (n > 1 && (mine.dir != p.dir || mine.sq != p.sq || memcmp(mine.t, p.t, 16)))) wrong("not allowed, or scored wrong", &p); if (!i && !same_play(&p, &top[0])) ties++; } }
int main(int c, char **v) { long z; s16 *p = (s16 *)&s; int i, ends = 0, endbad = 0; f = fopen(v[1], "rb"); lexmem = rdf(v[2], &z); lvsmem = rdf(v[3], &z); if (z < 40000) { lv8 = lvsmem; lvsmem = 0; } for (i = 0; i < 7; i++) p[i] = c > 4 + i ? atoi(v[4 + i]) : 0; if (!s.want) s.want = 1;
  for (; s.from < s.to; s.from++) { game_new(s.from + 1, 0); while (!G.over) { if ((s.one && G.n % s.one == 0) || (s.two && G.n % s.two == 1)) { game_ready(); if (s.one && G.n % s.one == 0 && !rk[0] && vary(1)) find(); if (s.two && G.n % s.two == 1 && rk[0] < 2) { game_ready(); if (vary(2)) find(); } }
      game_ready(); find(); lay_judge(); if (s.end && !inbag) { Play e; fread(&e, sizeof e, 1, f); endgame(0, s.end); ends++; if (e.eq != top[0].eq) endbad++; cmpd++; if (memcmp(&e, &top[0], sizeof e)) diff++; q = e; q.eq = q.score * 8; } game_commit(&q); } }
  if (fgetc(f) != EOF) { puts("too long"); bad++; }
#ifdef LAY
  printf("%d plays laid as a person might: %d right, %d a wrong word, %d otherwise wrong; positions where the answers differ: %d\n", layn, lays[OK], lays[E_WORD], layn - lays[OK] - lays[E_WORD], layd); bad += layd;
#endif
  printf("%d positions (%d without a blank, %d with one, %d with two), %d wrong; %d of the best plays are another of the same value", seen[0] + seen[1] + seen[2], seen[0], seen[1], seen[2], bad, ties); if (ends) printf("; %d endgames, %d of another value", ends, endbad); printf("; %d plays compared byte by byte, %d different\n", cmpd, diff); return bad != 0; }
