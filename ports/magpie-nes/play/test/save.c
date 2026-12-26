/* save ROM SYM FUN SEED CUTS [RAM]: the game played with buttons at random, from battery RAM if given; in the writing of the game, of best plays and of simulations the power goes
   at a random instruction (or just after), and a new machine starts from that battery RAM, everything that is not kept being rubbish.
   The game and the settings must be the new ones, or, if their save was not finished, those before; the best plays of every turn said to be analyzed those that belong to it;
   a simulation whole (the one before or the new one) or none. The clocks may be older, and are only looked at for sense */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../screen/test/n5h.c"
#define GS 2754
#define CK0 2267
#define CK1 2273
#define NF 3
static NES *E; static u8 rom[4 << 20], cut[131072]; typedef struct { u8 g[GS + 8], best[60 * 121], ok; } St; static St was, now, cwas, cnow; static u8 k0[30 * 88], k1[30 * 88], c0[30 * 88], c1[30 * 88]; static int wantk1, cat;
static int A_G, A_set[8], F[NF], B[NF], in = -1, sp0, cnt, at, got, longest[NF], tries[NF], quota; static unsigned rs; static unsigned rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static void grab(NES *n, u8 *o) { memcpy(o, n->wram + A_G - 0x6000, GS); for (int i = 0; i < 8; i++) o[GS + i] = n->wram[A_set[i] - 0x6000]; }
#define KEPT(w) ((w) + 2 * 8192 + 5540)
static void hook(NES *n, u16 pc, u8 a, u8 x, u8 y) { int i; if (n != E) return;
  if (in < 0) { for (i = 0; i < NF; i++) if (pc == F[i] && (n->reg[0x14] & 127) == B[i]) break; if (i == NF) return; in = i; sp0 = n->SP; cnt = 0; tries[i]++;
    if (!i) { was = now; grab(n, now.g); memcpy(now.best, n->wram + 8192, sizeof now.best); now.ok = 1; } memcpy(k0, KEPT(n->wram), sizeof k0);
    at = rnd() % 3 && now.ok ? rnd() % (longest[i] ? longest[i] + 50 : 4000) : 1 << 30; if (rnd() % 4 && !i) at = 1 << 30; if (got) at = 1 << 29; memset(hookat, 1, 65536); return; }
  cnt++; i = n->SP > sp0; if (cnt == at) { memcpy(cut, n->wram, sizeof cut); got = 1 + in; if (i) got += 10; cwas = was; cnow = now; memcpy(c0, k0, sizeof c0); wantk1 = 1; cat = at; } if (i) { memcpy(k1, KEPT(n->wram), sizeof k1); if (wantk1) memcpy(c1, k1, sizeof c1), wantk1 = 0; if (cnt > longest[in]) longest[in] = cnt; if (at == 1 << 30 && now.ok && rnd() % 6 == 0) { memcpy(cut, n->wram, sizeof cut); got = 11 + in; cwas = was; cnow = now; memcpy(c0, k0, sizeof c0); memcpy(c1, k1, sizeof c1); cat = cnt; } in = -1; memset(hookat, 0, 65536); for (i = 0; i < NF; i++) hookat[F[i]] = 1; } }
static int same(const u8 *a, const u8 *b) { if (memcmp(a + GS, b + GS, 8)) return 0; if (!b[162]) return 1; for (int i = 0; i < GS; i++) if (!(i >= CK0 && i < CK1) && a[i] != b[i]) return 0; return 1; }
static int bank(const char *fn, const char *w) { FILE *f = fopen(fn, "r"); int b; unsigned v; char s[200]; while (fscanf(f, "%d %x %199s", &b, &v, s) == 3) if (!strcmp(s, w)) { fclose(f); return b; } printf("no %s\n", w); exit(1); }
int main(int c, char **v) { FILE *f = fopen(v[1], "rb"); int n = fread(rom, 1, sizeof rom, f), i, k; fclose(f); E = nes_new(rom, n); rs = atoi(v[4]) * 2654435761u + 1; int N = atoi(v[5]);
  const char *s[8] = {"level", "first", "nolabels", "light", "nopoints", "vowels", "clk", "plies"}, *fn[NF] = {"v_keep", "best_keep", "v_kept"}; for (i = 0; i < 8; i++) A_set[i] = sym(v[2], s[i]); A_G = sym(v[2], "G");
  for (i = 0; i < NF; i++) { F[i] = sym(v[2], fn[i]); B[i] = bank(v[3], fn[i]); hookat[F[i]] = 1; } if (c > 6) { f = fopen(v[6], "rb"); fread(E->wram, 1, 65536, f); fclose(f); }
  int cuts[NF] = {0}, mid[NF] = {0}, older = 0, newer = 0, bad = 0, ranked = 0, sims = 0, tot = 0, seen = 0; nes_step(E, 150);
  for (long t = 0; tot < N && t < 600000; t++) { int pad = rnd() % 3 ? 0 : 1 << rnd() % 8; if (rnd() % 12 == 0) pad = 128; nes_pad(E, pad); nes_step(E, 2); nes_pad(E, 0); nes_step(E, 1 + rnd() % 4); if (rnd() % 400 == 0) nes_step(E, 1200); if (E->bad) { printf("stopped: %x at %x\n", E->badinfo, E->PC); return 1; }
    if (!got || wantk1) continue; int fin = got > 10; k = (got - 1) % 10; got = 0; tot++; cuts[k]++; mid[k] += !fin;
    NES *m = nes_new(rom, n); for (i = 0; i < 65536; i++) m->wram[i] = rnd() >> 7; memcpy(m->wram + 8192, cut + 8192, 16384); nes_step(m, 250); static u8 g[GS + 8]; grab(m, g); if (m->bad) { bad++; puts("the new machine stopped"); }
    St *q = same(g, cnow.g) ? &cnow : !k && !fin && cwas.ok && same(g, cwas.g) ? &cwas : 0; if (!q) { bad++; int d = 0, z = 0; for (i = GS + 7; i >= 0; i--) if (g[i] != cnow.g[i] && !(i >= CK0 && i < CK1)) d++, z = i; printf("cut %d in %s after %d%s: neither; %d differ, first %d; turns %d/%d\n", tot, fn[k], cat, fin ? " (finished)" : "", d, z, g[162], cnow.g[162]); }
    else { if (q == &cnow) newer++; else older++; if (g[162]) for (i = 0; i < g[162]; i++) if (g[167 + 35 * i + 32]) { u8 *b = m->wram + 8192 + 121 * i, *w = q->best + 121 * i; ranked++; if (b[0] != w[0] || memcmp(b, w, 1 + 24 * w[0])) { bad++; printf("cut %d in %s after %d: best plays of turn %d not whole\n", tot, fn[k], cat, i); } } }
    if (k == 2) for (i = 0; i < 30; i++) { u8 *b = KEPT(m->wram) + 88 * i; if (m->wram[8192 + 0x1D00 + i] != 0xA5 || !(b[84] | b[85])) continue; sims++; if (memcmp(b, c0 + 88 * i, 88) && memcmp(b, c1 + 88 * i, 88)) { bad++; printf("cut %d: simulation %d torn\n", tot, i); } }
    free(m); }
  printf("%d cuts; ", tot); for (i = 0; i < NF; i++) printf("%s %d (%d within, %d instructions long, %d calls), ", fn[i], cuts[i], mid[i], longest[i], tries[i]); printf("the new game %d, the one before %d; best plays looked at %d, simulations %d; wrong %d\n", newer, older, ranked, sims, bad); return bad != 0; }
