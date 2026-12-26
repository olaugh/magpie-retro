/* The search's C: the letters that fit a square (from the card, in one pass over the words), the leaves (in one pass over their table), the bounds, and the position written down as the sweep wants it.
   After common/engine.c and magpie-68k's search68.h, whose results it must give; the names are theirs */
#include "eng.h"
TAB static const u8 bitt[8] = {1, 2, 4, 8, 16, 32, 64, 128};
/* ---- Suzy multiplies: 16 x 16 bits, no signs ---- */
#ifdef HOST
static u32 mulu(u16 a, u16 b) { return (u32)a * b; }
#else
static u32 mulu(u16 a, u16 b) { union { u32 l; u8 b[4]; } r; *(volatile u8 *)0xFC52 = (u8)a; *(volatile u8 *)0xFC53 = a >> 8; *(volatile u8 *)0xFC54 = (u8)b; *(volatile u8 *)0xFC55 = b >> 8; while (*(volatile u8 *)0xFC92 & 0x80) ;
  r.b[0] = *(volatile u8 *)0xFC60; r.b[1] = *(volatile u8 *)0xFC61; r.b[2] = *(volatile u8 *)0xFC62; r.b[3] = *(volatile u8 *)0xFC63; return r.l; }
#endif
static s32 muls(s16 a, s16 b) { u8 neg = 0; u32 r; if (a < 0) { a = -a; neg = 1; } if (b < 0) { b = -b; neg ^= 1; } r = mulu(a, b); return neg ? -(s32)r : (s32)r; }
/* ---- words from the card ---- */
SCR static u8 wlet[256], wkind[256], wpb[256], wpn[256]; static u8 wp;
LO static void words_open(void) { u8 i; u8 n; cart_block(BK_DICT); wp = RC; n = RC; (void)n; i = 0; do wlet[i] = RC; while (++i); do wkind[i] = RC; while (++i); do wpb[i] = RC; while (++i); do wpn[i] = RC; while (++i); }
/* what is asked: a word of let[], from its first square on by steps, whole (hole 255) or with a letter wanted at place hole */
#define QMAX 40
SCR static u8 qs[QMAX], qst[QMAX], qh[QMAX], ql[QMAX], qr[QMAX][4]; SCR static u16 qi[QMAX]; static u8 nq;
/* what waits: entries by the block of the list they need next; in the block that is read, by the place in it */
SCR static u8 en[256], eq_[256], ek[256], eh[256], elo[256], ehi[256], bh[256], dlo[256], dhi[256], al[27], ac[27], aa[27], av[27], aw[27]; static u8 efree, alive;
#define NIL 255
LO static u8 entry(u8 q, u8 k, u8 h) { u8 e = efree; if (e == NIL) return NIL; efree = en[e]; eq_[e] = q; ek[e] = k; eh[e] = h; alive++; return e; }
/* the queries a to b - 1; 0 if there was no room for what waits */
LO static u8 queries(u8 a, u8 b) { u8 i, e, blk, n, loc, k, l, x, prev, na, m, more; u16 cur, off;
  for (i = 0; i < 255; i++) en[i] = i + 1; efree = 0; alive = 0; i = 0; do bh[i] = NIL; while (++i);
  for (i = a; i < b; i++) { for (k = 0; k < 4; k++) qr[i][k] = 0; e = entry(i, 0, 0); en[e] = bh[0]; bh[0] = e; elo[e] = 0; }
  for (blk = 0; alive; blk++) { e = bh[blk]; if (e == NIL) continue; cart_block(BK_DICT + 1 + blk); n = RC; cur = n + 1; for (i = 0; i < n; i++) { dlo[i] = (u8)cur; dhi[i] = cur >> 8; cur += RC; } cur = n + 1;
    loc = e; for (; e != NIL; e = en[e]) { i = elo[e]; elo[e] = dlo[i]; ehi[e] = dhi[i]; }
    while (loc != NIL) { /* the first list that is wanted */
      m = loc; for (e = en[loc]; e != NIL; e = en[e]) if (ehi[e] < ehi[m] || (ehi[e] == ehi[m] && elo[e] < elo[m])) m = e;
      off = elo[m] | (u16)ehi[m] << 8; if (off != cur) cart_skip(off - cur); cur = off;
      na = 0; do { x = RC; cur++; al[na] = wlet[x]; k = wkind[x]; more = k & 0x80; aa[na] = k & 0x40; k &= 7; if (k == 1) { ac[na] = 1; av[na] = (u8)cur; aw[na] = cur >> 8; }
          else if (k == 2) { l = RC; cur++; if (l == 254) k = 0; else if (l < wp) { k = 2; av[na] = wpn[l]; aw[na] = wpb[l]; } else { u16 t = cur + (u8)(l - wp); k = 1; av[na] = (u8)t; aw[na] = t >> 8; } ac[na] = k; }
          else if (k == 3) { l = RC; cur++; if (l == 255) { aa[na] = 0x40; l = RC; cur++; } aw[na] = l; av[na] = RC; cur++; ac[na] = 2; } else ac[na] = 0;
          if (ac[na] == 2 && aw[na] == blk) { l = av[na]; ac[na] = 1; av[na] = dlo[l]; aw[na] = dhi[l]; } na++; } while (!more);
      { u8 oh = (u8)(off >> 8), ol = (u8)off; prev = NIL; e = loc; while (e != NIL) { u8 nx = en[e], q, hole; if (elo[e] != ol || ehi[e] != oh) { prev = e; e = nx; continue; }
          if (prev == NIL) loc = nx; else en[prev] = nx; q = eq_[e]; k = ek[e]; hole = qh[q]; { u8 last = k + 1 == ql[q];
            if (k != hole) { u8 sq = qs[q]; for (i = k; i; i--) sq += qst[q]; l = let[sq] & 31; } else l = 0;
            for (i = 0; i < na; i++) { if (l && al[i] != l) continue; x = l ? eh[e] : al[i];
              if (last) { if (aa[i]) qr[q][x >> 3] |= bitt[x & 7]; }
              else if (ac[i]) { u8 z = entry(q, k + 1, x); if (z == NIL) return 0; elo[z] = av[i]; if (ac[i] == 1) { ehi[z] = aw[i]; if (prev == NIL) { en[z] = loc; loc = z; prev = z; } else { en[z] = en[prev]; en[prev] = z; prev = z; } } else { en[z] = bh[aw[i]]; bh[aw[i]] = z; } }
              if (l) break; } }
          en[e] = efree; efree = e; alive--; e = nx; } } } }
  return 1; }
LO static void ask(u8 a, u8 b) { if (a == b || queries(a, b)) return; { u8 m = (u8)(a + b) >> 1; if (m == a) return; ask(a, m); ask(m, b); } }
/* ---- the board, and a list of what changed, to go back by ---- */
static u16 jx[JMAX]; static u8 jv[JMAX][4], jl[100], njl, njx, jon, jfull;
static void question(u8 sq, u8 st, u8 hole, u8 len, u16 idx) { qs[nq] = sq; qst[nq] = st; qh[nq] = hole; ql[nq] = len; qi[nq++] = idx; }
LO static void answers(void) { u8 i, k; u16 x; if (!nq) return; words_open(); ask(0, nq); for (i = 0; i < nq; i++) { x = qi[i]; if (jon) { if (njx == JMAX) jfull = 1; else { jx[njx] = x; for (k = 0; k < 4; k++) jv[njx][k] = crs[k][x]; njx++; } } for (k = 0; k < 4; k++) crs[k][x] = qr[i][k]; } nq = 0; }
/* square sq, for plays in direction d: a question if a word crosses it */
LO static void mark(u8 d, u8 sq) { u8 st = d ? 1 : 16, a, b, len, hole; if (let[sq] || (sq & 15) == 15 || sq >= 240) return; a = sq; hole = 0; while (let[(u8)(a - st)]) { a -= st; hole++; } b = sq; len = hole + 1; while (let[(u8)(b + st)]) { b += st; len++; } if (len == 1) return;
  question(a, st, hole, len, d ? ((u16)(u8)((sq & 15) + 15) << 4) | sq >> 4 : sq); if (nq == QMAX) answers(); }
void board_clear(void) { u8 i = 0; do let[i] = 0; while (++i); onboard = 0; }
LO void board_play(const Play *p) { u8 i, k, s = p->sq, d = p->dir, st = d ? 16 : 1, o = d ? 1 : 16; if (d > DOWN) return; for (i = 0; i < p->len; i++, s += st) if (p->t[i]) { let[s] = p->t[i]; onboard++; if (jon) jl[njl++] = s; }
  mark(1 - d, p->sq - st); mark(1 - d, s); s = p->sq; for (i = 0; i < p->len; i++, s += st) if (p->t[i]) { for (k = s; let[(u8)(k - o)]; ) k -= o; mark(d, k - o); for (k = s; let[(u8)(k + o)]; ) k += o; mark(d, k + o); } answers(); }
/* every square of the board as it stands */
void board_all(void) { u8 s; for (s = 0; s < 240; s++) if (!let[s]) { mark(ACROSS, s); mark(DOWN, s); } answers(); }
void board_hold(void) { njl = njx = jfull = 0; jon = 1; }
void board_back(void) { u8 k; u16 x; while (njl) { let[jl[--njl]] = 0; onboard--; } while (njx) { njx--; x = jx[njx]; for (k = 0; k < 4; k++) crs[k][x] = jv[njx][k]; } if (jfull) { jon = 0; board_all(); jfull = 0; jon = 1; } }
void board_free(void) { board_back(); jon = 0; }
/* ---- rack and leaves ---- */
u8 rt[7], full, nrack; static u8 lbase[27]; static s16 bestleave[8], out_bonus, keepval[8]; static u8 dsum[9];
HID s16 lval[128]; SCR static u8 cnt[128]; SCR static s32 fsum[128]; SCR static s16 poolw[27], ltab[256]; static s16 lw[10]; SCR static s16 like[27];
SCR static u8 rlet[8]; static u8 nrl; static u8 allowed[4];    /* the rack's different letters, ascending; what a blank may be */
static const u16 tri[4][27] = {
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26},
  {0,1,3,6,10,15,21,28,36,45,55,66,78,91,105,120,136,153,171,190,210,231,253,276,300,325,351},
  {0,1,4,10,20,35,56,84,120,165,220,286,364,455,560,680,816,969,1140,1330,1540,1771,2024,2300,2600,2925,3276},
  {0,1,5,15,35,70,126,210,330,495,715,1001,1365,1820,2380,3060,3876,4845,5985,7315,8855,10626,12650,14950,17550,20475,23751}};
static const u8 share[27] = {21,92,21,21,41,123,21,31,21,92,10,10,41,20,61,82,21,10,61,41,61,41,20,20,10,21,10};
static void pool_weights(void) { static s8 un[27]; static u16 mul[13]; u8 i, t, u = 0; u16 r, a; for (t = 0; t < 27; t++) un[t] = dist[t] - rk[t]; for (i = 0; i < 240; i++) if ((t = let[i]) != 0) un[t & BLANK ? 0 : t]--; for (t = 0; t < 27; t++) u += un[t];
  r = 65535u / u; a = 32; for (i = 0; i < 13; i++) { mul[i] = a >> 6; a += r; } for (t = 0; t < 27; t++) poolw[t] = (s16)mul[un[t]] - share[t]; }
/* the table is read front to back: leaves of n tiles stand by their last tile, then the one before it. Every one that holds at most one tile more than the rack has is looked at */
static u8 lblk; static u16 lpos; static u8 lpool, llike;
static s16 leaf_at(u16 a) { u8 b = a >> 11; u16 o = a & 2047; if (b != lblk) { lblk = b; cart_block(BK_LEAVES + b); lpos = 0; } if (o != lpos) cart_skip(o - lpos); lpos = o + 1; return ltab[RC]; }
/* mask: the places of the tiles the rack has, the lowest for each letter; f: the other tile, 27 none */
static void leaf(u8 n, u8 mask, u8 f, u16 ix) { s16 v = leaf_at(ix), w; u8 i, k, l, m; if (f == 27) { lval[full ^ mask] = v; if (lpool) for (i = 0; i < nrl; i++) { l = rlet[i]; k = lbase[l]; m = bitt[k]; if (!(mask & m)) continue; w = poolw[l]; if (!w) continue; while (++k < nrack && rt[k] == l && (mask & bitt[k])) m = bitt[k]; fsum[mask ^ m] += muls(w, v); } return; }
  if (lpool && (w = poolw[f]) != 0) fsum[mask] += muls(w, v);
  if (n == llike && f && !(rk[0] && mask & 1)) { k = 1; for (i = 0; i < nrl; i++) { l = rlet[i]; if (rk[l] < 2) continue; m = 0; { u8 b = lbase[l]; for (; b < lbase[l] + rk[l]; b++) if (mask & bitt[b]) m++; } if (m && m < rk[l]) { u8 c = rk[l], z; if (m + m > c) m = c - m; z = c; if (m > 1) z = (u8)(c * (c - 1)) >> 1; if (m > 2) z = (u8)(z * (c - 2)) / 3; k *= z; } } while (k--) like[f] += v; } }
static void leaves_of(u8 n) { static const u16 loff[5] = {0, 0, 27, 405, 4059}; static u8 s[4], ms[5], fs[5]; static u16 xs[5]; u8 lv = n - 1, l, c, b; ms[n] = 0; fs[n] = 27; xs[n] = loff[n]; s[lv] = 0;
  for (;;) { l = s[lv]; if (l == 27 || (lv + 1 < n && l > s[lv + 1])) { if (++lv == n) return; s[lv]++; continue; }
    /* how many of l the leave has already */ c = 0; { u8 k = lv + 1; while (k < n && s[k] == l) { c++; k++; } }
    b = ms[lv + 1]; if (c < rk[l]) { ms[lv] = b | bitt[lbase[l] + c]; fs[lv] = fs[lv + 1]; } else if (fs[lv + 1] == 27 && (lpool || n == llike)) { ms[lv] = b; fs[lv] = l; } else { s[lv]++; continue; }
    if (!lv) { leaf(n, ms[0], fs[0], xs[1] + tri[0][l]); s[0]++; } else { xs[lv] = xs[lv + 1] + tri[lv][l]; s[--lv] = 0; } } }
/* the values, by the tiles used; with pool also the shift for what is unseen (common/engine.c); lk: what the letters a blank may be are worth beside the rest */
static void leaves(u8 pool, u8 lk) { u8 i, j, n, m, k; s16 v; static s16 sm[5];
  cart_block(BK_LEAVES + 15); cart_skip(31464 - 15 * 2048); i = 0; do ((u8 *)&ltab[i])[0] = RC; while (++i); do ((u8 *)&ltab[i])[1] = RC; while (++i); for (i = 0; i < 20; i++) ((u8 *)lw)[i] = RC;
  lblk = 255; lpool = pool; llike = lk; for (m = 0; ; m++) { cnt[m] = cnt[m >> 1] + (m & 1); fsum[m] = 0; if (m == full) break; } for (i = 0; i < 27; i++) like[i] = 0; nrl = 0; for (i = 0; i < nrack; i++) if (!i || rt[i] != rt[i - 1]) rlet[nrl++] = rt[i];
  for (n = 1; n < 5; n++) if (n <= nrack || n == lk) leaves_of(n);
  /* tiles of a letter are the same: what stands for the lowest holds for all */
  for (m = 1; m <= full && m; m++) { for (i = 1; i < nrack; i++) if (rt[i] == rt[i - 1] && (m & bitt[i]) && !(m & bitt[i - 1])) { k = m ^ bitt[i] ^ bitt[i - 1]; if (cnt[m] < 5) lval[full ^ m] = lval[full ^ k]; fsum[m] = fsum[k]; break; } if (m == full) break; }
  /* five and six tiles: from the sums over their parts of one to four */
  if (nrack > 4) for (m = 31; ; m++) { n = cnt[m]; if (n == 5 || n == 6) { for (i = 1; i < 5; i++) sm[i] = 0; for (k = (m - 1) & m; k; k = (k - 1) & m) if (cnt[k] < 5) sm[cnt[k]] += lval[full ^ k]; { const s16 *w = n == 5 ? lw : lw + 5; s32 q = w[0]; for (i = 1; i < 5; i++) q += muls(w[i], sm[i]); lval[full ^ m] = (s16)(q >> 8); } } if (m == full) break; }
  lval[full] = 0; if (nrack == 7) lval[0] = 0;
  if (pool) { SCR static s16 f[128]; for (m = 0; m < 127; m++) { n = cnt[m]; if (n == 6) continue; if (n > 3) { v = 0; for (i = 0; i < 7; i++) if (m & bitt[i]) v += f[m ^ bitt[i]]; if (n == 5) { lval[127 ^ m] += (s16)(v * 13) >> 5; continue; } v >>= 2; f[m] = v; lval[127 ^ m] += v + v + v; continue; } v = (s16)(fsum[m] >> 10); f[m] = v; for (j = n; j < 7; j++) lval[127 ^ m] += v; } } }
#ifdef DICT_CSW24
static const s8 pegadj[13] = {0, 75, 46, 2, -27, -47, -62, -49, 108, 106, 82, 39, 7};
#else
static const s8 pegadj[13] = {0, 92, 58, 17, -11, -31, -44, -29, 102, 97, 68, 31, 4};
#endif
s16 peg_value(u8 n) { u8 i = inbag + 7 - n; return inbag && !nerf && i < 13 ? pegadj[i] : 0; }
/* what a set of tiles used adds to the score: the leave, or what an empty bag makes of the tiles; 50 points for seven */
static void fin_(u8 i, s16 v) { u16 e = v + 0x8000; ABS(u8, B_FINL + i) = (u8)e; ABS(u8, B_FINH + i) = e >> 8; }
static s16 fin(u8 i) { return (s16)((ABS(u8, B_FINL + i) | (u16)ABS(u8, B_FINH + i) << 8) - 0x8000); }
static void finals(void) { u8 i, h, n; s16 v; static s16 pv_[8]; if (inbag) { for (i = 0; i <= nrack; i++) pv_[i] = peg_value(i); for (i = 0; ; i++) { fin_(i, lval[i] + pv_[cnt[i]]); if (i == full) break; } }
  else { v = 0; for (i = 0; i < nrack; i++) v += points[rt[i]]; fin_(0, -(v << 4) - 80); for (n = 0, h = 1; n < nrack; n++, h <<= 1) { v = points[rt[n]] << 4; for (i = 0; i < h; i++) fin_(i | h, fin(i) + v); } fin_(full, out_bonus); }
  if (nrack == 7) fin_(127, fin(127) + 400); fin_(0, -30000); }
/* the rack to move with, and everything that follows from it */
void rack_set(void) { u8 t, i, j, n, m, few; nrack = 0; for (t = 0; t < 27; t++) { lbase[t] = nrack; for (i = rk[t]; i; i--) rt[nrack++] = t; } full = (u8)((1 << nrack) - 1);
  few = blim && rk[0] && nrack > rk[0] ? (nrack - rk[0] < 3 ? nrack - rk[0] : 3) + 1 : 0;
  for (m = 1, cnt[0] = 0; ; m++) { cnt[m] = cnt[m >> 1] + (m & 1); if (m >= full) break; }
  if (inbag || few) { u8 pool = nrack == 7 && inbag >= 7 && !nerf; if (pool) pool_weights(); leaves(pool, few); for (i = 0; i < 8; i++) bestleave[i] = -32000; for (m = 0; ; m++) { n = cnt[m]; if (n < 6 || nrack == 7) { s16 v = lval[full ^ m]; if (v > bestleave[n]) bestleave[n] = v; } if (m == full) break; } }
  n = 0; j = 0; dsum[0] = 0; for (i = 11; --i; ) for (j = 0; j < nrack; j++) if (points[rt[j]] == i) { dsum[n + 1] = dsum[n] + i; n++; } for (; n < 8; n++) dsum[n + 1] = dsum[n];
  if (!inbag) { s16 o = 0; for (t = 0; t < 27; t++) for (i = orack[t]; i; i--) o += points[t]; out_bonus = o << 4; }
  for (i = 0; i < 4; i++) allowed[i] = 0; for (i = 0; i < nrack; i++) if (rt[i]) allowed[rt[i] >> 3] |= bitt[rt[i] & 7];
  if (rk[0]) { if (few) { for (i = 0; i < nrack; i++) like[rt[i]] = -32000; for (j = blim; j; j--) { m = 1; for (t = 2; t < 27; t++) if (like[t] > like[m]) m = t; like[m] = -32000; allowed[m >> 3] |= bitt[m & 7]; } } else { allowed[0] = 0xFE; allowed[1] = allowed[2] = 0xFF; allowed[3] = 7; } }
  finals(); for (i = 0; i <= nrack; i++) { s16 v; if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400; }
/* the set of a play's tiles, as their places in the rack */
u8 used_by(const Play *p) { u8 i, t, u = 0; static u8 c[27]; for (t = 0; t < 27; t++) c[t] = rk[t]; for (i = 0; i < p->len; i++) { t = p->t[i]; if (p->dir != EXCHANGE && !t) continue; if (t & BLANK) t = 0; u |= bitt[lbase[t] + --c[t]]; } return u; }
s16 leave_after(const Play *p) { u8 u = used_by(p), i; s16 s; if (p->dir == EXCHANGE) return lval[u]; if (inbag) return lval[u] + peg_value(p->n); if (u == full) return out_bonus; s = 0; for (i = 0; i < nrack; i++) if (!(u & bitt[i])) s += points[rt[i]]; return -(s << 4) - 80; }
s16 opening(const u8 *t, u8 c, u8 len) { s16 v = 0; for (; len--; c++, t++) if (c == 2 || c == 6 || c == 8 || c == 12) switch (*t & 31) { case 1: case 5: case 9: case 15: case 21: v -= 6; } return v; }
/* ---- the best found so far ---- */
static u16 enough(void) { return nh < want ? 0x8000 - 4000 : hits[want - 1].eq; }
static void add_hit(const Hit *h) { u8 i; if (nh < want) nh++; else if (h->eq <= hits[nh - 1].eq) return; for (i = nh - 1; i && hits[i - 1].eq < h->eq; i--) hits[i] = hits[i - 1]; hits[i] = *h; }
static void exchanges(void) { u8 m, i; static Hit h; h.ln = 255; for (m = 1; ; m++) { u16 e = lval[m] + 0x8000; if (e > enough()) { for (i = 0; i + 1 < nrack; i++) if (rt[i] == rt[i + 1] && (m & bitt[i]) && !(m & bitt[i + 1])) break; if (i + 1 >= nrack) { h.eq = e; h.used = m; add_hit(&h); } } if (m == full) break; } }
/* ---- the position for the sweep ---- */
HID static u8 fk[17], fw[17], fp[17], sm_[4][16]; HID static u16 fb[17]; static u8 bkey[MAXSTART]; HID static u8 fv[17]; static u8 ns; static s16 dropped, most;     /* most: a second pass takes the starts that the first left, none twice */ static u8 lsq0, lst;
enum { Q_SHUT, Q_TILE, Q_FREE, Q_FREE2, Q_FREE3, Q_CROSS };
/* line ln: what every square adds at best, and the fields of the sweep. 0 if nothing on it can join */
static u8 line_(u8 ln) { u8 c, sq, k, b, x, v, t, o, any = 0, i; volatile u8 *f = &ABS(volatile u8, B_LINES + ((u16)ln << 4)); u16 idx = (u16)ln << 4; if (ln < 15) { lsq0 = ln << 4; lst = 1; o = 16; } else { lsq0 = ln - 15; lst = 16; o = 1; }
  for (c = 0, sq = lsq0; c < 15; c++, sq += lst) { u8 crossed; fw[c] = 1; fb[c] = 0; if ((k = let[sq]) != 0) { fk[c] = Q_TILE; fp[c] = k & BLANK ? 0 : points[k]; any = 1; continue; }
    b = bon[sq]; if (b > 2) fw[c] = b - 1; crossed = 0; x = 0; for (t = sq - o; (k = let[t]) != 0; t -= o) { crossed = 1; if (!(k & BLANK)) x += points[k]; } for (t = sq + o; (k = let[t]) != 0; t += o) { crossed = 1; if (!(k & BLANK)) x += points[k]; }
    if (!crossed) { fk[c] = b < 3 ? Q_FREE + b : Q_FREE; fp[c] = 255; continue; }
    any = 1; for (i = 0; i < 4; i++) sm_[i][c] = crs[i][idx + c] & allowed[i]; v = 0; k = 0; for (i = 0; i < nrack; i++) { t = rt[i]; if (t ? sm_[t >> 3][c] & bitt[t & 7] : (sm_[0][c] | sm_[1][c] | sm_[2][c] | sm_[3][c])) { k = 1; if (points[t] > v) v = points[t]; } } if (!k) { fk[c] = Q_SHUT; fp[c] = x; continue; }
    if (b == 1) v += v; else if (b == 2) v = v + v + v; fk[c] = Q_CROSS; fv[c] = v; fp[c] = x; { u16 z = x + v; fb[c] = b == 4 ? z + z + z : b == 3 ? z + z : z; } }
  fk[15] = Q_SHUT; if (!any && !(onboard == 0 && ln == 7)) return 0;
  /* the fields, 512 bytes apart */
  { u8 y, *z = (u8 *)f, *z2 = z + 0x200, *z4 = z + 0x400, *z6 = z + 0x600, *z8 = z + 0x800; for (c = 0, sq = lsq0; c < 15; c++, sq += lst) { k = let[sq]; z[c] = k & 31; z2[c] = fp[c]; if (k) { z4[c] = z6[c] = z8[c] = 0; continue; } b = bon[sq]; z4[c] = b > 2 ? b - 2 : 0; z6[c] = b == 1 ? 32 : b == 2 ? 64 : 0; y = 0;
      if (fk[c] == Q_CROSS || fk[c] == Q_SHUT) { for (i = 0; i < nrack; i++) { t = rt[i]; if (t ? sm_[t >> 3][c] & bitt[t & 7] : (sm_[0][c] | sm_[1][c] | sm_[2][c] | sm_[3][c])) y |= bitt[i]; } } else { y = full; for (i = 0; i < 4; i++) sm_[i][c] = allowed[i]; } z8[c] = y; } z[15] = 0; z2[15] = 255;
    if (rk[0]) for (i = 0; i < 4; i++) { u8 *w = z + 0xA00 + ((u16)i << 9); for (c = 0; c < 15; c++) w[c] = sm_[i][c]; } }
  for (c = 0; c < 15; c++) if (fk[c] == Q_CROSS) fp[c] = fv[c]; return 1; }
/* a word that starts at c: ev[] the most it can be if it ends at a square or later; returns the last such, 255 none */
HID static s16 ev[16];
static u8 ends(u8 c) { u8 i, k, any = 0, last = 255, n = 0, m = 0, n2 = 0, n3 = 0, w = 1; u16 p = 0, b = 0, t; s16 v; for (i = c; ; i++) { k = fk[i]; ev[i] = -32000; if (k == Q_TILE) { p += fp[i]; any = 1; }
    else { if (!k || n == nrack) break; n++; t = fw[i]; if (t > 1) w = t == 2 ? w + w : w + w + w; if (k == Q_CROSS) { any = 1; p += fp[i]; b += fb[i]; } else { m++; if (k > Q_FREE) { n2++; if (k > Q_FREE2) n3++; } } if (!onboard && i == 7) any = 1; }
    if (any && n && fk[i + 1] != Q_TILE) { t = p + dsum[m] + dsum[n2] + dsum[n3]; if (w > 1) t = w == 2 ? t + t : w == 3 ? t + t + t : (u16)mulu(t, w); ev[i] = (s16)((t + b) << 3) + keepval[nrack - n]; last = i; } }
  if (last == 255) return 255; v = -32000; for (i = last + 1; i-- > c; ) { if (ev[i] > v) v = ev[i]; else ev[i] = v; } return last; }
static s16 bound(u8 z) { u16 a = ((u16)z << 4) + ABS(u8, B_ZF + z); return (s16)((ABS(u8, B_EL + a) | (u16)ABS(u8, B_EH + a) << 8) - 0x8000); }
/* the starts stand in B_ORD by their bounds, 16 eighths a step, the best first; the least go when there are too many */
static void start_(u8 ln, u8 c, u8 last, u8 cn) { u8 z, i, key; s16 v = ev[c], x = v >> 4; if (x < -64) x = -64; if (x > 191) x = 191; key = (u8)(x + 64); if (ns == MAXSTART) { z = ABS(u8, B_ORD + MAXSTART - 1); if (bkey[MAXSTART - 1] >= key) { if (v > dropped) dropped = v; return; } x = bound(z); if (x > dropped) dropped = x; } else z = ns++;
  for (i = ns - 1; i && bkey[i - 1] < key; i--) { bkey[i] = bkey[i - 1]; ABS(u8, B_ORD + i) = ABS(u8, B_ORD - 1 + i); } bkey[i] = key; ABS(u8, B_ORD + i) = z;
  ABS(u8, B_ZLINE + z) = ln; ABS(u8, B_ZF + z) = c; ABS(u8, B_ZCN + z) = cn; { u8 *l = &ABS(u8, B_EL + ((u16)z << 4)), *h = l + (B_EH - B_EL); for (i = 0; i < 16; i++) { u16 e; if (i < c || i > last) e = 0; else { e = ev[i] == -32000 ? 0 : ev[i] + 0x8000; } l[i] = (u8)e; h[i] = e >> 8; } } }
/* 0: no word can be enough */
static u8 position(void) { u8 ln, c, i, far, last, k, n; s16 v, t = (s16)(enough() - 0x8000); static u8 reach[16]; ns = 0; dropped = -32000;
  ABS(u8, B_FULL) = full; ABS(u8, B_OPEN) = !onboard; ABS(u8, B_WANT) = want; k = 0; for (i = 0; i < 27; i++) { ABS(u8, B_LSLOT + i) = 0; n = points[i]; ABS(u8, B_PTS + i) = n; ABS(u8, B_PTS + 32 + i) = n + n; ABS(u8, B_PTS + 64 + i) = n + n + n; }
  for (i = 0; i < nrack; i++) { n = rt[i]; if (n) ABS(u8, B_LSLOT + n) |= bitt[i]; else { k |= bitt[i]; for (c = 1; c < 27; c++) if (allowed[c >> 3] & bitt[c & 7]) ABS(u8, B_LSLOT + c) |= bitt[i]; } } ABS(u8, B_BLANK) = k;
  for (ln = 0; ln < NLINES; ln++) { if (stopf) return 0; if (!onboard && ln != 7) continue; if (!line_(ln)) continue; 
    far = 99; for (c = 16; c--; ) { k = fk[c]; if (k == Q_TILE || k == Q_CROSS || (!onboard && c == 7)) far = 0; else if (k == Q_SHUT) far = 99; else if (far < 99) far++; reach[c] = far; }
    for (c = 0; c < 15; c++) { if (reach[c] > nrack || (c && fk[c - 1] == Q_TILE) || fk[c] == Q_SHUT) continue; last = ends(c); if (last == 255 || ev[c] <= t || ev[c] > most) continue; start_(ln, c, last, c + reach[c]); } }
  /* those as good as the best that was left out go with it, so that none is tried twice */
  n = 0; for (i = 0; i < ns; i++) { c = ABS(u8, B_ORD + i); if (bound(c) > dropped) ABS(u8, B_ORD + n++) = c; } ABS(u8, B_N) = n; return n != 0; }
/* ---- the search: the want best plays of rk into top[], best first ---- */
static void play_of(const Hit *h, Play *q) { u8 i, k, c, sq, st; for (i = 0; i < 16; i++) q->t[i] = 0; q->eq = (s16)(h->eq - 0x8000); k = 0; if (h->ln == 255) { for (i = 0; i < nrack; i++) if (h->used & bitt[i]) q->t[k++] = rt[i]; q->dir = EXCHANGE; q->sq = 0; q->score = 0; q->len = q->n = k; return; }
  if (h->ln < 15) { sq = h->ln << 4 | h->f; st = 1; q->dir = ACROSS; } else { sq = h->f << 4 | (h->ln - 15); st = 16; q->dir = DOWN; } q->sq = sq; q->len = h->end - h->f + 1; for (i = 0, c = h->f; c <= h->end; c++, i++, sq += st) if (!let[sq]) q->t[i] = h->l[k++]; q->n = k;
  { s16 e = q->eq; if (!onboard) e -= opening(q->t, h->f, q->len); e -= fin(h->used); q->score = e >> 3; if (k == 7) q->score += 50; } }
void search(void) { u8 i; nh = 0; if (inbag >= 7) exchanges(); most = 32767; if (nrack) do { if (!position()) break; run_sweep(); most = dropped; } while (!stopf && dropped > (s16)(enough() - 0x8000));
  ntop = nh; for (i = 0; i < nh; i++) play_of(&hits[i], &top[i]); if (!ntop) { for (i = 0; i < 16; i++) top[0].t[i] = 0; top[0].eq = -32000; top[0].score = 0; top[0].dir = PASS; top[0].len = top[0].n = top[0].sq = 0; ntop = 1; } }
/* ---- are the words of pv words: it is laid for the question ---- */
LO u8 words_ok(const Play *p) { u8 i, q, s = p->sq, st = p->dir ? 16 : 1, o = 17 - st, bad = 255, k; for (i = 0; i < p->len; i++, s += st) if (p->t[i]) let[s] = p->t[i]; nq = 0; question(p->sq, st, 255, p->len, 0);
  for (i = 0, s = p->sq; i < p->len; i++, s += st) if (p->t[i]) { u8 a = s, n = 1, b = s; while (let[(u8)(a - o)]) { a -= o; n++; } while (let[(u8)(b + o)]) { b += o; n++; } if (n > 1) question(a, o, 255, n, 0); }
  words_open(); ask(0, nq); for (q = 0; q < nq; q++) if (!qr[q][0]) { bad = q; break; } if (bad != 255) { s = qs[q]; for (k = 0; k < 16; k++) badword[k] = 0; for (k = 0; k < ql[q]; k++, s += qst[q]) badword[k] = let[s]; } nq = 0;
  for (i = 0, s = p->sq; i < p->len; i++, s += st) if (p->t[i]) let[s] = 0; return bad == 255; }
