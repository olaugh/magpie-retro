/* twoway: what a second word graph, of the words reversed, saves a move generator. See TWOWAY.md; build.sh builds and runs it.
   twoway DIR train|run FROM TO QUOTA OUT [BACK.g MAXLEN]    games FROM..TO-1 of the frozen engine with itself. DIR holds f.g b.g and est.txt (train writes it)
   Every play is a pair: the square its word starts on and the one it ends on. A run is one walk of one graph along one line: forward from a start,
   as far as the last end wanted; or backward from an end, as far as the first start wanted. A plan is a list of runs that has every pair exactly once.
   The backward walk is the forward one on the line turned round, with the other graph: one piece of code does both. */
#include "engine_count.c"       /* the frozen engine, by count_engine.py: its static data is in reach here */
#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef unsigned long long u64;
u8 nerf; u16 nseed; u8 *lexmem, *lvsmem, *wkmem; u8 ownat; volatile u8 endrev; s16 endgame(Play *p, u8 n) { (void)p; (void)n; return 0; }
/* ---- what is counted ---- */
enum { PARC, LARC, ENT, PNODE, TEST, HIT, HTILE, NODE, TARC, THRU, ARC, LAY, DESC, WORD, REC, RUN, EST, LDESC, NEV };
static const char *evn[NEV] = {"parc","larc","ent","pnode","test","hit","htile","node","tarc","thru","arc","lay","desc","word","rec","run","est","ldesc"};
/* 68000 clocks, arcs in two planes of 1 + 2 bytes; costs.py has them for the other formats, and says where they come from */
static double W[NEV] = {36, 30, 124, 260, 64, 250, 190, 96, 36, 54, 36, 440, 100, 80, 0, 2900, 90, 266};
static double cnt[NEV]; static double *hist;    /* hist: clocks by square, if wanted */
#define EV(e, q, n) (cnt[e] += (n), hist ? (void)(hist[q] += W[e] * (n)) : (void)0)
/* ---- graphs, levels ---- */
typedef struct { u32 node, set; int from; u8 used, t; } Ent;
static u32 *G2[2]; static int maxlen = 15;      /* the longest word the backward graph has */
#ifndef PRES
#define PRES 5400            /* entries of a level table, as magpie-68k/engine has them */
#endif
static Ent *ent[2]; static int lev[2][10], nlev[2], fulln[2]; static double pn[2][3][8];       /* pn: level sizes to expect */
static u8 slot[27], leftn[128]; static u32 letl[128]; static s16 fin2[128];
static u8 hib8(u8 m) { u8 b = 128; while (!(m & b)) b >>= 1; return b; }
static u32 lets(int g, u32 a) { u32 m = 0, w; do { w = G2[g][a++]; m |= bit[w & 31]; EV(LARC, 0, 1); } while (!(w & 0x40)); return m; }
static void rack2(void) { int i, t, n; u8 u; for (t = 0; t < 27; t++) slot[t] = (u8)(((1 << rk[t]) - 1) << lbase[t]);
  for (i = 0; i <= full; i++) { u = full ^ i; n = __builtin_popcount(i); letl[i] = 0; leftn[i] = nrack - n; for (t = 0; t < 27; t++) if (slot[t] & u) letl[i] |= bit[t]; fin2[i] = leave_value(i, n) + (n == 7 ? 400 : 0); }
  for (i = 0; i < 2; i++) { nlev[i] = fulln[i] = 0; lev[i][0] = 0; lev[i][1] = 1; ent[i][0].node = 1; ent[i][0].set = ALL_LETTERS; ent[i][0].used = 0; ent[i][0].from = 0; } }
static int levelup(int g) { int p = lev[g][nlev[g]], e = lev[g][nlev[g] + 1], q = e; Ent *E = ent[g]; double *h = hist; hist = 0;
  for (; p < e; p++) { u32 set = E[p].set & rmask, a, w; u8 u = E[p].used, m; if (!(letl[u] & 1)) set &= letl[u]; if (!set) continue; cnt[PNODE]++;
    for (a = E[p].node; ; a++) { int l, k; w = G2[g][a]; cnt[PARC]++; l = w & 31; if ((set & bit[l]) && w >> 8) { u32 z = lets(g, w >> 8); cnt[LDESC]++; for (k = 0; k < 2; k++) if ((m = slot[k ? 0 : l] & (full ^ u)) != 0) { E[q].node = w >> 8; E[q].set = z; E[q].used = u | hib8(m); E[q].t = k ? l | BLANK : l; E[q].from = p; q++; cnt[ENT]++; } if (q > PRES - 2) { fulln[g] = 1; hist = h; return 0; } }
      if (w & 0x40) break; } }
  nlev[g]++; lev[g][nlev[g] + 1] = q; hist = h; return 1; }
/* ---- a line, as it is and turned round ---- */
typedef struct { u8 tile[18]; u32 set[18]; s16 x[18]; u8 b[18]; } Ln; static Ln ln[2], *l2; static u8 ld, lnr;
static void loadline(u8 d, u8 r) { int i, g; ld = d; lnr = r; memset(ln, 0, sizeof ln); for (g = 0; g < 2; g++) for (i = 0; i < 15; i++) { int q = r << 4 | (g ? 14 - i : i); Ln *l = ln + g + 0; l->tile[i + 1] = let[d][q]; l->set[i + 1] = crs[d][q] & rmask; l->x[i + 1] = csc[d][q] == NOCROSS ? -1 : csc[d][q]; l->b[i + 1] = bon[q]; } }
/* squares are 1 to 15 here, so that 0 and 16 are walls */
static u8 strip2[18]; static int gr, lim, from2; static u32 want2; static const s16 *ubrow; static s16 th2; static int prune;
static u64 hsum; static long hn; static Play best2; static s16 besteq;
static u64 mix(u64 z) { z = (z ^ z >> 30) * 0xbf58476d1ce4e5b9ull; z = (z ^ z >> 27) * 0x94d049bb133111ebull; return z ^ z >> 31; }
static u64 hash(const Play *q) { u64 h = (u64)(u16)q->eq << 48 | (u64)(u16)q->score << 32 | q->sq << 16 | q->dir << 12 | q->len << 4 | q->n; int i; for (i = 0; i < q->len; i++) h = mix(h) + q->t[i]; return mix(h); }
s16 nerf_place(const Play *q) FAR { if (q->dir <= DOWN) { hsum += hash(q); hn++; } return -32000; } void nerf_start(void) FAR {} void nerf_finish(void) FAR {}
static void record2(int q, u8 used, int wm, int ms, int cs) { static Play p; int a, b, i, n = leftn[used] ; s16 sc = ms * wm + cs + (__builtin_popcount(used) == 7 ? 50 : 0), e = (s16)(sc * 8 + fin2[used] - (__builtin_popcount(used) == 7 ? 400 : 0)); (void)n;
  if (prune && e <= th2) return; a = gr ? 16 - q : from2; b = gr ? 16 - from2 : q; n = __builtin_popcount(used); if (n == 1 && ld) for (i = from2; i <= q; i++) if (!l2->tile[i] && l2->x[i] >= 0) return;
  EV(REC, q, 1); p.eq = e; p.score = sc; p.dir = ld; p.sq = (u8)(lnr << 4 | (a - 1)); if (ld) p.sq = SWAP(p.sq); p.len = b - a + 1; p.n = n; for (i = 0; i < p.len; i++) { int s = gr ? q - i : from2 + i; p.t[i] = l2->tile[s] ? 0 : strip2[s]; } for (; i < 16; i++) p.t[i] = 0;
  hsum += hash(&p); hn++; if (e > besteq) { besteq = e; best2 = p; } if (prune) { th2 = e; while (lim && !((want2 >> lim & 1) && ubrow[lim] > th2)) lim--; } }
static void wend(int q, u8 used, int wm, int ms, int cs) { EV(WORD, q, 1); if (want2 >> q & 1) record2(q, used, wm, ms, cs); }
/* statistics for the estimates */
static int training; static double sN[2][3][8][8], sF[2][3][8][8], sL[2][3][8][8], sD[2][3][8][8], sT[2][27], sTf[2][27], sH[2][3][12], sHh[2][3][12], sK[2][3][27], sKh[2][3][27], sP[2][3][8], sPn[2][3][8]; static int blk; static double frac(int g, u32 set);
static void on2(int q, u32 a, u8 used, int wm, int ms, int cs) { const Ln *l = l2; u32 w, s; const u32 *A = G2[gr]; int n = __builtin_popcount(used), len = q - from2 > 7 ? 7 : q - from2; EV(NODE, q, 1);
  while (l->tile[q]) { int t = l->tile[q] & 31; if (training) sT[gr][t]++; for (;; a++) { w = A[a]; EV(TARC, q, 1); if ((w & 31) == t) break; if (w & 0x40) return; } EV(THRU, q, 1); if (!(l->tile[q] & BLANK)) ms += points[t];
    if ((w & 0x20) && !l->tile[q + 1]) wend(q, used, wm, ms, cs); if (q >= lim) return; EV(DESC, q, 1); a = w >> 8; if (!a) return; if (training) sTf[gr][t]++; q++; }
  s = l->set[q]; if (training) { double f = l->x[q] < 0 ? 1 : frac(gr, s); sN[gr][blk][n][len]++; sF[gr][blk][n][len] += f; } if (!(letl[used] & 1)) s &= letl[used]; if (!s) return;
  for (;; a++) { int c, k; u8 m; w = A[a]; EV(ARC, q, 1); c = w & 31; if (s & bit[c]) for (k = 0; k < 2; k++) if ((m = slot[k ? 0 : c] & (full ^ used)) != 0) { int v = k ? 0 : points[c], b = l->b[q], x = l->x[q], c2 = cs, w2 = wm; u8 u = used | hib8(m); if (b == 1) v *= 2; else if (b == 2) v *= 3; if (b == 3) w2 *= 2; else if (b == 4) w2 *= 3; if (x >= 0) c2 += (x + v) * (b == 3 ? 2 : b == 4 ? 3 : 1);
        strip2[q] = k ? c | BLANK : c; EV(LAY, q, 1); if (training) sL[gr][blk][n][len]++; if ((w & 0x20) && !l->tile[q + 1]) wend(q, u, w2, ms + v, c2); if (q < lim) { EV(DESC, q, 1); if (w >> 8) { if (training) sD[gr][blk][n][len]++; on2(q + 1, w >> 8, u, w2, ms + v, c2); } } if (q > lim) return; }
    if (w & 0x40) return; } }
/* a run: graph g (1: the line is turned round) from square s to the ends in want */
static void run2(int g, int s, u32 want, const s16 *ub) { int k = 0, q, i, j, p; u32 w; l2 = ln + g; gr = g; from2 = s; want2 = want; ubrow = ub; for (lim = 15; lim && !((want >> lim & 1) && (!prune || ub[lim] > th2)); lim--) ; if (!lim) return; EV(RUN, s, 1);
  for (q = s; !l2->tile[q] && l2->x[q] < 0 && q < lim && !(!onboard && q == 8); q++) k++;
  while (nlev[g] < k && nlev[g] < 7 && !fulln[g]) if (!levelup(g)) break; j = k < nlev[g] ? k : nlev[g]; q = s + j; w = j < k ? ALL_LETTERS : l2->tile[q] ? bit[l2->tile[q] & 31] : l2->set[q];
  if (training && j == k && k) { int f = l2->tile[q] ? 11 : (int)(frac(g, w) * 9.99); sH[g][blk][f] += lev[g][j + 1] - lev[g][j]; if (f == 11) sK[g][blk][l2->tile[q] & 31] += lev[g][j + 1] - lev[g][j]; }
  for (p = lev[g][j]; p < lev[g][j + 1]; p++) { const Ent *E = ent[g]; int m, wm = 1, ms = 0; EV(TEST, q, 1); if (!(E[p].set & w)) continue; EV(HIT, q, 1); EV(HTILE, q, j); if (training && j == k && k) { sHh[g][blk][l2->tile[q] ? 11 : (int)(frac(g, w) * 9.99)]++; if (l2->tile[q]) sKh[g][blk][l2->tile[q] & 31]++; }
    for (m = p, i = q - 1; i >= s; i--) { int t = E[m].t, b = l2->b[i]; strip2[i] = t; if (!(t & BLANK)) ms += points[t] * (b == 1 ? 2 : b == 2 ? 3 : 1); if (b == 3) wm *= 2; else if (b == 4) wm *= 3; m = E[m].from; }
    on2(q, E[p].node, E[p].used, wm, ms, 0); if (!lim) return; } }
/* ---- pairs: need[s] bits of ends, ub their bounds ---- */
#define NOEQ (-32000)
static u32 need[17]; static s16 ub[17][17], ubb[17][17], keep2[8];
static void keeps(void) { int i; s16 v; for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keep2[i] = v; } if (nrack == 7) keep2[0] += 400; }
static int pairs(void) { int s, i, any, n = 0; setline(ld, (u8)(lnr << 4)); fitline(); for (s = 0; s < 17; s++) { need[s] = 0; for (i = 0; i < 17; i++) ub[s][i] = ubb[s][i] = NOEQ; }
  for (s = 1; s < 16; s++) { Span z; if (ln[0].tile[s - 1]) continue; any = 0; memset(&z, 0, sizeof z); z.w = 1; for (i = s; i < 16; i++) { const Fit *f = FIT + i - 1; if (f->k == Q_TILE) { z.p += f->p; any = 1; } else { if (!f->k || z.n == nrack) break; z.n++; if (f->w > 1) z.w *= f->w; if (f->k == Q_CROSS) { any = 1; z.p += f->p; z.b += f->b; } else { z.m++; if (f->k > Q_FREE) { z.n2++; if (f->k > Q_FREE + 1) z.n3++; } } if (!onboard && i == 8) any = 1; }
      if (any && z.n && i > s && !ln[0].tile[i + 1]) { s16 v = z.p + dsum[z.m] + dsum[z.n2] + dsum[z.n3]; v = ((v * z.w + z.b) << 3) + keep2[nrack - z.n]; need[s] |= 1u << i; ub[s][i] = v; ubb[16 - i][16 - s] = v; n++; } } } return n; }
static u32 col(const u32 *nd, int e) { u32 m = 0; int s; for (s = 1; s < 16; s++) if (nd[s] >> e & 1) m |= 1u << (16 - s); return m; }     /* the starts wanted of end e, as the turned line counts */
/* ---- estimates: clocks of each run by square ---- */
static double rN, rS[3]; static double bl[2][3][8][8], bd[2][3][8][8], pt2[2][27], ph[2][3][12], pk[2][3][27];
static double pf[2][27];       /* how often a list has a letter: in lists 1 to 3 letters down, by random walks (main) */
static double frac(int g, u32 set) { double a = 0, b = 0, c = 0, d = 0; int t; for (t = 1; t < 27; t++) { double f = pf[g][t]; if (rk[t]) { a += f; if (set >> t & 1) b += f; } c += f; if (set >> t & 1) d += f; } return blk ? (b + d / 2) / (a + c / 2) : b / a; }
static double beta = .1;        /* the part of building a level that is laid to the first run that needs it */
static void estimate(int g, int s, int to, double *c) { const Ln *l = ln + g; int k = 0, q, n, i, j; double a, N, up = 0; for (i = 0; i < 17; i++) c[i] = 0; for (q = s; q < 16 && !l->tile[q] && l->x[q] < 0 && !(!onboard && q == 8); q++) k++; if (q > to) return;
  for (j = k; j && (fulln[g] ? j > nlev[g] : j > nlev[g] && pn[g][blk][j > 7 ? 7 : j] > PRES * .9); j--) ;
  for (i = nlev[g] + 1; i <= j; i++) up += 900 * pn[g][blk][i]; N = nlev[g] >= j ? lev[g][j + 1] - lev[g][j] : pn[g][blk][j]; a = j < k ? N : k ? N * (l->tile[q] ? pk[g][blk][l->tile[q] & 31] : ph[g][blk][(int)(frac(g, l->set[q]) * 9.99)]) : 1; n = j; c[q] = 2900 + beta * up + 64 * N + a * (250 + 190 * j); q = s + j;
  for (; q <= to; q++) { int len = q - s > 7 ? 7 : q - s; if (l->tile[q]) { int t = l->tile[q] & 31, f = k == q - s && k && j == k; c[q] += a * (f ? 300 : 340); if (!f) a *= pt2[g][t]; } else { double L; if (n >= nrack) return; L = a * (l->x[q] < 0 ? 1 : frac(g, l->set[q])) * bl[g][blk][n][len]; c[q] += a * 300 + L * 590; a = L * bd[g][blk][n][len]; n++; } } }
/* ---- plans ---- */
typedef struct { u8 g, s; u32 want; } Run; static Run plan[80]; static int np;
static void add(int g, int s, u32 want) { if (want) { plan[np].g = g; plan[np].s = s; plan[np++].want = want; } }
static double cum[2][17][17];   /* clocks of a run of graph g from s as far as square i: by the estimate or by what it took */
static int top_(u32 m) { return 31 - __builtin_clz(m); }
static double price(int g, int s, u32 want) { if (!want) return 0; if (g && maxlen < 15 && top_(want) - s + 1 > maxlen) return 1e12; return cum[g][s][top_(want)]; }
static double wholeline(int g, int doit) { double c = 0; int s; for (s = 1; s < 16; s++) { u32 w = g ? col(need, 16 - s) : need[s]; c += price(g, s, w); if (doit) add(g, s, w); } return c; }
/* walls: the anchors between two walls; anchor a takes every pair about it. The best order and directions for the clocks in cum[], or the greedy choice */
static int an[17], na; static double wb[18][18]; static signed char wa[18][18]; static u8 wg[18][18];
static u32 wallwant(int g, int s, int A, int lo, int hi, const u32 *nd) { u32 m = 0; int i; if (!g) { if (s <= lo || s > A) return 0; for (i = A; i < hi; i++) m |= nd[s] & 1u << i; return m; } { int e = 16 - s; if (e < A || e >= hi) return 0; for (i = lo + 1; i <= A; i++) if (nd[i] >> e & 1) m |= 1u << (16 - i); return m; } }
static double wallcost(int g, int A, int lo, int hi) { double c = 0; int s; for (s = 1; s < 16; s++) c += price(g, s, wallwant(g, s, A, lo, hi, need)); return c; }
static double walls(int i, int j) { int m, g; double best = 1e30; int lo = i ? an[i - 1] : 0, hi = j + 1 < na ? an[j + 1] : 16; if (i > j) return 0; if (wb[i][j + 1] >= 0) return wb[i][j + 1]; for (m = i; m <= j; m++) { double sub = walls(i, m - 1) + walls(m + 1, j); for (g = 0; g < 2; g++) { double c = sub + wallcost(g, an[m], lo, hi); if (c < best) { best = c; wa[i][j + 1] = m; wg[i][j + 1] = g; } } } return wb[i][j + 1] = best; }
static void wallplan(int i, int j) { int m, s, g; int lo = i ? an[i - 1] : 0, hi = j + 1 < na ? an[j + 1] : 16; if (i > j) return; m = wa[i][j + 1]; g = wg[i][j + 1]; for (s = 1; s < 16; s++) add(g, s, wallwant(g, s, an[m], lo, hi, need)); wallplan(i, m - 1); wallplan(m + 1, j); }
static void anchors(void) { int i, j; na = 0; for (i = 1; i < 16; i++) if (!ln[0].tile[i] && (ln[0].x[i] >= 0 || ln[0].tile[i - 1] || ln[0].tile[i + 1] || (!onboard && i == 8))) an[na++] = i; for (i = 0; i < 18; i++) for (j = 0; j < 18; j++) wb[i][j] = -1; }
static void wallgreedy(int i, int j) { int m, g, bm = 0, bg = 0, s; double b = 1e30; int lo = i ? an[i - 1] : 0, hi = j + 1 < na ? an[j + 1] : 16; if (i > j) return; for (m = i; m <= j; m++) for (g = 0; g < 2; g++) { double c = wallcost(g, an[m], lo, hi); if (c < b) { b = c; bm = m; bg = g; } } for (s = 1; s < 16; s++) add(bg, s, wallwant(bg, s, an[bm], lo, hi, need)); wallgreedy(i, bm - 1); wallgreedy(bm + 1, j); }
/* the cheapest cover of the pairs there is: x(s, i) the walk from s reaches square i, y(e, i) likewise backward; every pair (s, e) needs x(s, e) or y(e, s). A least cut */
#define NV (2 * 17 * 17 + 2)
static struct { int to, nx; double c; } ed[8 * NV]; static int hd[NV], ne, dist2[NV], itr[NV];
static void edge(int a, int b, double c) { ed[ne].to = b; ed[ne].c = c; ed[ne].nx = hd[a]; hd[a] = ne++; ed[ne].to = a; ed[ne].c = 0; ed[ne].nx = hd[b]; hd[b] = ne++; }
static double push(int v, int t, double f) { int *i; if (v == t) return f; for (i = &itr[v]; *i >= 0; *i = ed[*i].nx) { int e = *i; if (ed[e].c > 1e-6 && dist2[ed[e].to] == dist2[v] + 1) { double d = push(ed[e].to, t, f < ed[e].c ? f : ed[e].c); if (d > 0) { ed[e].c -= d; ed[e ^ 1].c += d; return d; } } } return 0; }
static double cutplan(const u32 *nd, int doit) { int s, i, S = NV - 2, T = NV - 1, qh, qt; static int qu[NV]; double flow = 0, f; ne = 0; for (i = 0; i < NV; i++) hd[i] = -1;
#define XN(s, i) ((s) * 17 + (i))
#define YN(s, i) (289 + (s) * 17 + (i))
  for (s = 1; s < 16; s++) { u32 w = nd[s], b = col(nd, 16 - s); if (w) for (i = s; i <= top_(w); i++) { edge(S, XN(s, i), cum[0][s][i] - (i > s ? cum[0][s][i - 1] : 0)); if (i < top_(w)) edge(XN(s, i), XN(s, i + 1), 1e15); if (w >> i & 1) edge(XN(s, i), YN(16 - i, 16 - s), 1e15); }
    if (b) for (i = s; i <= top_(b); i++) { double c = cum[1][s][i] - (i > s ? cum[1][s][i - 1] : 0); if (maxlen < 15 && i - s + 1 > maxlen) c = 1e12; edge(YN(s, i), T, c); if (i < top_(b)) edge(YN(s, i + 1), YN(s, i), 1e15); } }
  for (;;) { for (i = 0; i < NV; i++) dist2[i] = -1; qh = qt = 0; qu[qt++] = S; dist2[S] = 0; while (qh < qt) { int v = qu[qh++]; for (i = hd[v]; i >= 0; i = ed[i].nx) if (ed[i].c > 1e-6 && dist2[ed[i].to] < 0) { dist2[ed[i].to] = dist2[v] + 1; qu[qt++] = ed[i].to; } } if (dist2[T] < 0) break; memcpy(itr, hd, sizeof hd); while ((f = push(S, T, 1e18)) > 0) flow += f; }
  /* reached from the source: not walked forward, walked backward */
  if (doit) { u32 bw[17] = {0}; for (s = 1; s < 16; s++) { u32 w = nd[s], x = 0; for (i = s; i < 16; i++) if (w >> i & 1) { if (dist2[XN(s, i)] < 0) x |= 1u << i; else bw[16 - i] |= 1u << (16 - s); } add(0, s, x); } for (s = 1; s < 16; s++) add(1, s, bw[s]); }
  return flow; }
/* ---- plain Appel and Jacobson: every anchor makes its left parts anew ---- */
static double ajn, aja, ajl; static int ajlaid;
static void aj_right(int q, u32 a) { const Ln *l = ln; u32 w, s; const u32 *A = G2[0]; ajn++; while (l->tile[q]) { for (;; a++) { w = A[a]; aja++; if ((w & 31) == (l->tile[q] & 31)) break; if (w & 0x40) return; } a = w >> 8; if (!a) return; q++; } s = l->set[q]; if (!s || q > 15 || ajlaid == nrack) return; for (;; a++) { int c, k; w = A[a]; aja++; c = w & 31; if (s & bit[c]) for (k = 0; k < 2; k++) { int t = k ? 0 : c; if (rk[t]) { ajl++; if (w >> 8) { rk[t]--; ajlaid++; aj_right(q + 1, w >> 8); ajlaid--; rk[t]++; } } } if (w & 0x40) return; } }
static void aj_left(int q, u32 a, int lim) { u32 w; const u32 *A = G2[0]; aj_right(q, a); if (!lim || ajlaid == nrack) return; ajn++; for (;; a++) { int c, k; w = A[a]; aja++; c = w & 31; if ((rmask & bit[c]) && w >> 8) for (k = 0; k < 2; k++) { int t = k ? 0 : c; if (rk[t]) { ajl++; rk[t]--; ajlaid++; aj_left(q, w >> 8, lim - 1); ajlaid--; rk[t]++; } } if (w & 0x40) return; } }
static void aj(void) { int d, r, c, k, x, i; ajn = aja = ajl = 0; ajlaid = 0; for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { loadline(d, r); anchors(); k = 0; for (c = 1, i = 0; c < 16; c++) { if (ln[0].tile[c]) { k = 0; continue; } if (i >= na || an[i] != c) { k++; continue; } i++; if (ln[0].tile[c - 1]) { u32 a = 1, w = 0; for (x = c - 1; ln[0].tile[x - 1]; x--) ; for (; x < c && a; x++) { for (;; a++) { w = G2[0][a]; aja++; if ((w & 31) == (ln[0].tile[x] & 31)) break; if (w & 0x40) { w = 0; break; } } a = w >> 8; } if (a) aj_right(c, a); } else aj_left(c, 1, k); k = 0; } } }
/* ---- cross checks: arcs looked at by each way, and that both agree with the engine ---- */
static double xc[8], xbad, xarc; static int xway;
static u32 xarcf(int g, u32 a, u8 l, u8 *acc) { u32 w; *acc = 0; if (a) for (;; a++) { w = G2[g][a]; xarc++; if ((w & 31) == l) { *acc = w >> 5 & 1; return w >> 8; } if (w & 0x40) break; } return 0; }
/* walk m tiles from one side, then try every letter there against the tiles beyond the hole */
static u32 xfit(int g, const u8 *near_, int m, const u8 *far_, int k) { u32 n = 1, w, set = 0; u8 acc; int i; for (i = 0; i < m; i++) { n = xarcf(g, n, near_[i] & 31, &acc); if (!n) return 0; } for (;; n++) { u32 c; w = G2[g][n]; xarc++; acc = w >> 5 & 1; c = w >> 8; if (k) { acc = 0; for (i = 0; i < k; i++) { c = xarcf(g, c, far_[i] & 31, &acc); if (!c && i + 1 < k) { acc = 0; break; } } } if (acc) set |= bit[w & 31]; if (w & 0x40) return set; } }
static void xhook(const u8 *p, u8 a, u8 j, u8 b, u32 set) { u8 L_[16], R_[16]; int m = 0, k = 0, i; double f, r; for (i = j - 1; i >= a; i--) L_[m++] = p[i]; for (i = j + 1; i <= b; i++) R_[k++] = p[i]; { u8 Z[16]; for (i = 0; i < m; i++) Z[i] = L_[m - 1 - i]; xarc = 0; if (xfit(0, Z, m, R_, k) != set) xbad++; f = xarc; } xarc = 0; if (maxlen >= 15 && xfit(1, R_ + 0, 0, L_, 0) + 1) { u8 Z[16]; for (i = 0; i < k; i++) Z[i] = R_[k - 1 - i]; xarc = 0; if (xfit(1, Z, k, L_, m) != set) xbad++; } r = xarc;
  xc[0]++; xc[1] += f; if (!m) { xc[2]++; xc[3] += f; xc[4] += r; } else if (k) { xc[5]++; xc[6] += f; } xc[7] += f < r ? f : r; }
/* ---- one position ---- */
enum { F_FULL, B_FULL, L_EST, L_HIND, W_GREEDY, W_EST, W_HIND, C_EST, C_HIND, PF, PB, PL, PP, PF_T, PL_T, PW_T, PC_T, PPS, PWL, PCL, PPO, NSCH };
static const char *schn[NSCH] = {"forward only","backward only","line, estimated","line, hindsight","anchor walls, greedy","anchor walls, best by estimate","anchor walls, hindsight","pairs, best by estimate","pairs, hindsight",
  "bounds: forward","bounds: backward","bounds: line","bounds: run by run","bounds, best known: forward","bounds, best known: line","bounds, best known: walls","bounds, best known: pairs","bounds: run by run, share","bounds: line planned when reached, walls","bounds: line planned when reached, pairs","bounds: run by run, true costs"};
static double res[NSCH][NEV]; static u64 fh; static long fn; static long bad, npos;
static void clear(void) { memset(cnt, 0, sizeof cnt); hsum = 0; hn = 0; besteq = NOEQ; nlev[0] = nlev[1] = fulln[0] = fulln[1] = 0; }
static double tru[2][15][17][17]; static double (*true_)[2][17][17]; /* clocks of every full run: by line */
static double trueall[30][2][17][17], estall[30][2][17][17];
static void doplan(const u32 *nd) { int i; for (i = 0; i < np; i++) run2(plan[i].g, plan[i].s, plan[i].want, plan[i].g ? ubb[plan[i].s] : ub[plan[i].s]); np = 0; (void)nd; }
static int sizes[2][8]; static double alpha = 1, margin = .5;
static void estline(void) { int s, i, g; for (g = 0; g < 2; g++) for (s = 1; s < 16; s++) { u32 w = g ? col(need, 16 - s) : need[s]; double c = 0; if (!w) continue; estimate(g, s, top_(w), cum[g][s]); for (i = 0; i < 17; i++) { c += cum[g][s][i]; cum[g][s][i] = c; } cnt[EST] += top_(w) - s + 1; } }
static void fullset(int sch) { int d, r; prune = 0; hist = 0; clear(); for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { int n = d * 15 + r; loadline(d, r); if (!pairs()) continue; np = 0; if (sch == L_EST || sch == W_GREEDY || sch == W_EST || sch == C_EST) { estline(); } else memcpy(cum, trueall[n], sizeof cum);
    switch (sch) { case F_FULL: wholeline(0, 1); break; case B_FULL: wholeline(1, 1); break; case L_EST: case L_HIND: wholeline(wholeline(1, 0) < wholeline(0, 0), 1); break; case W_GREEDY: anchors(); wallgreedy(0, na - 1); break; case W_EST: case W_HIND: anchors(); walls(0, na - 1); wallplan(0, na - 1); break; case C_EST: case C_HIND: cutplan(need, 1); break; } doplan(need); }
  memcpy(res[sch], cnt, sizeof cnt); if (hsum != fh || hn != fn) { if (bad++ < 5) printf("scheme %s: %ld plays, engine %ld\n", schn[sch], hn, fn); } }
/* with bounds: every line's pairs, best first */
static u32 nd2[30][17]; static s16 ub2[30][17][17], ubb2[30][17][17]; static Ln lnall[30][2]; static u8 useg[30];
static void toline(int n) { ld = n / 15; lnr = n % 15; memcpy(ln, lnall[n], sizeof ln); memcpy(ub, ub2[n], sizeof ub); memcpy(ubb, ubb2[n], sizeof ubb); }
static s16 keyrun(int n, int g, int s, u32 *w) { u32 a = g ? col(nd2[n], 16 - s) : nd2[n][s], m = 0; int i; s16 k = NOEQ; const s16 *u = g ? ubb2[n][s] : ub2[n][s]; for (i = 1; i < 16; i++) if ((a >> i & 1) && u[i] > th2) { m |= 1u << i; if (u[i] > k) k = u[i]; } *w = m; return k; }
static void clr(int n, int g, int s) { int i; if (!g) nd2[n][s] = 0; else for (i = 1; i < 16; i++) if (16 - s - i + 1 <= maxlen) nd2[n][i] &= ~(1u << (16 - s)); }
static s16 startth, eeq2; static double pairw(const double (*c)[17], int g, int s, u32 w) { (void)g; return c[s][top_(w)]; }
static void bounded(int sch) { int n, s, g; prune = 1; hist = 0; clear(); th2 = startth; for (n = 0; n < 30; n++) { ld = n / 15; lnr = n % 15; loadline(ld, lnr); pairs(); memcpy(nd2[n], need, sizeof need); }
  if (sch == PL) { for (n = 0; n < 30; n++) { double c[2] = {0, 0}; toline(n); memcpy(need, nd2[n], sizeof need); { int any = 0; for (s = 1; s < 16; s++) any |= need[s]; if (!any) continue; } estline(); useg[n] = wholeline(1, 0) < wholeline(0, 0); (void)c; } }
  for (;;) { int bn = -1, bs = 0; s16 bk = th2; u32 w, bw = 0; g = 0; for (n = 0; n < 30; n++) { int gg = sch == PB ? 1 : sch == PL ? useg[n] : 0; for (s = 1; s < 16; s++) { s16 k = keyrun(n, gg, s, &w); if (k > bk) { bk = k; bn = n; bs = s; bw = w; g = gg; } } } if (bn < 0) break; toline(bn);
    if (sch == PP || sch == PPS || sch == PPO) { int e, i; u32 w2; double cf[17], cb[17], a = 0, b = 0; for (e = 1; !(bw >> e & 1) || ub2[bn][bs][e] != bk; e++) ; s = 16 - e; keyrun(bn, 1, s, &w2); if (e - bs + 1 > maxlen) goto forward; if (maxlen < 15) w2 &= (1u << (s + maxlen)) - 1; estimate(0, bs, top_(bw), cf); estimate(1, s, top_(w2), cb); cnt[EST] += top_(bw) - bs + 1 + top_(w2) - s + 1; for (i = 0; i < 17; i++) a += cf[i], b += cb[i]; if (sch == PPO) { a = trueall[bn][0][bs][top_(bw)]; b = trueall[bn][1][s][top_(w2)]; } if (sch >= PPS) { a /= 1 + alpha * (__builtin_popcount(bw) - 1); b /= 1 + alpha * (__builtin_popcount(w2) - 1); } if (b < a * margin) { g = 1; bs = s; bw = w2; } forward:; }
    run2(g, bs, bw, g ? ubb[bs] : ub[bs]); clr(bn, g, bs); }
  memcpy(res[sch], cnt, sizeof cnt); }
/* the line with the best pair, planned as a whole against the level to beat as it is then */
static void planned(int sch) { int n, s, g, i; prune = 1; hist = 0; clear(); th2 = startth; for (n = 0; n < 30; n++) { loadline(n / 15, n % 15); pairs(); memcpy(nd2[n], need, sizeof need); }
  for (;;) { int bn = -1; s16 bk = th2; Run pl[80]; int m, done; u32 w; for (n = 0; n < 30; n++) for (s = 1; s < 16; s++) { s16 k = keyrun(n, 0, s, &w); if (k > bk) { bk = k; bn = n; } } if (bn < 0) break; toline(bn); for (s = 1; s < 16; s++) { keyrun(bn, 0, s, &w); need[s] = w; } estline(); np = 0; if (sch == PWL) { anchors(); wallgreedy(0, na - 1); } else cutplan(need, 1); m = np; np = 0; memcpy(pl, plan, sizeof pl);
    /* its runs, the best bound first */
    for (done = 0; done < m; done++) { int b = -1; s16 bb = NOEQ; for (i = 0; i < m; i++) if (pl[i].want) { const s16 *u = pl[i].g ? ubb[pl[i].s] : ub[pl[i].s]; s16 k = NOEQ; int e; for (e = 1; e < 16; e++) if ((pl[i].want >> e & 1) && u[e] > k) k = u[e]; if (k > bb) { bb = k; b = i; } } run2(pl[b].g, pl[b].s, pl[b].want, pl[b].g ? ubb[pl[b].s] : ub[pl[b].s]); pl[b].want = 0; } for (s = 0; s < 17; s++) nd2[bn][s] = 0; }
  if (th2 != eeq2) { if (bad++ < 5) printf("scheme %s: best %d, engine %d\n", schn[sch], th2, eeq2); } memcpy(res[sch], cnt, sizeof cnt); }
static void known(int sch, s16 t) { int n, s, i; prune = 1; hist = 0; clear(); th2 = t; for (n = 0; n < 30; n++) { int any = 0; ld = n / 15; lnr = n % 15; loadline(ld, lnr); pairs(); for (s = 1; s < 16; s++) { for (i = 1; i < 16; i++) if (ub[s][i] <= t) need[s] &= ~(1u << i); any |= need[s]; } if (!any) continue; memcpy(cum, trueall[n], sizeof cum); np = 0;
    if (sch == PF_T) wholeline(0, 1); else if (sch == PL_T) wholeline(wholeline(1, 0) < wholeline(0, 0), 1); else if (sch == PW_T) { anchors(); walls(0, na - 1); wallplan(0, na - 1); } else cutplan(need, 1); doplan(need); } memcpy(res[sch], cnt, sizeof cnt); }
static double gd[2][5]; /* the GADDAG: arcs, nodes, lays, plays, through */
static void position(FILE *o, int game, int full_too, int cell) { int n, g, s, i, sch; Play eb; s16 eeq; blk = rk[0]; npos++;
  steps = g_lay = g_node = g_thru = 0; wanted = 1; generate(); eb = top[0]; eeq = top[0].dir <= DOWN ? top[0].eq : NOEQ; gd[1][0] = steps; gd[1][1] = g_node; gd[1][2] = g_lay; gd[1][3] = plays_seen; gd[1][4] = g_thru;
  { s16 v = NOEQ; if (inbag >= 7) for (i = 1; i <= full; i++) if (lval[i] > v) v = lval[i]; startth = v; eeq2 = eeq > v ? eeq : v; }       /* exchanges come first in the engine: their value is the level to beat */
  rack2(); keeps();
  for (n = 0; n < 30; n++) { loadline(n / 15, n % 15); memcpy(lnall[n], ln, sizeof ln); pairs(); memcpy(ub2[n], ub, sizeof ub); memcpy(ubb2[n], ubb, sizeof ubb); }
  /* the whole set, by the engine; its values as nerf has them, no peg_value */
  { s16 save[128]; memcpy(save, fin2, sizeof save); hsum = 0; hn = 0; nerf = 1; steps = g_lay = g_node = g_thru = 0; generate(); gd[0][0] = steps; gd[0][1] = g_node; gd[0][2] = g_lay; gd[0][3] = plays_seen; gd[0][4] = g_thru; fh = hsum; fn = hn; for (i = 0; i <= full; i++) fin2[i] = leave_value(i, __builtin_popcount(i)) + (__builtin_popcount(i) == 7 ? 400 : 0); nerf = 0;
    /* every run alone, for its clocks by square */
    prune = 0; clear(); memset(trueall, 0, sizeof trueall); { static double h[17]; for (n = 0; n < 30; n++) { loadline(n / 15, n % 15); if (!pairs()) continue; for (g = 0; g < 2; g++) for (s = 1; s < 16; s++) { u32 w = g ? col(need, 16 - s) : need[s]; double c = 0; if (!w) continue; memset(h, 0, sizeof h); hist = h; run2(g, s, w, 0); hist = 0; for (i = 0; i < 17; i++) { c += h[i]; trueall[n][g][s][i] = c; } } } }
    for (g = 0; g < 2; g++) for (i = 1; i < 8; i++) { sizes[g][i] = i <= nlev[g] ? lev[g][i + 1] - lev[g][i] : 0; if (training && i <= nlev[g]) { sP[g][blk][i] += sizes[g][i]; sPn[g][blk][i]++; } }
    if (training) { memcpy(fin2, save, sizeof save); return; }
    if (full_too) for (sch = 0; sch <= C_HIND; sch++) if (maxlen >= 15 || sch == F_FULL || sch == C_HIND) fullset(sch); aj(); memcpy(fin2, save, sizeof save); }
  for (sch = PF; sch < NSCH; sch++) { if (sch >= PF_T && sch <= PC_T) known(sch, (s16)((eeq > startth ? eeq : startth) - 1)); else { if (maxlen < 15 && (sch == PB || sch == PL)) continue; if (sch == PWL || sch == PCL) { planned(sch); continue; } bounded(sch); } if ((sch < PF_T || sch == PPS) && (th2 != (eeq > startth ? eeq : startth))) { if (bad++ < 5) printf("scheme %s: best %d, engine %d (exchange %d)\n", schn[sch], th2, eeq, startth); } }
  if (o) { fprintf(o, "P %d %d %d %d %d %d %ld\n", game, G.n, inbag, onboard, blk, cell, fn); for (sch = 0; sch < NSCH; sch++) { fprintf(o, "S %d", sch); for (i = 0; i < NEV; i++) fprintf(o, " %.0f", res[sch][i]); fprintf(o, "\n"); } fprintf(o, "A %.0f %.0f %.0f\nG", aja, ajn, ajl); for (g = 0; g < 2; g++) for (i = 0; i < 5; i++) fprintf(o, " %.0f", gd[g][i]); fprintf(o, "\nL"); for (g = 0; g < 2; g++) for (i = 1; i < 8; i++) fprintf(o, " %d", sizes[g][i]); fprintf(o, "\n"); }
  (void)eb; }
static u8 *rdf(const char *d, const char *e) { char n[300]; long z; u8 *b; FILE *f; sprintf(n, "%s/%s", d, e); f = fopen(n, "rb"); if (!f) { perror(n); exit(1); } fseek(f, 0, SEEK_END); z = ftell(f); rewind(f); b = malloc(z + 1); fread(b, 1, z, f); b[z] = 0; fclose(f); return b; }
static double rat(double a, double b, double d) { return b > 0 ? a / b : d; }
int main(int c, char **v) { int g, i, j, k, m, quota = atoi(v[5]), have[9] = {0}; long seen[9] = {0}; FILE *o; char n[300]; training = !strcmp(v[2], "train"); if (getenv("ALPHA")) alpha = atof(getenv("ALPHA")); if (getenv("MARGIN")) margin = atof(getenv("MARGIN")); if (getenv("BETA")) beta = atof(getenv("BETA"));
  lexmem = rdf(BUILD, "CSW24.gen.lex"); lvsmem = rdf(BUILD, "CSW24.gen.lvs"); G2[0] = (u32 *)rdf(v[1], "f.g") + 1; G2[1] = (u32 *)rdf(v[1], c > 7 ? v[7] : "b.g") + 1; if (c > 8) maxlen = atoi(v[8]); ent[0] = malloc((PRES + 600) * sizeof(Ent)); ent[1] = malloc((PRES + 600) * sizeof(Ent));
  sprintf(n, "%s/est.txt", v[1]); if (!training) { char *p = (char *)rdf(v[1], "est.txt"); 
#define GET(x) x = strtod(p, &p)
    for (g = 0; g < 2; g++) { for (i = 0; i < 27; i++) GET(pt2[g][i]); for (i = 0; i < 3; i++) { for (j = 0; j < 27; j++) GET(pk[g][i][j]); for (j = 0; j < 12; j++) GET(ph[g][i][j]); for (j = 0; j < 8; j++) GET(pn[g][i][j]); for (j = 0; j < 8; j++) for (k = 0; k < 8; k++) { GET(bl[g][i][j][k]); GET(bd[g][i][j][k]); } } } }
  for (g = 0; g < 2; g++) { u32 w, a, z = 1; int t; double tot = 0; for (t = 0; t < 27; t++) pf[g][t] = 0; for (i = 0; i < 200000; i++) { a = 1; for (j = 0; j < 4 && a; j++) { u32 b = a, n_ = 0; do { w = G2[g][b++]; if (j) pf[g][w & 31]++; n_++; } while (!(w & 0x40)); if (j) tot++; z ^= z << 13; z ^= z >> 17; z ^= z << 5; a = G2[g][a + z % n_] >> 8; } } for (t = 0; t < 27; t++) pf[g][t] /= tot; }
  o = fopen(v[6], "w"); if (!o) return 1; cross_hook = maxlen >= 15 ? xhook : 0; 
  for (g = atoi(v[3]); g < atoi(v[4]); g++) { game_new(g + 1, 0); while (!G.over) { static Play p; static u8 r[27]; game_ready(); wanted = 1; generate(); p = top[0]; 
      if (onboard) { int cell = (inbag > 58 ? 0 : inbag > 20 ? 1 : 2) * 3 + rk[0]; seen[cell]++; if (have[cell] < quota) { cross_hook = 0; have[cell]++; memcpy(r, rk, 27); position(o, g, 1, cell); game_ready(); cross_hook = maxlen >= 15 ? xhook : 0; } }
      game_commit(&p); } }
  if (training) { FILE *f = fopen(n, "w"); for (g = 0; g < 2; g++) { for (i = 0; i < 27; i++) fprintf(f, "%.4f ", rat(sTf[g][i], sT[g][i], 0)); for (i = 0; i < 3; i++) { for (j = 0; j < 27; j++) fprintf(f, "%.4f ", rat(sKh[g][i][j], sK[g][i][j], .05)); for (j = 0; j < 12; j++) fprintf(f, "%.4f ", rat(sHh[g][i][j], sH[g][i][j], j == 11 ? .4 : j / 10.)); for (j = 0; j < 8; j++) fprintf(f, "%.1f ", j ? rat(sP[g][i][j], sPn[g][i][j], PRES) : 1); for (j = 0; j < 8; j++) for (k = 0; k < 8; k++) fprintf(f, "%.4f %.4f ", rat(sL[g][i][j][k], sF[g][i][j][k], .5), rat(sD[g][i][j][k], sL[g][i][j][k], .5)); fprintf(f, "\n"); } } fclose(f); }
  fprintf(o, "N"); for (i = 0; i < 9; i++) fprintf(o, " %ld", seen[i]); fprintf(o, "\nX"); for (i = 0; i < 8; i++) fprintf(o, " %.0f", xc[i]); fprintf(o, "\n"); fclose(o); m = 0; for (i = 0; i < 9; i++) m += have[i];
  printf("%d positions (", m); for (i = 0; i < 9; i++) printf("%d ", have[i]); printf("), %ld wrong; cross checks %.0f, wrong %.0f\n", bad, xc[0], xbad); return bad != 0; }
