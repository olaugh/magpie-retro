/* sweep: the search turned round, on the host. One pass over the words from front to back does all starting squares of a batch at once: what waits is kept by the place in the
   cartridge it needs next, and children always stand after their parents. Counts what it costs, against the best play the ordinary search finds.
   sweep D68 LVS FROM TO BATCH. Includes the engine, for its tables of squares, bounds and leaves */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include ENGINE
#include "game.h"
#undef LEVELS
static u8 *rdf(const char *n, long *z) { FILE *f = fopen(n, "rb"); long y; u8 *b; if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); y = ftell(f); rewind(f); b = malloc(y); if (fread(b, 1, y, f) != y) exit(1); fclose(f); if (z) *z = y; return b; }
static u8 *lv; u8 *wknow, leaf5 = 1; s16 *leaves; void tr(u32 a) {}
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_rec, n_starts, n_span, n_prearcs, n_crarcs;
s16 leafv(u32 i) { return (s16)(lv[i * 2] << 8 | lv[i * 2 + 1]); }
static u32 nn; static int *ord, *at, *byn; static int no; static long tot;
static int llen(u32 a) { int k = 1; while (!(d68[a] & A_END)) a++, k++; return k; }
static void post(u32 a) { u32 b = a; if (ord[a]) return; ord[a] = 1; for (;; b++) { u32 t = to(b, d68[b]); if (t) post(t); if (d68[b] & A_END) break; } byn[no++] = a; }
typedef struct Wt { struct Wt *next; u32 node; s16 ms, cs; u8 z, q, used, wm, k, l[8]; } Wt;       /* z 255: a beginning on open squares, k tiles l[] */
static Wt **bk; static long pend, peak, vis, arcs; static Wt *fr;
static void push(Wt s) { Wt *p = fr; if (p) fr = p->next; else p = malloc(sizeof *p); int o = ord[s.node]; *p = s; p->next = bk[o]; bk[o] = p; if (++pend > peak) peak = pend; }
static int T; static Sq *SQ[MAXSTART]; static u8 F[MAXSTART], CN[MAXSTART], use[MAXSTART]; static int ns;
static void put_(const Wt *s, u32 a, const St *u, u8 l, s16 v) { Sq *q = SQ[s->z] + s->q; s16 x = q->across; int e, ms = s->ms + v, cs = s->cs, wm = s->wm, i; if (x >= 0) x += v; else x = 0; cs += x; if (q->wbonus) { cs += x; if (q->wbonus == 2) cs += x; wm *= q->wbonus + 1; }
  if ((d68[a] & A_ACC) && !q[1].tile && s->q >= CN[s->z]) { e = cs + u->fin + wm * ms; if (e > T) T = e; }
  if (s->q < 14 && start[s->z].e[s->q + 1] > T) { Wt n = *s; n.node = to(a, d68[a]); if (n.node) { n.ms = ms; n.cs = cs; n.wm = wm; n.q++; n.used = u->used; push(n); } } }
static void doit(const Wt *s) { u32 a = s->node; u8 l, m; vis++; if (s->z != 255) { Sq *q = SQ[s->z] + s->q; const St *t = st68 + s->used; u32 set; if (start[s->z].e[s->q] <= T) return;
    if (q->tile) { l = q->tile & 31; for (;; a++) { arcs++; if ((d68[a] & 31) == l) break; if (d68[a] & A_END) return; } { Wt n = *s; int e; n.ms += q->tpts; if ((d68[a] & A_ACC) && !q[1].tile && s->q >= CN[s->z]) { e = n.cs + t->fin + n.wm * n.ms; if (e > T) T = e; } n.node = to(a, d68[a]); if (n.node && s->q < 14 && start[s->z].e[s->q + 1] > T) { n.q++; push(n); } } return; }
    set = q->set; if (!(t->letters & 1)) set &= t->letters; if (!set) return; for (;; a++) { arcs++; l = d68[a] & 31; if (set & bit[l]) { if ((m = GEN.slot[l] & t->left) != 0) put_(s, a, t + hib(m), l, q->pts[l]); if ((m = GEN.slot[0] & t->left) != 0) put_(s, a, t + hib(m), l | BLANK, 0); } if (d68[a] & A_END) return; } }
  /* a beginning: it goes on for each start whose first crossed square comes now, and as a longer beginning */
  { const St *t = st68 + s->used; u32 lets = 0, w; int z, i; for (w = a;; w++) { lets |= bit[d68[w] & 31]; arcs++; if (d68[w] & A_END) break; } if (!(t->letters & 1)) w = lets & t->letters; else w = lets;
    for (z = 0; z < ns; z++) if (use[z] && F[z] + s->k == CN[z] && (SQ[z][CN[z]].set & lets)) { Wt n = *s; if (start[z].e[CN[z]] <= T) continue; n.z = z; n.q = CN[z]; n.ms = n.cs = 0; n.wm = 1; for (i = 0; i < s->k; i++) { Sq *q = SQ[z] + F[z] + i; if (!(s->l[i] & BLANK)) n.ms += q->pts[s->l[i]]; if (q->wbonus) n.wm *= q->wbonus + 1; } doit(&n); vis--; }
    if (!w || s->k >= 7) return; for (;; a++) { l = d68[a] & 31; if (w & bit[l]) { Wt n = *s; n.node = to(a, d68[a]); n.k++; if (n.node) for (i = 0; i < 2; i++) if ((m = GEN.slot[i ? 0 : l] & t->left) != 0) { n.used = t->used | hib(m); n.l[s->k] = i ? l | BLANK : l; push(n); } } if (d68[a] & A_END) return; } } }
static long io; static int sweeps, maxpend; static void sweep(void) { int o, i, blk = -1, off = 0; Wt r = {0}; long before = vis; sweeps++; r.node = DROOT; r.z = 255; r.k = 0; peak = pend = 0; push(r);
  for (o = ord[DROOT]; o < no && pend; o++) if (bk[o]) { int b = at[o] >> 11, f = at[o] & 2047, L = 2.4 * llen(byn[o]); if (b != blk) { io += 650; blk = b; off = 0; } io += (f > off ? f - off : 0) * 25 + L * 50; off = f + L; while (bk[o]) { Wt *s = bk[o], x = *s; bk[o] = s->next; s->next = fr; fr = s; pend--; doit(&x); } }
  if (peak > maxpend) maxpend = peak; }
/* a position as src/sweep.s wants it at $2000, 12288 bytes; before it blanks, bag, turn, the best play's worth (s16) */
static FILE *dumpf; static int lim; static u32 mask;      /* BLANKS=12: a blank as the 12 likeliest letters and the rack's only */
 static void dump(int bl, const u8 *order, int no_, s16 best) { static u8 b[12288]; s16 h[4] = {bl, inbag, G.n, best}; int i, k, z; memset(b, 0, sizeof b); if (no_ > 200) no_ = 200; b[0] = no_; b[1] = full; b[3] = (0x8000 - 2000) & 255; b[4] = (0x8000 - 2000) >> 8;
  for (i = 0; i < nrack; i++) if (rtile[i]) b[0x20 + rtile[i]] |= 1 << i; else { int l; b[2] |= 1 << i; for (l = 1; l < 27; l++) if (mask & bit[l]) b[0x20 + l] |= 1 << i; } for (i = 0; i < 27; i++) for (k = 0; k < 3; k++) b[0x40 + 32 * k + i] = points[i] * (k + 1);
  for (i = 0; i < 128; i++) { int e = st68[i & full].fin + 0x8000; b[0x100 + i] = e; b[0x180 + i] = e >> 8; }
  for (i = 0; i < 30; i++) if (sqdone[i]) for (k = 0; k < 15; k++) { Sq *q = &sqs[i][k]; u8 *x = b + 0x200 + 16 * i + k; int j; x[0] = q->tile & 31; x[0x200] = q->tile ? q->tpts >> 3 : q->across < 0 ? 255 : q->across >> 3; if (q->tile) continue; x[0x400] = q->wbonus; x[0x600] = q->pts == pt68[1] ? 32 : q->pts == pt68[2] ? 64 : 0; for (j = 0; j < nrack; j++) if (rtile[j] ? (q->set & bit[rtile[j]]) != 0 : (q->set & mask) != 0) x[0x800] |= 1 << j; for (j = 0; j < 4; j++) x[0xA00 + 0x200 * j] = (q->set & mask) >> (8 * j); }
  for (z = 0; z < no_; z++) { int s = order[z]; b[0x1400 + z] = (start[s].sq >> 4) + (start[s].d ? 15 : 0); b[0x1500 + z] = F[s]; b[0x1600 + z] = CN[s]; for (k = 0; k < 15; k++) { int e = k > start[s].last || k < F[s] ? 0 : start[s].e[k] + 0x8000; if (start[s].e[k] < -32000) e = 0; b[0x1700 + 16 * z + k] = e; b[0x1700 + 3200 + 16 * z + k] = e >> 8; } }
  fwrite(h, 2, 4, dumpf); fwrite(b, 1, sizeof b, dumpf); }
int main(int c, char **v) { if (c > 6) dumpf = fopen(v[6], "wb"); u8 *b = rdf(v[1], 0); u32 n = b[1] << 16 | b[2] << 8 | b[3], i; int g, batch = atoi(v[5]); d68 = b + 4; k68 = malloc(n * 2); b += 4 + n + (n & 1); for (i = 0; i < n; i++) k68[i] = b[2 * i] << 8 | b[2 * i + 1]; wrap68 = (n + 65535) & 0xFFFF0000u; lv = rdf(v[2], 0); pre68 = malloc(80000); nn = n;
  ord = calloc(n, 4); byn = malloc(4 * n); at = malloc(4 * n); bk = calloc(n, sizeof *bk); post(DROOT); for (i = 0; i < no / 2; i++) { int x = byn[i]; byn[i] = byn[no - 1 - i]; byn[no - 1 - i] = x; } { double p = 0; for (i = 0; i < no; i++) { ord[byn[i]] = i; at[i] = p; p += 2.4 * llen(byn[i]) * (413. * 1024) / (2.4 * 191153); } fprintf(stderr, "%d lists, %.0f bytes\n", no, p); }
  { static double N[3], IO[3], SW[3], VI[3], AR[3], PK[3], WIO[3], WV[3]; long wrong = 0, V0[3] = {0};
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { static Play p; game_new(g + 1, 0); while (!G.over) { game_ready(); wanted = 1; lim = rk[0] && getenv("BLANKS") ? atoi(getenv("BLANKS")) : 0; blanks = lim; generate(); blanks = 0; mask = lim ? lastallowed : ALL_LETTERS; p = top[0];
      if (onboard && inbag && p.dir <= DOWN) { int bl = rk[0], z, done = 0, left; u8 order[256]; int no_ = 0, bb; ns = 0; 
        /* the starts, best first, out of the engine's buckets */ for (bb = 256; bb--; ) for (z = bucket[bb]; z != 255; z = start[z].next) { order[no_++] = z; if (z >= ns) ns = z + 1; }
        for (z = 0; z < ns; z++) { int k; setline(start[z].d, start[z].sq & 0xF0); SQ[z] = squares(); F[z] = start[z].sq & 15; for (k = F[z]; !SQ[z][k].tile && SQ[z][k].across < 0 && k < 14; k++) ; CN[z] = k; } GEN.lim = 0;
        if (dumpf) dump(bl, order, no_, p.eq);
        T = -2000; sweeps = maxpend = 0; io = vis = arcs = 0; { int pos = 0, B = batch; while (pos < no_) { int any = 0, cnt = 0; memset(use, 0, sizeof use); while (pos < no_ && cnt < B) { z = order[pos++]; if (start[z].e[F[z]] > T) { use[z] = 1; cnt++; any = 1; } } if (any) sweep(); B = batch * 4; } }
        if (T != p.eq) { if (wrong++ < 5) fprintf(stderr, "game %d turn %d: %d, not %d\n", g, G.n, T, p.eq); }
        N[bl]++; IO[bl] += io; SW[bl] += sweeps; VI[bl] += vis; AR[bl] += arcs; PK[bl] += maxpend; if (maxpend > WV[bl]) WV[bl] = maxpend; if (io > WIO[bl]) WIO[bl] = io; }
      game_commit(&p); } }
  for (i = 0; i < 3; i++) if (N[i]) printf("batch %d, blanks %d: %.0f turns, %.1f sweeps, %.0f states, %.0f arcs, waiting at most %.0f (worst %.0f), port %.2f s (worst %.2f)\n", batch, i, N[i], SW[i] / N[i], VI[i] / N[i], AR[i] / N[i], PK[i] / N[i], WV[i], IO[i] / N[i] / 16e6, WIO[i] / 16e6); printf("wrong %ld\n", wrong); } return 0; }
