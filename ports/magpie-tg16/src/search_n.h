/* The search of the NES in C: what the assembly (gen.s) does, step by step, so that both find the same plays in the same order.
   The method is magpie-dos/pc5150's: a DAWG read left to right, by the square a word starts on. What a rack can spell on open squares is the same everywhere, so it is worked
   out once: level k holds every way to lay k tiles that begins a word. A word's first square that is crossed or holds a tile comes k open squares after its start: the entries of
   level k that go on with a letter allowed there are carried on square by square. Starts go best bound first; end squares have bounds of their own.
   New here: a table that fills up keeps what it has of the last level (split); words are cut off when the points so far, the best the rest can bring and the best leave that
   the tiles left can make are not enough (need).
   av: the rack's tiles still there, a bit each. Everything with an 8 in its name is in eighths of a point */
#include <string.h>
#define LEVELS 7
#ifndef PRES
#define PRES 3840               /* 8 bytes each, 15 blocks of 256 */
#endif
typedef struct { u32 node; u16 set, from; u8 av, t; } Pre;
static Pre pre[PRES]; static u16 lev[10]; static u8 levels, fullup; static u16 split;   /* level k: pre[lev[k]] to pre[lev[k + 1]]. fullup: the last level has the children of the entries before split only */
#ifdef COUNT
u32 n_arcs, n_pre, n_test, n_hit, n_lay, n_score, n_starts, n_span, n_prearcs, n_cut;
#define N(x) x
#else
#define N(x)
#endif
#define LOWEST (-2048)          /* no play is worth so little: with this for "nothing yet" differences of two values fit 16 bits */
static s16 endb[17], fin[128], mf[128], thr; static u8 lim, conn, first; static u8 cnt7[128];
static u16 kinds_of(u32 a) { u16 m = 0; u8 o; do { o = ARC(a); a++; m |= letkind[o & 31]; N(n_prearcs++); } while (!(o & A_END)); return m; }
static u16 kinds(u32 s) { u16 m = 0; u8 i; for (i = 1; i < 27; i++) if (s & bit[i]) m |= letkind[i]; return m; }

/* ---- a line ---- */
static u8 TL[17], SQM[16], PT[16], BO[16]; static s16 B8[16];   /* the tile there, $80 a word crosses; the rack's tiles that fit; points of the tile, or the most a tile can make where a word crosses; the bonus; that word's most */
static u8 maxpt[128];           /* the most points among these tiles */
static void setline(u8 d, u8 ln) { D = d; line = ln; L = let[d]; X = csc[d]; S = crs[d]; }
static u8 loadline(u8 d, u8 ln) { u8 c, i, k, b, any = 0, m; u32 s; setline(d, ln); TL[15] = 0; SQM[15] = 0; for (c = 0; c < 15; c++) { i = ln | c; TL[c] = PT[c] = 0; B8[c] = 0; b = BO[c] = bon[i];
    if ((k = L[i]) != 0) { TL[c] = k & 31; SQM[c] = 0; PT[c] = k & BLANK ? 0 : points[k]; any = 1; continue; }
    if (X[i] == NOCROSS) { SQM[c] = full; if (!onboard && i == 0x77) any = 1; continue; }
    any = 1; s = S[i]; m = 0; for (k = 0; k < nrack; k++) if (rtile[k] || sub[0] != 255 ? s & bit[rtile[k] ? rtile[k] : sub[k]] : s != 0) m |= 1 << k; TL[c] = 0x80; SQM[c] = m; k = maxpt[m]; if (b == 1) k += k; else if (b == 2) k = k + k + k; PT[c] = k;
    B8[c] = (X[i] + k) * (b == 3 ? 16 : b == 4 ? 24 : 8); } return any; }

/* ---- the bounds of the words that start at square c: endb, lim ---- */
static u8 ends(u8 c) { u8 e, any = 0, n = 0, m = 0, n2 = 0, n3 = 0, p = 0, w = 1; s16 b = 0, v; for (e = 0; e < 16; e++) endb[e] = -32000; lim = 255;
  for (e = c; e < 15; e++) { N(n_span++); if (TL[e] & 31) { p += PT[e]; any = 1; } else { if (!SQM[e] || n == nrack) break; n++; if (BO[e] >= 3) w = BO[e] == 3 ? w + w : w + w + w; if (TL[e]) { any = 1; p += PT[e]; b += B8[e]; } else { m++; if (BO[e] == 1 || BO[e] == 2) { n2++; if (BO[e] == 2) n3++; } if (!onboard && e == 7) any = 1; } }
    if (any && n && !(TL[e + 1] & 31)) { endb[e] = (p + dsum[m] + dsum[n2] + dsum[n3]) * w * 8 + b + keepval[nrack - n]; lim = e; } }
  if (lim == 255) return 0; v = -32000; for (e = lim + 1; e-- > c; ) { if (endb[e] > v) v = endb[e]; endb[e] = v; } return 1; }

/* ---- for the start at first: what does not depend on the tiles laid ---- */
static u8 W8[16], nn[17], nm[17], nn2[17], nn3[17], pc[17]; static s16 ce8[16], g8[16];         /* word multiplier x 8 of a word that ends here; what such a word scores besides the new tiles; the counts before a square */
static u8 W8T; static s16 th[16], need[16];             /* eq > thresh is A * W8[e] + 8 * B + fin[av] > th[e]; to go on from c, A * W8T + mf[av] > need[c] is needed */
static void statics(void) { u8 c, w = 8, bp = 0, k; s16 sb = 0, sp = 0; nn[first] = nm[first] = nn2[first] = nn3[first] = pc[first] = 0;
  for (c = first; c <= lim; c++) { u8 b = BO[c]; nn[c + 1] = nn[c]; nm[c + 1] = nm[c]; nn2[c + 1] = nn2[c]; nn3[c + 1] = nn3[c]; pc[c + 1] = pc[c];
    if (TL[c] & 31) bp += PT[c]; else { nn[c + 1]++; k = 8; if (b == 3) { w += w; k = 16; } else if (b == 4) { w = w + w + w; k = 24; } if (TL[c]) { sb += B8[c]; sp += PT[c] * k; pc[c + 1] += PT[c]; } else { nm[c + 1]++; if (b == 1 || b == 2) nn2[c + 1]++; if (b == 2) nn3[c + 1]++; } }
    W8[c] = w; g8[c] = bp * w + sb; ce8[c] = g8[c] - sp; } }
static void needs(void) { u8 c, l = lim + 1; thr = thresh < LOWEST ? LOWEST : thresh; W8T = W8[lim]; for (c = first; c <= lim; c++) { th[c] = thr - ce8[c]; if (c < lim) need[c] = thr - g8[lim] - (u8)(pc[l] - pc[c + 1] + dsum[nm[l] - nm[c + 1]] + dsum[nn2[l] - nn2[c + 1]] + dsum[nn3[l] - nn3[c + 1]]) * W8T; } }

/* ---- the walk ---- */
static void score(u8 e, u8 av, u8 A, u8 B) { static Play q; u8 c, n = cnt7[full ^ av]; s16 sc, eq;
  if (e < conn) return; N(n_score++); plays_seen++;
  sc = A * W8[e] + 8 * B; if ((s16)(sc + fin[av]) <= th[e]) return; eq = sc + fin[av] + ce8[e]; sc += ce8[e];
  if (n == 1 && D) for (c = first; c <= e; c++) if (strip[c] && (TL[c] & 0x80)) return;        /* the same tile, found across */
  q.score = (sc >> 3) + (n == 7 ? 50 : 0); q.sq = D ? SWAP((u8)(line | first)) : (u8)(line | first); q.dir = D; q.len = e - first + 1; q.n = n; for (c = 0; c < q.len; c++) q.t[c] = strip[first + c]; for (; c < 16; c++) q.t[c] = 0;
  if (!onboard) { eq += opening(q.t, first, q.len); if (eq <= thresh) return; } q.eq = eq;
  place(&q); if (simcut) thresh = 32767; while (lim != 255 && endb[lim] <= thresh) lim = lim == first ? 255 : lim - 1; if (lim != 255) needs(); }
static u8 worth(u8 c, u8 av, u8 A) { s16 a = A * W8T; if ((s16)(a + mf[av]) > need[c]) return 1; if (cnt7[av] <= (u8)(nn[lim + 1] - nn[c + 1]) && (s16)(a + fin[0]) > need[c]) return 1; N(n_cut++); return 0; }
static void on(u8 c, u32 a, u8 av, u8 A, u8 B);
static void put(u8 c, u32 a, u8 o, u8 t, u8 av, u8 A, u8 B) { u32 ch; u8 v = 0, b = BO[c]; N(n_lay++); strip[c] = t;
  if (!(t & BLANK) && !SUBBED(t)) { v = points[t]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } A += v; if (TL[c]) B += b == 3 ? v + v : b == 4 ? v + v + v : v;
  if ((o & A_ACC) && !(TL[c + 1] & 31)) score(c, av, A, B);
  if (lim == 255 || c >= lim) return; if (!worth(c, av, A)) return; if ((ch = to(a, o)) != 0) on(c + 1, ch, av, A, B); }
/* goes on from square c, at list a */
static void on(u8 c, u32 a, u8 av, u8 A, u8 B) { u8 t, o, l, m;
  while ((t = TL[c] & 31) != 0) { for (;; a++) { o = ARC(a); N(n_arcs++); if ((o & 31) == t) break; if (o & A_END) return; } strip[c] = 0;
    if ((o & A_ACC) && av != full && !(TL[c + 1] & 31)) score(c, av, A, B); if (lim == 255 || c >= lim) return; a = to(a, o); if (!a) return; c++; }
  if (!(av & SQM[c])) return;
  for (;; a++) { o = ARC(a); N(n_arcs++); l = o & 31;
    m = av & SQM[c] & letbits[l]; if (m) { put(c, a, o, l, av & ~(m & -m), A, B); if (lim == 255 || c > lim) return; }
    m = av & SQM[c] & blkbits; if (m && (rmask & bit[l]) && (!TL[c] || (S[line | c] & bit[l]))) { put(c, a, o, l | BLANK, av & ~(m & -m), A, B); if (lim == 255 || c > lim) return; }
    if (o & A_END) return; } }

/* ---- the table of beginnings ---- */
static void level_up(void) { u16 i, n = lev[levels + 1], z, w = kinds(rmask); u8 o, l, m, k; u32 a, ch; Pre *p, *q;
  for (i = lev[levels]; i < lev[levels + 1]; i++) { p = pre + i; if (!(p->set & w)) continue; z = n;
    for (a = p->node; ; a++) { o = ARC(a); N(n_prearcs++); l = o & 31;
      if ((rmask & bit[l]) && (p->av & (letbits[l] | blkbits)) && (ch = to(a, o)) != 0) { u16 s; if (n > PRES - 2) { fullup = 1; split = i; n = z; goto out; } s = kinds_of(ch);
        for (k = 0; k < 2; k++) if ((m = p->av & (k ? blkbits : letbits[l])) != 0) { q = pre + n++; q->node = ch; q->av = p->av & ~(m & -m); q->t = k ? l | BLANK : l; q->from = i; q->set = s; } }
      if (o & A_END) break; } }
  out: levels++; lev[levels + 1] = n; N(n_pre += n - lev[levels]); }
/* the entries n to z of level j that go on with a letter of want */
static void from(u8 j, u16 n, u16 z, u16 want) { u16 m; u8 e, A;
  for (; lim != 255 && n < z; n++) { N(n_test++); if (simcut) return; if (!(pre[n].set & want)) continue; N(n_hit++); A = 0;
    for (m = n, e = j; e--; m = pre[m].from) { u8 t = pre[m].t, b = BO[first + e], v = t & BLANK || SUBBED(t) ? 0 : points[t]; strip[first + e] = t; A += b == 1 ? v + v : b == 2 ? v + v + v : v; }
    if (j && !worth(first + j - 1, pre[n].av, A)) continue; on(first + j, pre[n].node, pre[n].av, A, 0); } }
static void start_n(u8 d, u8 i) { u8 c, k, j; u16 want; loadline(d, i & 0xF0); first = c = i & 15; ends(c); while (lim != 255 && endb[lim] <= thresh) lim = lim == first ? 255 : lim - 1; if (lim == 255) return; N(n_starts++);
  for (k = 0; c < 15 && !TL[c] && (onboard || c != 7); c++) k++; conn = c; statics(); needs();
  while (levels < k && levels < LEVELS && !fullup) level_up(); j = k < levels ? k : levels; want = 0xFFFF; if (j == k) { if (TL[c] & 31) want = letkind[TL[c] & 31]; else if (TL[c]) want = kinds(S[line | c] & rmask); else want = kinds(rmask); }
  from(j, lev[j], lev[j + 1], want); if (fullup && j == levels) from(j - 1, split, lev[j], 0xFFFF); }

/* ---- the squares a word may start on, the best bound first, near enough: a list for every 2 points, the last put in first out ---- */
#define MAXSTART 255
static u8 stsq[MAXSTART], stdir[MAXSTART], stnext[MAXSTART], sthead[256]; static s16 stb[MAXSTART];
static void turn(void) { u8 i, j; s16 v; if (!cnt7[1]) for (i = 1; i < 128; i++) cnt7[i] = cnt7[i >> 1] + (i & 1);
  for (i = 0; i < 27; i++) letbits[i] = 0; blkbits = 0; for (i = 0; i < nrack; i++) { u8 t = rtile[i]; if (!t && sub[0] != 255) t = sub[i]; if (t) letbits[t] |= 1 << i; else blkbits |= 1 << i; }
  if (inbag) { for (i = 0; ; i++) { fin[full ^ i] = lval[i] + peg_value(cnt7[i]); if (i == full) break; } }
  else { for (i = 0; ; i++) { v = 0; for (j = 0; j < nrack; j++) if (i >> j & 1) v += points[rtile[j]]; fin[i] = i ? -(v << 4) - 80 : out_bonus; if (i == full) break; } }
  if (nrack == 7) fin[0] += 400;
  /* the best that any of these tiles left can be worth, but for using them all */
  for (i = 0; ; i++) { mf[i] = i ? fin[i] : -16000; maxpt[i] = 0; for (j = 0; j < nrack; j++) if (i >> j & 1) { u8 y = i ^ (1 << j); if (mf[y] > mf[i]) mf[i] = mf[y]; y = SUBBED(rtile[j]) || !rtile[j] ? 0 : points[rtile[j]]; if (y > maxpt[i]) maxpt[i] = y; } if (i == full) break; }
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  lev[0] = 0; lev[1] = 1; levels = fullup = 0; pre[0].node = DROOT; pre[0].av = full; pre[0].set = 0xFFFF; N(n_pre++); }
static void search(void) { u8 d, r, c, i, n = 0, h, b; s16 v; turn(); memset(sthead, 255, 256);
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { if (!onboard && (d || r != 7)) continue; if (!loadline(d, r << 4)) continue;
    for (c = 0; c < 15; c++) { if (c && (TL[c - 1] & 31)) continue; if (!onboard && c > 7) break; if (!ends(c) || endb[c] <= thresh) continue; if (n == MAXSTART) { start_n(d, line | c); loadline(d, r << 4); continue; }
      v = endb[c]; h = v <= 0 ? 0 : v >= 4096 ? 255 : (u8)(v >> 4); stsq[n] = line | c; stdir[n] = d; stb[n] = v; stnext[n] = sthead[h]; sthead[h] = n++; } }
  for (h = 255; ; h--) { for (b = sthead[h]; b != 255; b = stnext[b]) { if (simcut) return; if (stb[b] > thresh) start_n(stdir[b], stsq[b]); } if (!h || (s16)(h << 4) <= thresh) return; } }
