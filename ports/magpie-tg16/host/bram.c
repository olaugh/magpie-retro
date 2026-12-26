/* bram.c and saves.c on the Mac: a backup RAM with random files of others, whole lives of our file in it (settings changed, games begun, played on, ended), and the power cut at a random byte of a random save, over old records as over new ones.
   After each cut: the files of others whole, the settings the last or the ones just being saved, the game the last state or the one just being saved, never a turn of an older game.   cc -O2 -w -DHOST -Isrc -Icommon -o build/bram host/bram.c */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned char R[2048], W[2048]; static long cut = -1; static int there = 1, others; static long nwr;
#include "../src/bram.c"
#undef put
#define put sput
#define check scheck
#include "../src/saves.c"
#undef put
void br_get(u16 at, void *to, u16 n) { u8 *t = to; while (n--) { *t++ = there ? R[at & 2047] : 255; at++; } }
void br_put(u16 at, const void *f, u16 n) { const u8 *t = f; while (n--) { if (cut && there) { if (at > 2047) { puts("outside"); exit(1); } R[at] = *t; nwr++; } at++; t++; if (cut > 0) cut--; } }
static int fail(const char *s) { puts(s); exit(1); }
static void fill(int k, int most) { int a = 16, i; for (i = 0; i < 2048; i++) R[i] = rand(); memcpy(R, "HUBM\0\210\020\200\0\0\0\0\0\0\0\0", 16); if (rand() & 1) R[5] = 0xA0; while (k--) { int l = 16 + rand() % most, s = 0; if (a + l > 2046) break; R[a] = l; R[a + 1] = l >> 8; R[a + 4] = 0; for (i = 4; i < l; i++) s += R[a + i]; s = -s; R[a + 2] = s; R[a + 3] = s >> 8; a += l; } R[a] = R[a + 1] = 0; R[6] = a; R[7] = 0x80 | a >> 8; others = a; memcpy(W, R, 2048); }
/* the list: files of others as they were; every file's sum right (unless a cut has just been) */
static void list(int sums) { int a = 16, i; if (memcmp(R + 16, W + 16, others - 16)) fail("others hurt"); for (;;) { int n = R[a] | R[a + 1] << 8, s = 0; if (!n) break; if (n < 16 || a + n > 2046) fail("the list is broken"); if (sums) { for (i = 4; i < n; i++) s += R[a + i]; s += R[a + 2] | R[a + 3] << 8; if (s & 65535) fail("a sum is wrong"); } a += n; } if (a < others) fail("a file is lost"); }
typedef struct { u8 set[SV_SET], has, game, head[SV_HEAD], n; Play t[SV_TURNS]; u16 left[SV_TURNS]; } St;
static void rplay(Play *p) { int i, k = 1 + rand() % 7, at; memset(p, 0, sizeof *p); p->sq = rand(); p->dir = rand() % 9 ? rand() & 1 : EXCHANGE; if (p->dir == EXCHANGE) { p->n = k; for (i = 0; i < k; i++) p->t[i] = rand() % 27; return; } p->len = k + rand() % (16 - k); if (p->len > 15) p->len = 15; if (p->len < k) p->len = k; for (i = 0; i < k; ) { at = rand() % p->len; if (!p->t[at]) p->t[at] = 1 + rand() % 26 | (rand() % 9 ? 0 : BLANK), i++; } p->n = k; }
static int is(const St *s) { u8 b[SV_SET], h[SV_HEAD], i, f; Play p; u16 l; i = sv_set_get(b); if (i != s->has || (i && memcmp(b, s->set, SV_SET))) return 0; i = sv_game_get(h); if (kind == 2 && (i != s->game || (i && memcmp(h, s->head, SV_HEAD)))) return 0; if (kind != 2 || !i) return 1;
  for (i = 0; ; i++) { if (!sv_turn_get(i, &p, &l, &f)) break; if (i >= s->n || memcmp(&p.sq, &s->t[i].sq, 20) || l != s->left[i]) return 0; } return i == s->n; }
int main(void) { long t, lives = 0, cuts = 0, was = 0, new_ = 0, none = 0, small = 0, gone = 0, steps = 0, made = 0; static St a, b;
  for (t = 0; t < 4000; t++) { int j; cut = -1; fill(rand() % 5, 1 + rand() % 600); j = sv_begin(); if (!j) { if (memcmp(R, W, 2048) || bram_free() >= SV_SMALL) fail("wrongly refused, or touched"); none++; continue; } if (j == 1) { small++; if (2046 - others >= SV_SIZE + 18) fail("room for more"); } lives++; list(1); memset(&a, 0, sizeof a);
    /* the power goes while the file is made */
    { static u8 k[2048]; int c; memcpy(k, R, 2048); for (c = 0; c < 40; c++) { memcpy(R, W, 2048); nwr = 0; cut = c < 20 ? rand() % 900 : SV_SIZE + rand() % 40; sv_begin(); cut = -1; list(0); cuts++; if (!sv_begin()) made++; else { list(0); if (!is(&a)) fail("made badly"); } } memcpy(R, k, 2048); sv_begin(); }
    for (j = 0; j < 200; j++) { static u8 keep[2048]; int w = rand() % 12, i, c; b = a; if (w == 0) { for (i = 0; i < SV_SET; i++) b.set[i] = rand(); b.has = 1; } else if (w == 1 || !a.game) { for (i = 0; i < SV_HEAD; i++) b.head[i] = rand(); b.game = 1; b.n = 0; } else if (w == 2 && rand() % 3 == 0) b.game = b.n = 0; else if (a.n < SV_TURNS) { rplay(&b.t[b.n]); b.left[b.n++] = rand(); w = 5; } else continue;
      if (kind == 1 && w) continue; if (kind == 2 && !w) ; steps++;
#define DO if (!w) sv_set_put(b.set); else if (b.n && w == 5) sv_turn_put(b.n - 1, &b.t[b.n - 1], b.left[b.n - 1], 7); else if (b.game && b.n == 0) sv_game_new(b.head); else sv_game_none();
      memcpy(keep, R, 2048); for (c = 0; c < 4; c++) { memcpy(R, keep, 2048); sv_begin(); is(&a); cut = rand() % 70; DO cut = -1; cuts++; list(0); if (!sv_begin()) fail("our file is gone"); if (is(&a)) was++; else if (is(&b)) new_++; else if (b.game && !b.n && a.game) { St g = a; g.game = g.n = 0; if (!is(&g)) fail("a mixed game"); gone++; } else fail("neither the last state nor the new one"); }
      memcpy(R, keep, 2048); sv_begin(); is(&a); DO list(1); if (!is(&b)) fail("not read back"); a = b; } }
  there = 0; if (bram_state() != B_NONE || sv_begin()) fail("there is none"); there = 1; memset(R, 7, 2048); if (bram_state() != B_RAW || sv_begin()) fail("not set up, and used"); for (t = 0; t < 2048; t++) if (R[t] != 7) fail("touched");
  for (t = 0; t < 300000; t++) { int i; for (i = 0; i < 2048; i++) R[i] = rand() % 9 ? 0 : rand(); memcpy(R, "HUBM", 4); sv_begin(); }     /* nonsense: must come back and stay inside */
  printf("%d bytes a file, %d without a game. %ld lives, %ld of them without room for a game; %ld times no room at all; %ld saves, %ld power cuts: files of others always whole; %ld times the last state, %ld the new one, %ld times (a new game over an old) no game, never anything else. After a cut while the file was made, %ld times it could not be made again\n", SV_SIZE + 16, SV_SMALL + 16, lives, small, none, steps, cuts, was, new_, gone, made); return 0; }
