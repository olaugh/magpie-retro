/* An experiment: the shared engine's search with the compact word map in place of the walk through the word graph. Included after engine.c, whose board, rack,
   leaves and list of best plays it uses. Finds a play as good as search() does (of equal ones perhaps another). One best play only: wanted == 1, no nerf.
   W_BLANKS: the one-blank tables are there; without it a blank is every letter in turn. */
#include "cwmp.h"
#ifndef WMAX
#define WMAX 1000
#endif
typedef struct { u32 h; s16 lv; u8 mask, nb; u32 set; u8 ds[8]; } Sub;           /* key of its letters; value of what it leaves (with the 50 points in it); its tiles; blanks among them; for plays through nothing: what the map says; sums of its k highest tiles */
typedef struct { u32 h; s16 b, fx; u8 sq, dir, n, len, c0, c1, w, m, n2, n3; } Slot;     /* key of the tiles played through; the most its plays can score, eighths; anchor; tiles to lay; word length; leftmost and rightmost start. For a bound by the tiles themselves, the most of each over its placements: fx points whatever is laid,
   w word multiplier, m free tiles, n2 and n3 on DL or better and on TL */
static Sub sub_[128]; static u8 sfrom[9], sfrom_end[9]; static s16 npbest[8]; static u8 npword[8];
static Slot slot_[WMAX]; static u32 heap_[WMAX + 1]; static int nslot;
static struct { s16 b, fx; u8 c0, c1, len, on, w, m, n2, n3; u32 h; } tab[9][8], *T_;
#define UNKNOWN 0xFFFFFFFFu
static int w_any(u32 l, u32 h, int nb) { const u8 *w[2]; if (!nb) return cw_words(l, h, w, 1);
#ifdef W_BLANKS
  if (nb == 1) return cw_blank(l, h) != 0;
#endif
  return 1; }          /* two blanks nearly always make something */
static void w_subs(void) { u8 m, i, n, cnt[9]; static u32 hh[128]; static u8 pc[128]; Sub *s; u8 byp[7], a = 0; for (i = 11; i--; ) for (n = 0; n < nrack; n++) if (points[rtile[n]] == i) byp[a++] = n; for (i = 0; i < 9; i++) cnt[i] = 0; hh[0] = 0; pc[0] = 0;
  for (m = 1; ; m++) { for (i = 0; !(m >> i & 1); i++) ; hh[m] = hh[m & (m - 1)] + cw.R[rtile[i]]; pc[m] = pc[m & (m - 1)] + 1; cnt[pc[m]]++; if (m == full) break; }
  sfrom[1] = 0; for (i = 1; i < 8; i++) { sfrom[i + 1] = sfrom[i] + cnt[i]; cnt[i] = sfrom[i]; }
  for (m = 1; ; m++) { for (i = 0; i + 1 < nrack; i++) if (rtile[i] == rtile[i + 1] && (m >> i & 1) && !(m >> (i + 1) & 1)) break;
    if (i + 1 >= nrack) { n = pc[m]; s = &sub_[cnt[n]++]; s->h = hh[m]; s->mask = m; s->lv = leave_value(m, n) + (n == 7 ? 400 : 0); s->nb = 0; for (i = 0; i < rk[0]; i++) s->nb += m >> i & 1; s->set = UNKNOWN; { u8 k = 0, t = 0; s->ds[0] = 0; for (i = 0; i < nrack; i++) if (m >> byp[i] & 1) { t += desc[i]; s->ds[++k] = t; } } } if (m == full) break; }
  for (i = 1; i < 8; i++) sfrom_end[i] = cnt[i];
  for (n = 2; n <= nrack; n++) { npbest[n] = -32000; npword[n] = 0; for (i = sfrom[n]; i < sfrom_end[n]; i++) { s = &sub_[i]; if (w_any(n, s->h, s->nb)) { npword[n] = 1; if (s->lv > npbest[n]) npbest[n] = s->lv; } else s->set = 0; } } }
/* ---- bounds: as shadow_c, but kept apart by how many groups of tiles a play goes through and how many it lays ---- */
static void w_bound(const Span *s, u8 c, u8 e, u8 g, u32 h) { s16 v, t, f; u8 i; if (e == c) return; v = s->p + dsum[s->m] + dsum[s->n2] + dsum[s->n3]; f = s->p; t = v; for (i = s->w; i > 1; i--) { t += v; f += s->p; } t += s->b; f += s->b; t <<= 3; f <<= 3; T_ = &tab[g][s->n];
  if (!T_->on) { T_->on = 1; T_->b = t; T_->fx = f; T_->c0 = T_->c1 = c; T_->len = e - c + 1; T_->h = h; T_->w = s->w; T_->m = s->m; T_->n2 = s->n2; T_->n3 = s->n3; }
  else { if (t > T_->b) T_->b = t; if (f > T_->fx) T_->fx = f; if (s->w > T_->w) T_->w = s->w; if (s->m > T_->m) T_->m = s->m; if (s->n2 > T_->n2) T_->n2 = s->n2; if (s->n3 > T_->n3) T_->n3 = s->n3; T_->c0 = c; } }
static void w_right(Span s, u8 c, u8 f, u8 g, u32 h, const u8 *l) { const Fit *q = FIT + f; /* c: where the word starts, f: the square to look at */
  for (;;) { if (q->k == Q_TILE) { g++; do { s.p += q->p; h += cw.R[l[f] & 31]; q++; f++; } while (q->k == Q_TILE); } w_bound(&s, c, f - 1, g, h); if (s.n == nrack || !q->k) return; grow(&s, q); q++; f++; } }
static u8 collapse; static s16 most;     /* only the anchor's bound is wanted: for the walk through the graph with the map's bounds */
static void w_anchor(u8 a, u8 lft) { Span s; u8 c = a, g = 0, n, b; const Fit *f = FIT + a, *p = f; const u8 *l = L + line; u32 h = 0; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; if (!f->k) return;
  if (a && p[-1].k == Q_TILE) { while (c && p[-1].k == Q_TILE) { c--; p--; s.p += p->p; h += cw.R[l[c] & 31]; } lft = c; g = 1; }
  grow(&s, f); for (;;) { w_right(s, c, a + 1, g, h, l); if (c == lft || s.n == nrack) break; c--; p--; if (!p->k) break; grow(&s, p); }
  for (g = 0; g < 9; g++) for (n = 1; n <= nrack; n++) if (tab[g][n].on) { s16 v = tab[g][n].b; tab[g][n].on = 0;
    if (collapse && v + (g ? keepval[nrack - n] : n < 2 ? -32000 : npbest[n]) <= most) continue;
    if (g) { v += keepval[nrack - n]; if (v <= thresh) continue; if (n == nrack && n > 1 && !w_any(tab[g][n].len, tab[g][n].h + sub_[sfrom[n]].h, rk[0])) continue; }
    else { if (n < 2 || !npword[n]) continue; v += npbest[n]; if (v <= thresh) continue; }
    if (collapse) { most = v; continue; }
    if (nslot == WMAX) continue; { Slot *q = &slot_[nslot]; u32 x = (u32)(v + 32768) << 16 | nslot; int i = ++nslot; q->h = tab[g][n].h; q->b = tab[g][n].b; q->sq = line | a; q->dir = D; q->n = n; q->len = tab[g][n].len; q->c0 = tab[g][n].c0; q->c1 = tab[g][n].c1; q->fx = tab[g][n].fx; q->w = tab[g][n].w; q->m = tab[g][n].m; q->n2 = tab[g][n].n2; q->n3 = tab[g][n].n3;
      while (i > 1 && heap_[i / 2] < x) { heap_[i] = heap_[i / 2]; i /= 2; } heap_[i] = x; } } }
/* ---- the words of a slot ---- */
static u16 cols[27]; static u8 colsdone; static const Slot *W; static u32 wopen;
static void w_cols(void) { u8 c, l, e = W->c1 + W->len, c0 = W->c0; u16 all = 0; u32 m; const u8 *p = L + line; const u32 *q = S + line; wopen = 0; for (c = c0; c < e; c++) if (!p[c] && q[c] == ALL_LETTERS) all |= 1 << c;
  for (l = 1; l < 27; l++) cols[l] = all; if (all) wopen = ALL_LETTERS;
  for (c = c0; c < e; c++) if (!(all >> c & 1)) { if (p[c]) cols[p[c] & 31] |= 1 << c; else { m = q[c]; wopen |= m; for (l = 1, m >>= 1; m; l++, m >>= 1) if (m & 1) cols[l] |= 1 << c; } } }
/* the word w from column c, the tiles of s, blanks where bl has its bits */
static void w_score(const u8 *w, u8 c, const Sub *s, u32 bl) { u8 i, n = W->len, v, b, wm = 1; s16 ms = 0, cs = 0, x, e; const u8 *p = L + line + c, *y = X + line + c, *o = bon + (line | c);
  for (i = 0; i < n; i++) { if (p[i]) { if (!(p[i] & BLANK)) ms += points[p[i]]; continue; } b = o[i]; v = bl >> i & 1 ? 0 : points[w[i]]; if (b == 1) v += v; else if (b == 2) v += v + v; ms += v; x = y[i]; if (b >= 3) wm = b == 3 ? wm + wm : wm + wm + wm; if (x != NOCROSS) { x += v; cs += b < 3 ? x : b == 3 ? x + x : x + x + x; } }
  e = (s16)((ms * wm + cs) << 3) + s->lv; if (e <= thresh) return;
  { static Play q; u8 need[27]; if (!onboard) { for (i = 0; i < n; i++) q.t[i] = w[i]; e += opening(q.t, c, n); if (e <= thresh) return; } for (i = 0; i < 27; i++) need[i] = 0; for (i = 0; i < n; i++) if (!p[i]) need[bl >> i & 1 ? 0 : w[i]]++; for (i = 0; i < 27; i++) if (need[i] > rk[i]) return;       /* a word that only looked alike */
    q.eq = e; q.score = ms * wm + cs + (W->n == 7 ? 50 : 0); q.sq = D ? SWAP((u8)(line | c)) : (u8)(line | c); q.dir = D; q.len = n; q.n = W->n; for (i = 0; i < 16; i++) q.t[i] = i < n && !p[i] ? w[i] | (bl >> i & 1 ? BLANK : 0) : 0; place(&q); } }
static u32 wtried, wfit;
static void w_try(const u8 *w, const Sub *s, u8 b1, u8 b2) { u32 m = (2u << W->c1) - (1u << W->c0); u8 i, c, j, n = W->len; wtried++; for (i = 0; i < n; i++) m &= cols[w[i]] >> i; if (!m) return;
  for (c = W->c0; c <= W->c1; c++) if (m >> c & 1) { wfit++; if (D && W->n == 1 && X[line | A] != NOCROSS) continue; if (!b1) { w_score(w, c, s, 0); continue; }
    for (i = 0; i < n; i++) if (w[i] == b1 && !L[line | (u8)(c + i)]) { if (!b2) w_score(w, c, s, 1u << i); else for (j = b1 == b2 ? i + 1 : 0; j < n; j++) if (j != i && w[j] == b2 && !L[line | (u8)(c + j)]) w_score(w, c, s, 1u << i | 1u << j); } } }
static void w_find(u32 h, const Sub *s, u8 b1, u8 b2) { const u8 *w[28]; int i, n = cw_words(W->len, h, w, 28); if (n && !colsdone) { w_cols(); colsdone = 1; } for (i = 0; i < n; i++) w_try(w[i], s, b1, b2); }
static void w_slot(const Slot *q) { u8 i, n = q->n, l; u32 m; W = q; setline(q->dir, q->sq & 0xF0); A = q->sq & 15; colsdone = 0;
  for (i = sfrom[n]; i < sfrom_end[n]; i++) { Sub *s = &sub_[i]; u32 h = s->h + q->h; if (s->lv + q->b <= thresh || (n == q->len && !s->set) || s->lv + q->fx + (s16)(q->w * (s->ds[q->m] + s->ds[q->n2] + s->ds[q->n3]) << 3) <= thresh) continue;
    if (!s->nb) { w_find(h, s, 0, 0); continue; } if (!colsdone) { w_cols(); colsdone = 1; }
#ifdef W_BLANKS
    if (s->nb == 1) { if (n == q->len) { if (s->set == UNKNOWN) s->set = cw_blank(q->len, h); m = s->set; } else m = cw_blank(q->len, h); m &= wopen; for (l = 1, m >>= 1; m; l++, m >>= 1) if (m & 1) w_find(h + cw.R[l], s, l, 0); }
    else { u8 k; for (k = 1; k < 27; k++) if (wopen >> k & 1) { m = cw_blank(q->len, h + cw.R[k]) & wopen & ~((1u << k) - 1); for (l = k, m >>= k; m; l++, m >>= 1) if (m & 1) w_find(h + cw.R[k] + cw.R[l], s, k, l); } }
#else
    if (s->nb == 1) { for (l = 1, m = wopen >> 1; m; l++, m >>= 1) if (m & 1) w_find(h + cw.R[l], s, l, 0); }
    else { u8 k; for (k = 1; k < 27; k++) if (wopen >> k & 1) for (l = k; l < 27; l++) if (wopen >> l & 1) w_find(h + cw.R[k] + cw.R[l], s, k, l); }
#endif
  } }
static u32 wslots, wdone;
static void w_search(void) { u8 d, r, c, i, lft; s16 v; nslot = 0; nanchor = 0; wtried = wfit = wdone = 0;
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  w_subs();
  if (!onboard) { setline(0, 0x70); fitline(); most = -32000; w_anchor(7, 0); if (collapse) { asq[0] = 0x77; aleft[0] = 0; abound[0] = most; nanchor = 1; } }
  else for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { setline(d, r << 4); lft = 0; for (c = 0; c < 15; c++) { i = line | c; if (L[i]) continue; if (X[i] != NOCROSS || L[(u8)(i + 1)] || L[(u8)(i - 1)]) { if (!fitted) fitline(); most = -32000; w_anchor(c, lft); if (collapse && most > thresh) { asq[nanchor] = i; aleft[nanchor] = (u8)(d << 4) | lft; abound[nanchor++] = most; } lft = c + 1; } } }
  if (collapse) { while (nanchor) { i = 0; for (c = 1; c < nanchor; c++) if (abound[c] > abound[i]) i = c; if (abound[i] <= thresh) break; anchor(aleft[i] >> 4, asq[i], aleft[i] & 15); nanchor--; asq[i] = asq[nanchor]; aleft[i] = aleft[nanchor]; abound[i] = abound[nanchor]; } return; }
  wslots = nslot;
  while (nslot) { u32 x = heap_[1], y; int k = 1, j; if ((s16)((x >> 16) - 32768) <= thresh) break; wdone++; w_slot(&slot_[x & 0xFFFF]); y = heap_[nslot--]; while ((j = 2 * k) <= nslot) { if (j < nslot && heap_[j + 1] > heap_[j]) j++; if (heap_[j] <= y) break; heap_[k] = heap_[j]; k = j; } heap_[k] = y; } }
void generate_w(void);
void generate_b(void) { collapse = 1; generate_w(); collapse = 0; }    /* the graph walked, the bounds from the map */
void generate_w(void) { u8 i; ntop = 0; thresh = -32000; plays_seen = 0; steps = 0; if (inbag >= 7) exchanges(); if (nrack) w_search();
  if (!ntop) { for (i = 0; i < 16; i++) top[0].t[i] = 0; top[0].eq = -32000; top[0].score = 0; top[0].dir = PASS; top[0].len = top[0].n = 0; top[0].sq = 0; ntop = 1; } }
