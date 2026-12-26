/* The search of the 5150: a DAWG read left to right, by the square a word starts on.
   What a rack can spell on open squares is the same everywhere, so it is worked out once: level k holds every way to lay k tiles that begins a word, with its
   node, the tiles used and the letters that may follow. A word's first square that is crossed or holds a tile comes k open squares after its start: the
   entries of level k that go on with a letter allowed there are carried on square by square. Starts go in the order of their bounds, the best first; end
   squares have bounds of their own, which stop a word where nothing further can be enough. Points are worked out for whole words only. */
#ifndef LEVELS
#define LEVELS 7                /* levels kept; words needing longer beginnings go on from the last */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { u32 node, set; u16 from; u8 mask, t; } Pre;
#ifdef HOST
#ifndef PRES
#ifdef PREBYTES
#define PRES ((PREBYTES - 200) / 8 + 60)   /* as much as the assembly has */
#else
#define PRES 60000u
#endif
#endif
static Pre pre[PRES];
#else
#define PRES 5400u              /* one segment of 12 bytes each */
extern Pre __far *pre;
#endif
#ifndef HOST
#define FARP __far
#else
#define FARP
#endif
 static u16 lev[10]; static u8 levels, fullup;    /* level k: pre[lev[k]] to pre[lev[k + 1]] */
static s16 endb[17]; static u8 lim, conn, first, opens;      /* the best any word from here ending at e or later can be; the last square worth reaching; the start; the first square that joins the word to the board, no word may end before */
#ifdef HOST
u32 cutat, n_arcs, n_pre, n_test, n_lay, n_score, n_starts, n_span, n_prearcs; u16 maxlev[10];
#define N(x) x
#else
#define N(x)
#endif
static u32 letters_of(u32 a) { u32 m = 0; u8 o; if (!a) return 0; do { o = ARC(a); a++; m |= bit[OL(o)]; N(n_prearcs++); } while (!(o & A_END)); return m; }
static void limit(void) { if (!opens) while (lim != 255 && endb[lim] <= thresh) lim--; }        /* 255 when none */
static void score86(u8 e) { static Play q; u8 c, t, b, x, v, wm = 1, i; s16 ms = 0, cs = 0, sc, eq;
  if (e < conn || endb[e] <= thresh) return; N(n_score++); plays_seen++;
  if (laid == 1 && D) for (c = first; c <= e; c++) if (strip[c] && X[line | c] != NOCROSS) return;
  for (c = first; c <= e; c++) { t = strip[c]; if (!t) { t = L[line | c]; if (!(t & BLANK)) ms += points[t]; continue; }
    b = bon[line | c]; v = 0; if (!(t & BLANK) && !SUBBED(t)) { v = points[t]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } ms += v; if (b == 3) wm += wm; else if (b == 4) wm = wm + wm + wm;
    x = X[line | c]; if (x != NOCROSS) { x += v; cs += x; if (b >= 3) { cs += x; if (b == 4) cs += x; } } }
  sc = cs; for (i = wm; i; i--) sc += ms; if (laid == 7) sc += 50;
  eq = (s16)(sc << 3) + leave_value(used, laid); if (onboard && eq <= thresh) return; i = e - first + 1; if (!onboard) { eq += opening(strip + first, first, i); if (eq <= thresh) return; }
  q.eq = eq; q.score = sc; q.sq = D ? SWAP((u8)(line | first)) : (u8)(line | first); q.dir = D; q.len = i; q.n = laid; for (c = 0; c < i; c++) q.t[c] = strip[first + c]; for (; c < 16; c++) q.t[c] = 0; place(&q); limit(); }
/* the first play: every word the rack makes is found once, from square 0, and tried from every start that has it cross the centre. openb: the bounds, by
   the start and the number of letters; lim: the most letters worth having */
static s16 openb[8][9];
static void anywhere(u8 e) { static u8 w[8]; u8 i, k, n = e + 1; for (i = 0; i < n; i++) w[i] = strip[i]; for (k = n > 7 ? 0 : 8 - n; k < 8; k++) if (openb[k][n] > thresh) { first = k; for (i = 0; i < n; i++) strip[k + i] = w[i]; endb[k + e] = 32000; conn = 7; score86(k + e); }
  conn = 0; for (i = 0; i < n; i++) strip[i] = w[i]; for (;; lim--) { for (k = 0; k < 8; k++) if (openb[k][lim + 1] > thresh) return; if (!lim) { lim = 255; return; } } }
static void on(u8 c, u32 a);
static void put86(u8 c, u32 a, u8 o, u8 t) { u32 ch; N(n_lay++); strip[c] = t; laid++; if ((o & A_ACC) && !L[line | (u8)(c + 1)]) { if (opens) anywhere(c); else score86(c); } if (c < lim && lim != 255 && (ch = to(a, o)) != 0) on(c + 1, ch); laid--; }
/* goes on from square c, at list a, with what the word has so far in strip, used, laid, rk */
static void on(u8 c, u32 a) { u8 t, o, l, k, u = used; u32 s;
  while ((t = L[line | c]) != 0) { l = t & 31; for (;; a++) { o = ARC(a); N(n_arcs++); if (OL(o) == l) break; if (o & A_END) return; } strip[c] = 0; if ((o & A_ACC) && laid && !L[line | (u8)(c + 1)]) score86(c); a = to(a, o); if (!a || lim == 255 || c >= lim) return; c++; }
  if (laid == nrack) return; s = S[line | c] & rmask; if (!s) return;
  for (;; a++) { o = ARC(a); N(n_arcs++); l = OL(o);
    if (s & bit[l]) { if (rk[l]) { k = --rk[l]; used = u | (u8)(1 << (lbase[l] + k)); put86(c, a, o, l); rk[l]++; }
      if (rk[0]) { k = --rk[0]; used = u | (u8)(1 << k); put86(c, a, o, l | BLANK); rk[0]++; } used = u; if (lim == 255 || c > lim) return; }
    if (o & A_END) return; } }
/* the rack less the tiles of m */
static void rackless(u8 m) { u8 i, t; for (i = 0; i < nrack; i++) { t = rtile[i]; if (!t && sub[0] != 255) t = sub[i]; rk[t] = 0; } for (i = 0; i < nrack; i++) if (!(m >> i & 1)) { t = rtile[i]; if (!t && sub[0] != 255) t = sub[i]; rk[t]++; } }
/* false when they do not fit: then the last level is the one before */
static u8 level_up(void) { u16 i, n = lev[levels + 1]; u8 o, l, k; u32 a; Pre FARP *p, FARP *q;
  for (i = lev[levels]; i < lev[levels + 1]; i++) { p = pre + i; if (!(p->set & rmask)) continue; rackless(p->mask); 
    for (a = p->node; ; a++) { o = ARC(a); N(n_prearcs++); l = OL(o); if (rmask & bit[l]) { u32 ch = to(a, o);
        if (rk[l] && ch) { q = pre + n++; k = rk[l] - 1; q->node = ch; q->mask = p->mask | (u8)(1 << (lbase[l] + k)); q->t = l; q->from = i; q->set = letters_of(ch); }
        if (rk[0] && ch) { q = pre + n++; k = rk[0] - 1; q->node = ch; q->mask = p->mask | (u8)(1 << k); q->t = l | BLANK; q->from = i; q->set = letters_of(ch); } 
        if (n > PRES - 60) { rackless(0); fullup = 1; return 0; } }
      if (o & A_END) break; } }
  levels++; lev[levels + 1] = n; N(if (n - lev[levels] > maxlev[levels]) maxlev[levels] = n - lev[levels]); N(n_pre += n - lev[levels]); return 1; }
/* the bounds of the words that start at c: endb, lim */
static u8 ends(u8 c) { Span s; const Fit *f = FIT + c; u8 e, any = 0; s16 v; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; for (e = 0; e < 16; e++) endb[e] = -32000; lim = 255;
  for (e = c; ; e++, f++) { if (f->k == Q_TILE) { s.p += f->p; any = 1; } else { if (!f->k || s.n == nrack) break; if (f->k == Q_CROSS || (!onboard && e == 7)) any = 1; grow(&s, f); N(n_span++); } if (any && s.n && f[1].k != Q_TILE) { bestb = -32000; bound(&s); endb[e] = bestb; lim = e; } }
  if (lim == 255) return 0; v = -32000; for (e = lim + 1; e-- > c; ) { if (endb[e] > v) v = endb[e]; endb[e] = v; } return 1; }
static void open86(void) { u8 k, n; setline(0, 0x70); fitline(); for (k = 0; k < 8; k++) { for (n = 0; n < 9; n++) openb[k][n] = -32000; ends(k); for (n = 8 - k; n <= nrack; n++) openb[k][n] = endb[k + n - 1]; }
  /* ends() leaves the best from there on: enough for a bound */
  lim = nrack - 1; opens = 1; used = laid = 0; for (n = 0; n < 16; n++) endb[n] = 32000; 
  on(0, DROOT); opens = 0; }
#include "bench.h"
static void start86(u8 d, u8 i) { u8 c, k, e, j; u16 n, m, x; u32 want; setline(d, i & 0xF0); fitline();
  first = c = i & 15; ends(c); limit(); if (lim == 255) return; N(n_starts++); used = 0; laid = 0;
  for (k = 0; c < 15 && !L[line | c] && X[line | c] == NOCROSS; c++) { k++; }
  conn = c; while (levels < k && levels < LEVELS && !fullup) level_up(); j = k < levels ? k : levels;
  bench_line(first);
  want = L[line | c] ? bit[L[line | c] & 31] : S[line | c] & rmask; if (j < k) want = ALL_LETTERS;
  for (n = lev[j]; n < lev[j + 1]; n++) { N(n_test++; if (cutat && n_arcs + n_prearcs > cutat) simcut = 1); if (simcut) break; if (!(pre[n].set & want)) continue; for (m = n, e = j; e--; m = pre[m].from) strip[first + e] = pre[m].t; used = pre[n].mask; laid = j; 
    bench_entry(&pre[n], j);
    rackless(used);
    on(first + j, pre[n].node); if (lim == 255) break; x = n; }
  rackless(0); bench_go(thresh); }
#include "starts86.h"
#ifdef AJ
#include "aj.h"
#endif
static void search(void) { u8 d, r, c, i, n = 0; s16 v;
#ifdef AJ
  aj(); return;
#endif
  lev[0] = 0; lev[1] = 1; levels = fullup = 0; pre[0].node = DROOT; pre[0].mask = 0; pre[0].set = ALL_LETTERS; N(n_pre++);
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  if (!onboard) { open86(); return; }
  starts_clear();
  for (d = 0; d < 2; d++) { for (r = 0; r < 15; r++) { setline(d, r << 4); for (i = 0, c = 0; c < 15; c++) if (L[line | c] || X[line | c] != NOCROSS) i = 1; if (!i) continue; fitline();
    for (c = 0; c < 15; c++) { if (L[(u8)((line | c) - 1)]) continue; if (!ends(c) || endb[c] <= thresh) continue; if (n == MAXSTART) { start86(d, line | c); setline(d, r << 4); fitline(); } else start_put(n++, d, line | c, endb[c]); } } }
  starts_run(); rackless(0); }
