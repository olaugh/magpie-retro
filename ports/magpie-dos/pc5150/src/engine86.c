#include "engine.h"
#include <string.h>
#include "platform.h"           /* RD(a) a node's word, CHILD(a,w), NEXT(a,w), ROOT, LEAF(i) a leave's value; address type addr */
#ifdef CONSOLE_SNES      /* the search is compiled for speed; what is seldom run, for size */
#define COLD __attribute__((minsize, noinline))
#else
#define COLD
#endif
#define F_FAR 0x8000u
#define F_END 0x4000u
#define F_ACC 0x2000u
#define LETTER(w) ((u8)((w) >> 8) & 31)
u8 let[2][256], csc[2][256], bon[256], onboard; u32 CRS_AT crs[2][256];
volatile u8 simcut, cutkeys; u8 rk[27], nrack, orack[27], inbag; Play top[MAXTOP]; u8 ntop, wanted = 1; u32 plays_seen, steps; u8 badword[16];
#ifndef FASTARC
const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
#endif
static const u8 bonq[64] = {4,0,0,1,0,0,0,4, 0,3,0,0,0,2,0,0, 0,0,3,0,0,0,1,0, 1,0,0,3,0,0,0,1, 0,0,0,0,3,0,0,0, 0,2,0,0,0,2,0,0, 0,0,1,0,0,0,1,0, 4,0,0,1,0,0,0,3};
static const u8 lmul[5] = {1,2,3,1,1}, wmul[5] = {1,1,1,2,3};
u32 bit[32];
static u8 lbase[27]; static u32 rmask;
static u8 fitted;
#ifndef lval                    /* or at fixed places, for the assembly */
u8 rtile[7], full;
s16 lval[128];                  /* value of what is left, by the set of tiles used */
s16 bestleave[8];               /* best value of k tiles left */
#endif
#ifdef ASM86
u8 desc[9]; extern u32 bit8[32][2];       /* bit for the assembly, by letter << 3 */
#else
static u8 desc[9];
#endif
u8 dsum[9];  /* sums of the rack's k highest tiles */
static s16 out_bonus, stuck_cost;

/* ---- word graph ---- */
#ifdef DAWG
#include "words86.h"
#endif
#if !defined(FASTARC) && !defined(DAWG)
static addr arc(addr a, u8 l, u8 *acc) { u16 w; if (!a) return 0;
  for (;;) { w = RD(a); if (LETTER(w) == l) { *acc = (w & F_ACC) != 0; return CHILD(a, w); } if (w & F_END) { *acc = 0; return 0; } a = NEXT(a, w); } }
static u32 accepting(addr a) { u32 m = 0; u16 w; if (!a) return 0; for (;;) { w = RD(a); if (w & F_ACC) m |= bit[LETTER(w)]; if (w & F_END) return m & ALL_LETTERS; a = NEXT(a, w); } }
static u32 letters_at(addr a) { u32 m = 0; u16 w; if (!a) return 0; for (;;) { w = RD(a); m |= bit[LETTER(w)]; if (w & F_END) return m & ALL_LETTERS; a = NEXT(a, w); } }
#endif
#ifndef DAWG
COLD u8 word_ok(const u8 *w, u8 n) FAR { addr a = ROOT; u8 acc = 0; if (n < 2) return 0; while (n) { if (!a) return 0; n--; a = arc(a, w[n] & 31, &acc); } return acc; }
#endif

/* ---- board ---- */
COLD void board_clear(void) FAR { u16 i; u8 r, c, q, s;
  for (i = 0; i < 32; i++) bit[i] = (u32)1 << i;
#ifdef ASM86
  for (i = 0; i < 27; i++) { bit8[i][0] = bit[i]; bit8[i][1] = letkind[i]; }
#endif
  for (i = 0; i < 256; i++) { r = (u8)(i >> 4); c = (u8)(i & 15); let[0][i] = let[1][i] = 0; csc[0][i] = csc[1][i] = NOCROSS; bon[i] = 0;
    if (r < 15 && c < 15) { crs[0][i] = crs[1][i] = ALL_LETTERS; q = r > 7 ? 14 - r : r; s = c > 7 ? 14 - c : c; bon[i] = bonq[(u8)(q << 3) | s]; } else crs[0][i] = crs[1][i] = 0; }
  onboard = 0; }
static void cross(u8 d, u8 i) { /* the letters that fit square i of a play in direction d, by the word they make across it */
  u8 *p; u8 j, a, b, k, s;
#ifndef DAWG
  u8 acc; u16 w; addr n, m, x; u32 set;
#endif
  if (let[d][i] || (i & 15) == 15 || i >= 240) return;
  j = SWAP(i); p = let[1 - d]; a = j; while (p[(u8)(a - 1)]) a--; b = j; while (p[(u8)(b + 1)]) b++;
  if (a == b) return;
  s = 0; for (k = a; ; k++) { if (p[k] && !(p[k] & BLANK)) s += points[p[k]]; if (k == b) break; } csc[d][i] = s;
#ifdef DAWG
  crs[d][i] = fits(p, a, j, b);
#else
  n = ROOT; set = 0;
  if (a != j) { for (k = j; k != a && n; ) { k--; n = arc(n, p[k] & 31, &acc); } n = arc(n, 0, &acc);
    if (b == j) set = accepting(n);
    else if (n) for (;;) { w = RD(n); x = CHILD(n, w); m = x; acc = 0; for (k = j; k != b && m; ) { k++; m = arc(m, p[k] & 31, &acc); if (!m && k != b) acc = 0; } if (k == b && acc) set |= bit[LETTER(w)]; if (w & F_END) break; n = NEXT(n, w); } }
  else { for (k = b; k != j && n; k--) n = arc(n, p[k] & 31, &acc); set = accepting(n); }
  crs[d][i] = set;
#endif
}
void board_play(const Play *p) FAR { u8 i, s, k, d = p->dir; u8 *l = let[d], *o; if (d > DOWN) return; o = let[1 - d];
  s = d ? SWAP(p->sq) : p->sq;
  for (i = 0; i < p->len; i++) if (p->t[i]) { k = s + i; l[k] = p->t[i]; o[SWAP(k)] = p->t[i]; onboard++; }
  /* the ends of the main word change what may cross them the other way */
  cross(1 - d, SWAP((u8)(s - 1))); cross(1 - d, SWAP((u8)(s + p->len)));
  for (i = 0; i < p->len; i++) if (p->t[i]) { k = SWAP((u8)(s + i)); { u8 a = k, b = k; while (o[(u8)(a - 1)]) a--; while (o[(u8)(b + 1)]) b++; cross(d, SWAP((u8)(a - 1))); cross(d, SWAP((u8)(b + 1))); } } }

/* ---- rack and leaves ---- */
static const u32 tri[5][27] = {          /* C(t+i, i+1): a leave of tiles s0 <= s1 .. is number loff[n] + the sum of tri[i][si] */
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26},
  {0,1,3,6,10,15,21,28,36,45,55,66,78,91,105,120,136,153,171,190,210,231,253,276,300,325,351},
  {0,1,4,10,20,35,56,84,120,165,220,286,364,455,560,680,816,969,1140,1330,1540,1771,2024,2300,2600,2925,3276},
  {0,1,5,15,35,70,126,210,330,495,715,1001,1365,1820,2380,3060,3876,4845,5985,7315,8855,10626,12650,14950,17550,20475,23751},
  {0,1,6,21,56,126,252,462,792,1287,2002,3003,4368,6188,8568,11628,15504,20349,26334,33649,42504,53130,65780,80730,98280,118755,142506}};
static const u32 loff[6] = {0, 0, 27, 405, 4059, 31464};
#ifndef LEAVE6
static const s16 w6[6] = {-24, -5, -90, 159, -207, 239};      /* eighths*256/... : weights of the sums over a 6-tile leave's subsets of 1-5 */
#endif
#ifndef NOPOOL
/* The leaves are worth what they are with a full bag to draw from. As MAGPIE's pool shift does, for a full rack and 7 or more in the bag: a leave of n
   tiles gains (7 - n) * the sum, over every tile, of (its share of the unseen tiles - its share of a full bag) * the value of the leave with that tile as
   well. A leave of 5 would need those of 6: it takes the mean of its leaves of 4 instead. poolw: the shares, in 1024ths */
static const u8 dist[27] = {2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
static const u8 share[27] = {21,92,21,21,41,123,21,31,21,92,10,10,41,20,61,82,21,10,61,41,61,41,20,20,10,21,10};
#ifndef poolw
s16 poolw[27];
#endif
static void pool_weights(void) { static s8 un[27]; static u16 mul[13]; u8 i, t, u = 0; u16 r, a; const u8 *p = let[0];
  for (t = 0; t < 27; t++) un[t] = dist[t] - rk[t]; for (i = 240; i; i--) if ((t = *p++) != 0) un[t & BLANK ? 0 : t]--; for (t = 0; t < 27; t++) u += un[t];
  r = (u16)(65535u / u); a = 32; for (i = 0; i < 13; i++) { mul[i] = a >> 6; a += r; } for (t = 0; t < 27; t++) poolw[t] = (s16)mul[un[t]] - share[t]; }
#endif
#ifdef LEAVES4
#include "leaves86.h"
#elif !defined(LEAVES) || defined(CHECKL)
/* the value of every leave of the rack, rtile and nrack, into lval by the tiles used, and the best of each size. The consoles have it in assembly */
#ifdef VARIANT
extern int poolmode;    /* the largest leave whose shift is worked out from the table, 0 no shift; larger ones take the mean of their parts' */
#endif
static void leaves_c(u8 pool) { static u8 cnt[128]; static u32 ixs[64]; static s16 sum[7][6]; u8 i, j, n, m, h = 1, top_t = 0; s16 v; u32 ix;
  for (i = 0; i < 8; i++) bestleave[i] = -32000;
  for (i = 0; i < 7; i++) for (j = 0; j < 6; j++) sum[i][j] = 0;
  cnt[0] = 0; lval[full] = 0;
  for (m = 1; m <= full && m; m++) { /* m: the tiles left */
    n = cnt[m] = (u8)(cnt[m >> 1] + (m & 1)); if (n > 5) continue; while (m >= (u8)(h + h) && h < 64) { h += h; top_t++; } j = m ^ h; /* all but the last tile, done before */ ix = tri[n - 1][rtile[top_t]]; if (j) ix += ixs[j]; if (m < 64) ixs[m] = ix;
    v = LEAF(ix + loff[n]); lval[full ^ m] = v; for (i = 0; i < nrack; i++) if (!(m >> i & 1)) sum[i][n] += v; if (m == full) break; }
#ifdef LEAVE6
  for (i = 0; i < nrack; i++) if (nrack == 7) lval[1 << i] = LEAVE6(rtile, i);
#else
  if (nrack == 7) for (i = 0; i < 7; i++) { s32 q = w6[0]; for (j = 1; j < 6; j++) q += (s32)w6[j] * sum[i][j]; v = (s16)(q >> 8);
#ifdef BOTH6
    if (full6) v = leave6(rtile, i);
#endif
    lval[1 << i] = v; }
#endif
  if (nrack == 7) lval[0] = 0;
#ifndef NOPOOL
  if (pool) { static s16 f[128]; u8 at, t, s[4]; s32 q; for (m = 0; m < 127; m++) { n = cnt[m]; if (n > 5) continue; at = 0; for (i = 0; i < 7; i++) if (m >> i & 1) { if (at < 4) s[at] = rtile[i]; at++; }
    if (n == 5) { v = 0; for (i = 0; i < 7; i++) if (m >> i & 1) v += f[m ^ (1 << i)]; lval[127 ^ m] += (s16)(v * 13) >> 5; continue; }      /* 13/32: 2 x a fifth */
#ifdef VARIANT
    if (n > poolmode) { static const u8 part[5] = {0, 0, 128, 85, 64}; v = 0; for (i = 0; i < 7; i++) if (m >> i & 1) v += f[m ^ (1 << i)]; f[m] = (s16)((s32)v * part[n] >> 8); lval[127 ^ m] += (s16)(7 - n) * f[m]; continue; }
#endif
    ix = loff[n + 1]; for (i = 0; i < n; i++) ix += tri[i + 1][s[i]]; at = 0; q = 0;
    for (t = 0; t < 27; t++) { while (at < n && s[at] < t) { ix -= tri[at + 1][s[at]]; ix += tri[at][s[at]]; at++; } q += (s32)poolw[t] * LEAF(ix + tri[at][t]); }
    f[m] = (s16)(q >> 10); lval[127 ^ m] += (s16)(7 - n) * f[m]; } }
#endif
  for (m = 0; ; m++) { n = cnt[m]; if (n < 6 || (n == 6 && nrack == 7)) { v = lval[full ^ m]; if (v > bestleave[n]) bestleave[n] = v; } if (m == full) break; } }
#endif
#ifndef LEAVES
#define LEAVES(pool) leaves_c(pool)
#endif
#ifdef CHECKL           /* a test build of its own, or with the search's */
/* the same leaves in C, and whether the assembly's differ */
volatile u16 ck_racks, ck_pools, ck_rwrong, ck_rfirst[5];
static void ck_leaves(u8 pool) { static s16 l[128], b[8]; u8 i, n; for (i = 0; i < 128; i++) l[i] = lval[i]; for (i = 0; i < 8; i++) b[i] = bestleave[i]; leaves_c(pool); ck_racks++; ck_pools += pool; 
  for (i = 0; ; i++) { n = 0; { u8 z = i; for (; z; z >>= 1) n += z & 1; } if ((nrack == 7 || nrack - n < 6) && l[i] != lval[i]) break; if (i == full) { i = 255; break; } }
  if (i == 255) { for (n = 0; n < 8; n++) if (b[n] != bestleave[n]) break; if (n < 8) i = 128 + n; } if (i != 255) if (!ck_rwrong++) { ck_rfirst[0] = i; ck_rfirst[1] = i < 128 ? l[i] : b[i - 128]; ck_rfirst[2] = i < 128 ? lval[i] : bestleave[i - 128]; ck_rfirst[3] = ck_racks; ck_rfirst[4] = pool; } }
#endif
#ifdef VARIANT
extern int poolmode;
#endif
void rack_set(const u8 *r) FAR { u8 t, i, j, n, pool = 0;
  nrack = 0; rmask = 0; for (t = 0; t < 27; t++) { rk[t] = r[t]; lbase[t] = nrack; for (i = 0; i < r[t]; i++) rtile[nrack++] = t; if (r[t]) rmask |= bit[t]; }
  if (rk[0]) rmask |= ALL_LETTERS;
  full = (u8)((1 << nrack) - 1);
  if (inbag) {        /* with the bag empty a leave is worth its points */
#ifndef NOPOOL
#ifdef VARIANT
    if (poolmode && nrack == 7 && inbag >= 7 && !nerf) { pool = 1; pool_weights(); }
#else
    if (nrack == 7 && inbag >= 7 && !nerf) { pool = 1; pool_weights(); }
#endif
#endif
    LEAVES(pool);
#ifdef CHECKL
    ck_leaves(pool);
#endif
  }
  /* the rack's tiles by points, for the bounds */
  n = 0; for (i = 11; i--; ) for (j = 0; j < nrack; j++) if (points[rtile[j]] == i) desc[n++] = i;
  dsum[0] = 0; for (i = 0; i < 8; i++) dsum[i + 1] = dsum[i] + (i < nrack ? desc[i] : 0);
  if (!inbag) { s16 o = 0; for (t = 0; t < 27; t++) for (i = 0; i < orack[t]; i++) o += points[t]; out_bonus = o << 4; /* o wide from the start: SDCC 4.6 shifts a widened byte in 8 bits */ } }
/* near the end of the bag: what it is worth to leave so many tiles in it, or none and so many on the rack. Eighths, by tiles left in
   the bag + 7, from MAGPIE's fitted tables. Plays only, not exchanges, and not for the rated players, who were measured without */
#ifdef DICT_BOTH
static const s8 pegx[2][13] = {{0, 92, 58, 17, -11, -31, -44, -29, 102, 97, 68, 31, 4}, {0, 75, 46, 2, -27, -47, -62, -49, 108, 106, 82, 39, 7}};
#define pegadj pegx[dict]
#elif defined(DICT_CSW24)
static const s8 pegadj[13] = {0, 75, 46, 2, -27, -47, -62, -49, 108, 106, 82, 39, 7};
#else
static const s8 pegadj[13] = {0, 92, 58, 17, -11, -31, -44, -29, 102, 97, 68, 31, 4};
#endif
s16 peg_value(u8 n) FAR { u8 i = inbag + 7 - n; return inbag && !nerf && i < 13 ? pegadj[i] : 0; }
static s16 leave_value(u8 used, u8 n) { u8 i; s16 s; if (inbag) return lval[used] + peg_value(n); if (n == nrack) return out_bonus; s = 0; for (i = 0; i < nrack; i++) if (!(used >> i & 1)) s += points[rtile[i]]; return -(s << 4) - 80; }
/* vowels beside double letters on the first play */
COLD static s16 opening(const u8 *t, u8 c, u8 len) { s16 v = 0; for (; len--; c++, t++) if ((c == 2 || c == 6 || c == 8 || c == 12)) switch (*t & 31) { case 1: case 5: case 9: case 15: case 21: v -= 6; } return v; }

/* ---- generation ---- */
#define LEFTWARD 255       /* from: the word's first square, once its left end is fixed */
static u32 allowed = ALL_LETTERS;       /* what a blank may be */
static u8 *L, *X; static u32 *S; static u8 D, A, LEFT, line;
#ifdef ASM86
static u8 strip[16]; s16 thresh;       /* gen86.asm's too */
#else
static u8 strip[16]; static s16 thresh;
#endif
static u8 used, laid; static u32 anchorset;
/* ---- a blank for want of time. 1: it becomes a tile of the likeliest letter, worth nothing. More: only the letters of the rack
   and that many of the likeliest others are let on the squares ---- */
#ifdef CHECK
static u8 chk; static void check_note(const Play *q); static void check_anchor(u8 d, u8 i, u8 lft);
#endif
u8 blanks; static u8 sub[2] = {255, 255}; static s16 like[27];
#define SUBBED(l) ((l) == sub[0] || (l) == sub[1])
/* what each letter not among the n tiles of k would add: the sum of the leaves of five tiles (or all) that hold it */
#ifdef LEAVES4           /* the table has no leaves of five */
#define LIKE 3
#else
#define LIKE 4
#endif
COLD static void likes(const u8 *k, u8 n) { static u8 s[LIKE + 1]; u8 l, m, i, c, at, z = n < LIKE ? n : LIKE; u32 ix; for (l = 1; l < 27; l++) like[l] = 0;
  for (m = 0; m < (u8)(1 << n); m++) { c = 0; for (i = 0; i < n; i++) if (m >> i & 1) { if (c == LIKE) { c = LIKE + 1; break; } s[c++] = k[i]; } if (c != z) continue;
    ix = loff[z + 1]; for (i = 0; i < z; i++) ix += tri[i + 1][s[i]]; at = 0; for (l = 1; l < 27; l++) { while (at < z && s[at] < l) { ix -= tri[at + 1][s[at]]; ix += tri[at][s[at]]; at++; } like[l] += LEAF(ix + tri[at][l]); } }
  for (i = 0; i < n; i++) like[k[i]] = -32000; }
COLD static u8 liked(void) { u8 l, b = 1; for (l = 2; l < 27; l++) if (like[l] > like[b]) b = l; like[b] = -32000; return b; }
static void place(Play *q) { u8 i;
#ifdef CHECK
  if (chk) { check_note(q); return; }
#endif
  if (sub[0] != 255) for (i = 0; i < q->len; i++) if (SUBBED(q->t[i])) q->t[i] |= BLANK;
  if (nerf) { thresh = nerf_place(q); return; } if (ntop < wanted) ntop++; for (i = ntop - 1; i && top[i - 1].eq < q->eq; i--) top[i] = top[i - 1]; top[i] = *q; if (ntop == wanted) thresh = top[ntop - 1].eq;
#ifdef DAWG
  if (simcut) thresh = 32767;       /* time is up: halt86 */
#endif
  }
static void record(u8 a, u8 b, s16 ms, s16 cs, u8 wm) { static Play q; s16 e, sc; u8 i, n;
  plays_seen++; if (laid == 1 && D && X[line | A] != NOCROSS) return;  /* the same tile, found across */
  sc = ms; if (wm > 1) { sc = 0; for (i = wm; i; i--) sc += ms; } sc += cs; if (laid == 7) sc += 50;
  e = (s16)(sc << 3) + leave_value(used, laid); if (onboard && e <= thresh) return;
  n = b - a + 1; if (!onboard) { e += opening(strip + a, a, n); if (e <= thresh) return; }
  q.eq = e; q.score = sc; q.sq = D ? SWAP((u8)(line | a)) : (u8)(line | a); q.dir = D; q.len = n; q.n = laid; for (i = 0; i < n; i++) q.t[i] = strip[a + i]; for (; i < 16; i++) q.t[i] = 0; place(&q); }
#ifdef FASTGEN  /* the console's own search: it needs the line laid out square by square, and every leave with the bingo in it */
s16 fin[128];
static void prepare(void) { u8 i, t; if (inbag) { s16 pv[8]; for (i = 0; i <= nrack; i++) pv[i] = peg_value(i); for (i = 0; ; i++) { u8 z = 0; for (t = i; t; t >>= 1) z += t & 1; fin[i] = lval[i] + pv[z]; if (i == full) break; } }
  else { u8 h = 0; s16 v = 0; for (t = 0; t < nrack; t++) v += points[rtile[t]]; fin[0] = -(v << 4) - 80;
    for (t = 0, h = 1; t < nrack; t++, h <<= 1) { v = points[rtile[t]] << 4; for (i = 0; i < h; i++) fin[i | h] = fin[i] + v; } fin[full] = out_bonus; }
  if (nrack == 7) fin[127] += 400; }
#include FASTGEN
#endif
#ifdef DAWG
#elif !defined(FASTGEN) || defined(CHECK)
static void right(u8 c, addr a, u8 from, s16 ms, s16 cs, u8 wm);
static void left(u8 c, addr a, s16 ms, s16 cs, u8 wm);
/* a tile laid on c: its points, then on from there */
static void lay(u8 c, u16 w, addr ch, u8 t, u8 from, s16 ms, s16 cs, u8 wm) { u8 b = bon[line | c], v, x, l = LETTER(w); addr s; u16 z;
  v = 0; if (!(t & BLANK) && !SUBBED(l)) { v = points[l]; if (b == 1) v += v; else if (b == 2) v = v + v + v; }
  ms += v; x = X[line | c]; if (x != NOCROSS) { x += v; cs += x; if (b >= 3) { cs += x; if (b == 4) cs += x; } } if (b >= 3) wm = b == 3 ? wm + wm : wm + wm + wm;
  strip[c] = t; laid++;
  if (from == LEFTWARD) { if ((w & F_ACC) && !L[line | (u8)(A + 1)]) record(c, A, ms, cs, wm);
    if (ch) { if (c != LEFT) left(c - 1, ch, ms, cs, wm); z = RD(ch); if (!LETTER(z)) { s = CHILD(ch, z); if (s) right(A + 1, s, c, ms, cs, wm); } } }
  else { if ((w & F_ACC) && !L[line | (u8)(c + 1)]) record(from, c, ms, cs, wm); if (ch) right(c + 1, ch, from, ms, cs, wm); }
  laid--; }
static void tiles(u8 c, addr a, u8 from, s16 ms, s16 cs, u8 wm, u32 set) { u16 w; u8 l, u = used, k; addr ch;
  for (;;) { w = RD(a); l = LETTER(w); steps++;
    if (l && (set & bit[l])) { ch = CHILD(a, w);
      if (rk[l]) { k = --rk[l]; used = u | (u8)(1 << (lbase[l] + k)); lay(c, w, ch, l, from, ms, cs, wm); rk[l]++; }
      if (rk[0]) { k = --rk[0]; used = u | (u8)(1 << k); lay(c, w, ch, l | BLANK, from, ms, cs, wm); rk[0]++; } used = u; }
    if (w & F_END) return; a = NEXT(a, w); } }
static void left(u8 c, addr a, s16 ms, s16 cs, u8 wm) { u32 s = S[line | c] & rmask; if (c == A) s &= anchorset; if (s && laid < nrack) tiles(c, a, LEFTWARD, ms, cs, wm, s); }
static void right(u8 c, addr a, u8 from, s16 ms, s16 cs, u8 wm) { u8 t, l; u16 w; addr ch; u32 s; 
  while ((t = L[line | c]) != 0) { l = t & 31; for (;;) { w = RD(a); steps++; if (LETTER(w) == l) break; if (w & F_END) return; a = NEXT(a, w); } if (!(t & BLANK)) ms += points[l]; strip[c] = 0;
    if ((w & F_ACC) && laid && !L[line | (u8)(c + 1)]) record(from, c, ms, cs, wm); a = CHILD(a, w); if (!a) return; c++; }
  s = S[line | c] & rmask; if (s && laid < nrack) tiles(c, a, from, ms, cs, wm, s); }
#endif
#ifndef FASTGEN
#define RIGHT(a, c, ms) right(A, a, c, ms, 0, 1)
#define LEFTGEN left(A, ROOT, 0, 0, 1)
#define PREPARE
#endif
#ifdef CHECK
#define INC(m) if (chk == 1) right(A, a, c & 15, ms, 0, 1); else
#define INC2 if (chk == 1) left(A, ROOT, 0, 0, 1); else
#else
#define INC(m)
#define INC2
#endif
static void setline(u8 d, u8 ln) { fitted = 0; D = d; line = ln; L = let[d]; X = csc[d]; S = crs[d]; }
#ifndef DAWG
static void anchor(u8 d, u8 i, u8 lft) { u8 c, acc; addr a; s16 ms = 0; setline(d, i & 0xF0); A = i & 15; LEFT = lft; used = 0; laid = 0;
  if (A && L[(u8)(i - 1)]) { a = ROOT; for (c = i; (c & 15) && L[(u8)(c - 1)]; ) { c--; a = arc(a, L[c] & 31, &acc); if (!a) return; if (!(L[c] & BLANK)) ms += points[L[c]]; strip[c & 15] = 0; } a = arc(a, 0, &acc); if (a) { INC(1) RIGHT(a, c & 15, ms); } return; }
  anchorset = ALL_LETTERS; if (L[(u8)(i + 1)]) { a = ROOT; for (c = i + 1; L[(u8)(c + 1)]; c++) ; for (; c != i && a; c--) a = arc(a, L[c] & 31, &acc); anchorset = letters_at(a); }
  INC2 LEFTGEN; }
#endif

/* ---- bounds: no play through an anchor can have more equity than this ----
   Squares nothing crosses can hold any tile: at best the highest tiles on the best letter squares. One that a word crosses holds
   at most the highest tile that fits it. */
#ifndef MAXANCHOR
#define MAXANCHOR 150     /* the same on every console: it decides the order of the search, and so which of two equal plays is found first */
#endif
static u8 asq[MAXANCHOR], aleft[MAXANCHOR], nanchor;   /* aleft: with the direction << 4 */
 static s16 abound[MAXANCHOR]; static s16 bestb;
typedef struct { s16 p, b; u8 w, n, m, n2, n3; } Span;          /* fixed points, points across; word multiplier; tiles, free ones, on DL or better, on TL */
#ifndef FIT
s16 keepval[8];
#endif
/* keepval: the most that leaving k tiles can be worth, with 50 points for no tiles left of seven; in the endgame, the least it can cost */
/* the line as the bounds see it, worked out once: what every square adds */
#define Q_SHUT 0                /* nothing on the rack fits */
#define Q_TILE 1                /* a tile: sp its points */
#define Q_FREE 2                /* no word across: +1 on a DL, +2 on a TL */
#define Q_CROSS 5               /* sp the points of the best tile that fits, sb what the word across makes */
typedef struct { u8 k, w; u16 p; s16 b; u16 spare; } Fit;       /* k: Q_, w: word multiplier, p and b as above. The consoles' assembly knows it */
#ifndef FIT
Fit fit[16];
#define FIT fit
#endif
static void fitline(void) { u8 c, i, b, v, x, t, k; u32 q; Fit *f = FIT; fitted = 1;
  for (c = 0; c < 15; c++, f++) { i = line | c; if ((k = L[i]) != 0) { f->k = Q_TILE; f->p = k & BLANK ? 0 : points[k]; continue; }
    b = bon[i]; x = X[i]; f->w = wmul[b];
    if (x == NOCROSS) { f->k = b == 1 ? Q_FREE + 1 : b == 2 ? Q_FREE + 2 : Q_FREE; continue; }
    q = S[i] & rmask; if (!q) { f->k = Q_SHUT; continue; }
    v = 0; for (t = 0; t < nrack; t++) { k = rtile[t]; if (points[k] > v && (q & bit[k])) v = points[k]; } if (b == 1) v += v; else if (b == 2) v = v + v + v;
    f->k = Q_CROSS; f->p = v; { s16 z = x + v, y = z; if (b >= 3) y += z; if (b == 4) y += z; f->b = y; } }
  f->k = Q_SHUT; }
#if !defined(SHADOW) || defined(CHECK)
static void grow(Span *s, const Fit *f) { u8 k = f->k, w = f->w; s->n++; if (w > 1) s->w = w == 2 ? s->w + s->w : s->w + s->w + s->w;
  if (k == Q_CROSS) { s->p += f->p; s->b += f->b; } else { s->m++; if (k > Q_FREE) { s->n2++; if (k > Q_FREE + 1) s->n3++; } } }
static void bound(const Span *s) { s16 v = s->p + dsum[s->m] + dsum[s->n2] + dsum[s->n3], t = v; u8 i; for (i = s->w; i > 1; i--) t += v; t += s->b; t <<= 3; t += keepval[nrack - s->n]; if (t > bestb) bestb = t; }
static void sright(Span s, const Fit *f) { /* s covers up to the square before f */
  for (;;) { while (f->k == Q_TILE) { s.p += f->p; f++; } bound(&s); if (s.n == nrack || !f->k) return; grow(&s, f); f++; } }
static s16 shadow_c(u8 a, u8 lft) { Span s; u8 c = a; const Fit *f = FIT + a, *g = f; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; bestb = -32000;
  if (!g->k) return bestb; if (a && g[-1].k == Q_TILE) { while (c && g[-1].k == Q_TILE) { c--; g--; s.p += g->p; } lft = c; }
  grow(&s, f); for (;;) { sright(s, f + 1); if (c == lft || s.n == nrack) return bestb; c--; g--; if (!g->k) return bestb; grow(&s, g); } }
#endif
#ifndef SHADOW
#define SHADOW(a, l) shadow_c(a, l)
#define SHADOWPREP
#endif
#ifdef CHECK
volatile u16 ck_shadows, ck_swrong, ck_sfirst[4];
#endif
static s16 shadow(u8 a, u8 lft) { if (!fitted) fitline();
#ifdef CHECK
  { s16 x = shadow_c(a, lft), y = SHADOW(a, lft); ck_shadows++; if (x != y) { if (!ck_swrong) { ck_sfirst[0] = (u16)D << 8 | line | a; ck_sfirst[1] = lft; ck_sfirst[2] = x; ck_sfirst[3] = y; } ck_swrong++; } return x; }
#else
  return SHADOW(a, lft);
#endif
}
COLD static void exchanges(void) { u8 m, i, n; static Play q; for (m = 1; m <= full && m; m++) { /* m: used. One mask for each distinct choice */
    if (lval[m] <= thresh) { if (m == full) break; continue; }
    for (i = 0; i + 1 < nrack; i++) if (rtile[i] == rtile[i + 1] && (m >> i & 1) && !(m >> (i + 1) & 1)) break; if (i + 1 < nrack) { if (m == full) break; continue; }
    if (lval[m] > thresh) { n = 0; for (i = 0; i < 16; i++) q.t[i] = 0; for (i = 0; i < nrack; i++) if (m >> i & 1) q.t[n++] = rtile[i]; q.eq = lval[m]; q.score = 0; q.sq = 0; q.dir = EXCHANGE; q.len = q.n = n; place(&q); } if (m == full) break; } }
#ifdef CLOCKS
void think_tick(void) FAR;
#define TICK think_tick()
#else
#define TICK
#endif
#ifdef CHECK
/* The test build has the search in C as well, and after an anchor is searched does it again both ways with every play above a
   level noted: the same number, and the same sums over all that is in them, whatever the order. chk: 1 C, 2 assembly */
volatile u16 ck_searches, ck_wrong, ck_first[6]; volatile u32 ck_plays; static u32 ck_sum; static u16 ck_n; static u8 ck_d, ck_i, ck_l;
static void check_note(const Play *q) { u8 i; u16 h = (u16)q->eq; h = (h << 5 | h >> 11) ^ (u16)q->score; h = (h << 5 | h >> 11) ^ q->sq; h = (h << 5 | h >> 11) ^ (u16)(q->dir << 8 | q->len << 4 | q->n);
  for (i = 0; i < 16; i++) h = (h << 5 | h >> 11) + q->t[i]; ck_n++; ck_sum += (u32)h * 3 ^ h; }
static void check_anchor(u8 d, u8 i, u8 lft) { s16 keep = thresh, lev[3]; u8 j; u32 s; u16 n; lev[0] = -32000; lev[1] = keep; lev[2] = keep - 80;
  for (j = 0; j < 3; j++) { thresh = lev[j]; if (j == 0 && rk[0] && (ck_searches & 7)) continue; ck_searches++; ck_n = 0; ck_sum = 0; chk = 1; anchor(d, i, lft); s = ck_sum; n = ck_n; ck_n = 0; ck_sum = 0; chk = 2; anchor(d, i, lft); chk = 0; ck_plays += n;
    if (s != ck_sum || n != ck_n) { if (!ck_wrong) { ck_first[0] = (u16)d << 8 | i; ck_first[1] = lft; ck_first[2] = n; ck_first[3] = ck_n; ck_first[4] = lev[j]; ck_first[5] = j; } ck_wrong++; } }
  thresh = keep; }
#endif
#ifdef DAWG
#ifdef ASM86
#include "fast86.h"
#else
#include "search86.h"
#endif
#else
static void search(void) { u8 d, r, c, i, lft, b; s16 v; nanchor = 0;
  PREPARE;
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  SHADOWPREP;
  if (!onboard) { setline(0, 0x70); asq[0] = 0x77; aleft[0] = 0; abound[0] = 32000; nanchor = 1; }
  else for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { TICK; if (simcut) return; setline(d, r << 4); lft = 0; for (c = 0; c < 15; c++) { i = line | c; if (L[i]) continue;
        if (X[i] != NOCROSS || L[(u8)(i + 1)] || L[(u8)(i - 1)]) { v = shadow(c, lft); if (v > thresh) { if (nanchor == MAXANCHOR) { anchor(d, i, lft); setline(d, r << 4); } else { asq[nanchor] = i; aleft[nanchor] = (u8)(d << 4) | lft; abound[nanchor++] = v; } } lft = c + 1; } } }
  while (nanchor) { TICK; if (simcut) return; b = 0; for (i = 1; i < nanchor; i++) if (abound[i] > abound[b]) b = i; if (abound[b] <= thresh) break;
#ifdef CHECK
    ck_d = aleft[b] >> 4; ck_i = asq[b]; ck_l = aleft[b] & 15;
#endif
    anchor(aleft[b] >> 4, asq[b], aleft[b] & 15); nanchor--; asq[b] = asq[nanchor]; aleft[b] = aleft[nanchor]; abound[b] = abound[nanchor];
#ifdef CHECK
    check_anchor(ck_d, ck_i, ck_l);
#endif
    }
  }
#endif
void generate(void) FAR { u8 i; u32 all = rmask; ntop = 0; thresh = -32000; plays_seen = 0; steps = 0;
  if (nerf) nerf_start(); if (inbag >= 7) exchanges();
  if (nrack) { u8 b = rk[0], n = nrack - b, k[7], keep[2], m, j;
    if (blanks && b && n) { for (i = 0; i < n; i++) k[i] = rtile[b + i]; likes(k, n); rmask = 0; for (i = 0; i < n; i++) rmask |= bit[k[i]];
      if (blanks > 1) { for (i = blanks; i; i--) rmask |= bit[liked()]; allowed = rmask; }
      else { for (j = 0; j < b; j++) { m = liked(); sub[j] = m; keep[j] = lbase[m]; if (j + 1 < b) { for (i = n; i && k[i - 1] > m; i--) k[i] = k[i - 1]; k[i] = m; likes(k, n + 1); } }
        for (j = 0; j < b; j++) { m = sub[j]; rk[m] = 1; lbase[m] = j; rmask |= bit[m]; } rk[0] = 0; } }
    search(); rmask = all; allowed = ALL_LETTERS; if (sub[0] != 255) { for (j = 0; j < b; j++) { rk[sub[j]] = 0; lbase[sub[j]] = keep[j]; sub[j] = 255; } rk[0] = b; } }
  if (nerf) nerf_finish();
  if (!ntop) { for (i = 0; i < 16; i++) top[0].t[i] = 0; top[0].eq = -32000; top[0].score = 0; top[0].dir = PASS; top[0].len = top[0].n = 0; top[0].sq = 0; ntop = 1; } }

/* ---- a play the player lays ---- */
s16 leave_after(const Play *p) FAR { u8 i, t, u = 0; static u8 c[27]; for (i = 0; i < 27; i++) c[i] = rk[i]; for (i = 0; i < p->len; i++) { t = p->t[i]; if (p->dir != EXCHANGE && !t) continue; if (t & BLANK) t = 0; c[t]--; u |= (u8)(1 << (lbase[t] + c[t])); } return p->dir == EXCHANGE ? lval[u] : leave_value(u, p->n); }
static u8 span(const u8 *l, u8 i, u8 *w) { u8 n = 0; while (l[(u8)(i - 1)]) i--; while (l[i] && n < 15) w[n++] = l[i++] & 31; return n; }
COLD u8 check_play(const u8 *sq, const u8 *tile, u8 n, Play *p) FAR { u8 i, j, d, lo, hi, k, touch = 0, b, v, x, wm = 1, r = OK; s16 ms = 0, cs = 0; u8 *l;
  if (!n) return E_LINE; d = ACROSS; if (n > 1) { if ((sq[0] ^ sq[1]) & 0xF0) d = DOWN; }
  for (i = 1; i < n; i++) if (d ? ((sq[i] ^ sq[0]) & 15) : ((sq[i] ^ sq[0]) & 0xF0)) return E_LINE;
  if (n == 1) { j = SWAP(sq[0]); if (!let[0][(u8)(sq[0] - 1)] && !let[0][(u8)(sq[0] + 1)] && (let[1][(u8)(j - 1)] || let[1][(u8)(j + 1)])) d = DOWN; }
  l = let[d]; lo = 255; hi = 0; for (i = 0; i < n; i++) { j = d ? SWAP(sq[i]) : sq[i]; if (j < lo) lo = j; if (j > hi) hi = j; }
  k = 0; for (j = lo; ; j++) { if (l[j]) touch = 1; else k++; if (j == hi) break; } if (k != n) return E_GAP;
  while (l[(u8)(lo - 1)]) { lo--; touch = 1; } while (l[(u8)(hi + 1)]) { hi++; touch = 1; }
  for (i = 0; i < 16; i++) p->t[i] = 0;
  for (i = 0; i < n; i++) { j = d ? SWAP(sq[i]) : sq[i]; p->t[(u8)(j - lo)] = tile[i]; if (csc[d][j] != NOCROSS) touch = 1; if (!onboard && sq[i] == 0x77) touch = 1; }
  if (!touch) return E_TOUCH;
  p->dir = d; p->sq = d ? SWAP(lo) : lo; p->len = hi - lo + 1; p->n = n;
  for (i = 0; i < p->len; i++) { j = lo + i; k = p->t[i]; b = 0; if (!k) k = l[j]; else { b = bon[j]; if (b >= 3) wm = b == 3 ? wm + wm : wm + wm + wm; }
    v = 0; if (!(k & BLANK)) { v = points[k]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } ms += v;
    if (p->t[i] && (x = csc[d][j]) != NOCROSS) { x += v; cs += x; if (b >= 3) cs += x; if (b == 4) cs += x;
      if (r == OK && !(crs[d][j] & bit[k & 31])) { r = E_WORD; for (v = 0; v < 16; v++) badword[v] = 0; let[1 - d][SWAP(j)] = k; span(let[1 - d], SWAP(j), badword); let[1 - d][SWAP(j)] = 0; } } }
  { static u8 w[16]; for (i = 0; i < 16; i++) w[i] = 0; for (i = 0; i < p->len; i++) w[i] = (p->t[i] ? p->t[i] : l[(u8)(lo + i)]) & 31; if (p->len > 1 && !word_ok(w, p->len)) { r = E_WORD; for (i = 0; i < 16; i++) badword[i] = w[i]; } if (p->len < 2) r = E_WORD; }
  p->score = cs; for (i = wm; i; i--) p->score += ms; if (n == 7) p->score += 50; p->eq = (s16)(p->score << 3) + leave_after(p); if (!onboard) p->eq += opening(p->t, lo & 15, p->len); return r; }
