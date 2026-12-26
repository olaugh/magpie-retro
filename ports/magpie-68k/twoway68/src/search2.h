/* The two-way search of the 68000 machines with 2 MB: magpie-68k/engine's search68.h, with a second graph that reads words from their last letter.
   What a rack can spell on open squares is worked out once for all lines, level by level: level k holds every way to lay k tiles that begins a word (side 0), or ends one
   (side 1), with its node and the letters that may go on. A play from square s to square e is found by the walk forward from s, on from the entries of level k, where k open squares
   lie before the first that is crossed or holds a tile; or by the walk backward from e, on from those of the other side. The walk forward finds the plays from s to all its ends at
   once, the one backward those to e from all its starts, as far as their bounds still promise something.
   Without a blank the walk forward is nearly always the cheaper, so starts alone are queued by their best bound. With one, the bound of every pair is kept; when a start comes up, its best pair
   may go either way: whichever walk a small table (cost2.h) says is cheaper. The plan is that of magpie-68k/twoway ("direction for each run").
   The C below is what the assembly (search2.s) does; CHECK68 runs both and compares */
#ifndef PRES
#define PRES 5400                /* entries of a side: 20 bytes each */
#endif
#ifndef LEVELS
#define LEVELS 7
#endif
typedef struct { u32 node; s16 sum; u16 at; u8 t[7], spare; } Pre;    /* sum: eighths, the tiles' points; at: 8 x the tiles used, their place in st68; t: the tiles, the first laid first. The letters that go on are apart (Side.sets), so that a list of them is tested at 28 clocks each */
typedef struct { s16 fin; u8 used, left; u32 letters; } St;     /* fin: eighths, what these tiles used add to the score; letters: of those left, all bits with a blank */
typedef struct { u32 set; const s16 *pts; s16 across; u16 kind; u8 tile, laid; s16 tpts; } Sq;       /* across: eighths or -1; kind: 1 double word, 2 triple, + 4 if a word crosses; pts: eighths by letter */
typedef struct { u16 off; const s16 *pts; } Fix;
struct { s16 thresh; u8 opens, laid; Sq *lim, *conn, *from; const Pre *cur; u32 *sets; Pre *rest; u32 want; s16 wm, spare2; Fix fix[8]; u8 slot[32]; u16 take[128]; const struct Start_ *z; u32 mask; } GEN;
/* lim: the last square worth reaching (NONE: none); conn: the first that joins the word to the board; from: the word's first square, the way it is read; cur: the entry a word goes on from, with laid tiles;
   wm: word multiplier of the squares before, less 1; fix: which of cur's tiles lie on letter bonuses, and what they gain, ending in off 0; z: the start or end whose walk it is; mask: the rack's letters; slot: the places of a letter's tiles in the set; take: 8 x the highest bit */
typedef struct { u32 root; u32 *sets; Pre *rest; u16 lev[LEVELS + 3]; u8 levels, fullup; } Side; Side side[2];  /* level k: from lev[k], ending in a set of all bits */
u32 *sets2; Pre *rest2;         /* room for PRES of each and side */
St st68[128]; s16 pt68[3][32]; static const s16 nopts[32]; struct { Sq wall, q[30][17]; } sqr; u8 sqdone[30]; static Sq open_[17]; static s8 stp;    /* stp: 1 read from the start, -1 from the end */
#define PAST(q) (stp > 0 ? (q) >= GEN.lim : (q) <= GEN.lim)
#define NONE(s) ((s) > 0 ? (Sq *)0 : (Sq *)~0UL)
#define MAXSTART 250
typedef struct Start_ { s16 e[15]; u8 sq, next, last, d, back; } Start; static Start start[MAXSTART + 1]; u8 bucket[256];      /* e: the best that a word from here that ends at a square or beyond it can be */
static u8 covered[30][15], coverb[30][15];     /* both ways: 1 + the last end that a walk from this start has looked for; the first start that a walk from this end has */
static s16 bnd[30][15][15]; static u8 lastend[30][15], before[30][16], after[30][15], opens[30][16];   /* both ways, by line: the bounds of all pairs; a start's last end, 255 none; open squares from one on before the first that joins the
                                                                                               board, and after the last that does, down from one, over 7: too far; open squares before one */
static u8 both;
static u8 *L, *X; static u32 *S; static u8 D, line, first;
#define NOEQ (-32000)
#ifdef ONEWAY                    /* one graph, one table of levels: to compare */
#define TWOWAY 0
#define SIDES 1
#else
#define TWOWAY (rootB != 0)
#define SIDES 2
#endif
static void setline(u8 d, u8 ln) { D = d; line = ln; L = let[d]; X = csc[d]; S = crs[d]; }
static u32 letters_of(u32 a) { u32 m = 0; u8 o; do { o = ARC(a); a += 4; m |= bit[o & 31]; N(n_prearcs++); } while (!(o & A_END)); return m; }
static void setthresh(void) { GEN.thresh = GEN.opens ? -32767 : thresh < -20000 ? -20000 : thresh; }      /* st68[0].fin is lower: a word must have a new tile. The first play's words are valued in anywhere() */

/* ---- a play that is enough: its last square, the tiles used, its equity ---- */
static s16 openb[8][9]; static u8 olim;
static void openlimit(void) { u8 k; for (;; olim--) { for (k = 0; k < 8; k++) if (openb[k][olim + 1] > thresh) { GEN.lim = open_ + olim; return; } if (!olim) { GEN.lim = 0; return; } } }
/* the first play: every word the rack makes is found once, from square 0, and tried from every start that has it cross the centre. openb: the bounds, by the start and the number of letters */
static void anywhere(u8 n, const St *u) { static Play q; u8 i, k, t, b, v, wm; s16 ms, e; for (k = n > 7 ? 0 : 8 - n; k < 8; k++) if (openb[k][n] > thresh) { ms = 0; wm = 1;
    for (i = 0; i < n; i++) { t = open_[i].laid; b = bon[0x70 | (k + i)]; v = 0; if (!(t & BLANK) && !SUBBED(t)) { v = points[t]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } ms += v; if (b == 3) wm += wm; else if (b == 4) wm = wm + wm + wm; q.t[i] = t; }
    e = 0; for (i = wm; i; i--) e += ms; q.score = e + (u->used == 127 ? 50 : 0); e = (e << 3) + u->fin + opening(q.t, k, n); if (e <= thresh) continue;
    for (; i < 16; i++) if (i >= n) q.t[i] = 0; q.eq = e; q.sq = 0x70 | k; q.dir = 0; q.len = q.n = n; place(&q); } openlimit(); setthresh(); }
#ifdef CHECK68
static u8 ck; static void ck_note(const Sq *b, const St *u, s32 eq);
#elif defined(TRAIN)
static u8 ck;
#define ck_note(b, u, eq)
#endif
/* a play that is enough: from GEN.from to b, or read from its end, from b to GEN.from; the tiles used; its equity */
void record68(const Sq *b, const St *u, s32 eq) { static Play q; u8 n, i, k = 0, f, c; const Sq *a = GEN.from, *s; const u8 *t = GEN.cur->t;
#if defined(CHECK68) || defined(TRAIN)
  if (ck) { ck_note(b, u, eq); return; }
#endif
  N(n_rec++); if (GEN.opens) { plays_seen++; anywhere((u8)(b - a) + 1, u); return; }
  D = GEN.z->d; line = GEN.z->sq & 0xF0; f = first = GEN.z->sq & 15; stp = GEN.z->back ? -1 : 1;
  if (stp > 0) n = (u8)(b - a) + 1; else { n = (u8)(a - b) + 1; f = first + 1 - n; }
  if (both) { c = (line >> 4) + (D ? 15 : 0); if (stp > 0 ? f >= coverb[c][f + n - 1] : first < covered[c][f]) return; }       /* found the other way */
  plays_seen++; c = GEN.laid;
  for (s = a, i = stp > 0 ? 0 : n - 1; ; s += stp, i += stp) { if (c) { c--; q.t[i] = *t++; k++; } else if (!s->tile) { k++; q.t[i] = s->laid; if (D && s->across >= 0 && !(u->used & (u->used - 1))) return; } else q.t[i] = 0;     /* one tile, and found across as well */
    if (s == b) break; }
  for (i = n; i < 16; i++) q.t[i] = 0; q.eq = (s16)eq; q.score = ((s16)eq - u->fin) >> 3; if (k == 7) q.score += 50; q.sq = D ? SWAP((u8)(line | f)) : (u8)(line | f); q.dir = D; q.len = n; q.n = k; place(&q); setthresh();
  { Sq *l = GEN.lim; const s16 *e; if (l == NONE(stp)) return; e = GEN.z->e + first + (l - a); while (*e <= thresh) { if (l == a) { l = NONE(stp); break; } l -= stp; e -= stp; } GEN.lim = l; } }

/* ---- the words from one list on ---- */
#if !defined(ASM68) || defined(CHECK68)
static u8 hib(u8 m) { u8 b = 128; while (!(m & b)) b >>= 1; return b; }
static void on(Sq *q, u32 a, const St *t, u8 wm, s16 ms, s16 cs, u32 s);
static void onsq(Sq *q, u32 a, const St *t, u8 wm, s16 ms, s16 cs) { u32 s = q->set; if (!q->tile && !(s &= t->letters)) return; on(q, a, t, wm, ms, cs, s); }
static void put(Sq *q, u32 a, u8 o, const St *u, u8 l, s16 v, u8 wm, s16 ms, s16 cs) { s16 x = q->across, e; u8 i, w = q->kind & 3; N(n_lay++); q->laid = l; ms += v; if (x >= 0) x += v; else x = 0; cs += x; if (w) { cs += x; if (w == 2) { cs += x; wm = wm + wm + wm; } else wm += wm; }
  if ((o & A_ACC) && !q[stp].tile) { e = cs + u->fin; for (i = wm; i; i--) e += ms; if (e > GEN.thresh && (stp > 0 ? q >= GEN.conn : q <= GEN.conn)) record68(q, u, e); }
  if (!(o & A_NOKID) && !PAST(q)) onsq(q + stp, KID(a), u, wm, ms, cs); }
static void on(Sq *q, u32 a, const St *t, u8 wm, s16 ms, s16 cs, u32 s) { u8 o, l, m, i; s16 e;
  while (q->tile) { l = q->tile & 31; for (;; a += 4) { o = ARC(a); N(n_arcs++); if ((o & 31) == l) break; if (o & A_END) return; } ms += q->tpts;
    if ((o & A_ACC) && !q[stp].tile) { e = cs + t->fin; for (i = wm; i; i--) e += ms; if (e > GEN.thresh && (stp > 0 ? q >= GEN.conn : q <= GEN.conn)) record68(q, t, e); } if (PAST(q) || (o & A_NOKID)) return; a = KID(a); q += stp; s = q->set; if (!q->tile && !(s &= t->letters)) return; }
  for (;; a += 4) { o = ARC(a); N(n_arcs++); l = o & 31;
    if (s & bit[l]) { if ((m = GEN.slot[l] & t->left) != 0) put(q, a, o, t + hib(m), l, q->pts[l], wm, ms, cs); if ((m = GEN.slot[0] & t->left) != 0) put(q, a, o, t + hib(m), l | BLANK, 0, wm, ms, cs); if (stp > 0 ? q > GEN.lim : q < GEN.lim) return; }
    if (o & A_END) return; } }
/* the entries of a level from number p on that go on with a letter of GEN.want, from square q on */
static void from_c(u32 p, Sq *q) { u32 s; const Pre *m; const Fix *f; const St *t; s16 ms; for (; ; p++) { N(n_test++); if (!(s = GEN.sets[p] & GEN.want)) continue; if (GEN.sets[p] == ~(u32)0) { N(n_test--); return; } m = GEN.rest + p;
    t = st68 + (m->at >> 3); if (!q->tile && !(s &= t->letters)) continue; N(n_hit++); ms = m->sum; for (f = GEN.fix; f->off; f++) { u8 l = ((const u8 *)m)[f->off]; if (!(l & BLANK)) ms += f->pts[l]; } GEN.cur = m;
    on(q, m->node, t, GEN.wm + 1, ms, 0, s); if (stp > 0 ? q > GEN.lim : q < GEN.lim) return; } }
/* the next level, from the entries at p on, at q: returns its end, or 0 when there is no room */
static u32 level_c(Side *z, u32 p, u32 q, u32 mask) { u8 o, l, m, k, i; u32 a, ch, set, x; const St *t; Pre *r; const Pre *b; for (; (set = z->sets[p]) != ~(u32)0; p++) { b = z->rest + p; t = st68 + (b->at >> 3); set &= mask & t->letters; if (!set) continue;
    for (a = b->node; ; a += 4) { o = ARC(a); N(n_prearcs++); l = o & 31; if ((set & bit[l]) && !(o & A_NOKID)) { ch = KID(a); x = letters_of(ch); for (k = 0; k < 2; k++) if ((m = GEN.slot[k ? 0 : l] & t->left) != 0) { r = z->rest + q; r->node = ch; z->sets[q++] = x; for (i = 0; i < 7; i++) r->t[i] = b->t[i]; r->at = (u16)(t->used | hib(m)) << 3; r->t[z->levels] = k ? l | BLANK : l; r->sum = b->sum + (k ? 0 : pt68[0][l]); }
        if (q > PRES - 3) return 0; }
      if (o & A_END) break; } } z->sets[q++] = ~(u32)0; return q; }
#endif
/* the bounds of the words that start at square c, as the line is in FIT: e[], for every square one may end at, NOEQ elsewhere, or with max the best from each on; returns the last such, or 255 */
static u8 ends_c(u8 c, s16 *e, u8 max) { Span s; const Fit *f = FIT + c; u8 i, any = 0, last = 255; s16 v, t; for (i = c; i < 15; i++) e[i] = NOEQ; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0;
  for (i = c; ; i++, f++) { if (f->k == Q_TILE) { s.p += f->p; any = 1; } else { if (!f->k || s.n == nrack) break; s.n++; if (f->w > 1) s.w = f->w == 2 ? s.w + s.w : s.w + s.w + s.w; if (f->k == Q_CROSS) { any = 1; s.p += f->p; s.b += f->b; } else { s.m++; if (f->k > Q_FREE) { s.n2++; if (f->k > Q_FREE + 1) s.n3++; } } if (!onboard && i == 7) any = 1; N(n_span++); }
    if (any && s.n && f[1].k != Q_TILE) { v = s.p + dsum[s.m] + dsum[s.n2] + dsum[s.n3]; t = v; { u8 w; for (w = s.w; w > 1; w--) t += v; } e[i] = ((t + s.b) << 3) + keepval[nrack - s.n]; last = i; } }
  if (max && last != 255) { v = NOEQ; for (i = last + 1; i-- > c; ) { if (e[i] > v) v = e[i]; e[i] = v; } } return last; }
#ifdef ASM68
extern void from2(u32 p, Sq *q), from2b(u32 p, Sq *q); extern u32 level2(Side *z, u32 p, u32 q, u32 mask), ends2(const Fit *f, s16 *e, u32 max), starts2(const u8 *bf, const u8 *l, Start *z, u32 n, u32 at); extern void before2(const Fit *f, u8 *b);
static u8 ends_a(u8 c, s16 *e, u8 max) { u8 l = (u8)ends2(FIT + c, e + c, max); return l == 255 ? l : l + c; }
#define from_a(p, q) { if (stp > 0) from2(p, q); else from2b(p, q); }
#endif
#ifdef CHECK68
#include "check2.h"
#elif defined(ASM68)
#define FROM from_a
#define LEVEL level2
#define ENDS ends_a
#else
#define FROM from_c
#define LEVEL level_c
#define ENDS ends_c
#endif

static u8 level_up(Side *z) { u32 q = LEVEL(z, z->lev[z->levels], z->lev[z->levels + 1], rmask); if (!q) { z->fullup = 1; return 0; } z->levels++; z->lev[z->levels + 1] = (u16)q; N(n_pre += z->lev[z->levels + 1] - z->lev[z->levels] - 1); return 1; }
/* what every set of tiles used is worth, and leaves. t: the rack's tiles, pv: what n tiles laid are worth besides, or none */
#if !defined(ASM68) || defined(CHECK68)
static void states_c(St *z, const s16 *v, const s16 *pv, const u8 *t, u8 all, u8 some) { u8 i, j, u, n; z[all].letters = 0; for (i = 0; ; i++) { u = all ^ i; n = 0; for (j = u; j; j >>= 1) n += j & 1; z[u].used = u; z[u].left = i; z[u].fin = v[u] + (some ? pv[n] : 0); if (i) { for (j = 0; !(i >> j & 1); j++) ; z[u].letters = t[j] ? z[u | (1 << j)].letters | bit[t[j]] : ~(u32)0; } if (i == all) break; } }
static void squares_c(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Sq *s, u32 mask) { u8 i, k, b; for (i = 0; i < 15; i++, s++) { k = *l++; b = *o++; s->laid = 0; s->tile = k; if (k) { s->set = bit[k & 31]; s->across = s->kind = -1; s->tpts = k & BLANK ? 0 : points[k] << 3; z++; x++; continue; }
    s->set = *z++ & mask; s->pts = pt68[b == 1 ? 1 : b == 2 ? 2 : 0]; s->kind = (b >= 3 ? b - 2 : 0) | (*x == NOCROSS ? 0 : 4); s->across = *x == NOCROSS ? -1 : (s16)*x << 3; x++; s->tpts = 0; } s->tile = 0; s->set = 0; }
#endif
#ifdef ASM68
extern void states68(St *z, const s16 *v, const s16 *pv, const u8 *t, u32 all, u32 some), squares68(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Sq *s, u32 mask), fit68(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Fit *f, u32 mask, const void *high);
static struct { u16 m[2], p; } high[9];       /* the rack's letters from the highest, for fit68; the last fits all and is worth nothing */
#ifndef CHECK68
#define STATES states68
#define SQUARES squares68
#define FITLINE() fit68(L + line, X + line, S + line, bon + line, FIT, rmask, high)
#endif
#else
#define STATES states_c
#define SQUARES squares_c
#define FITLINE fitline
#endif
#ifdef CHECK68
extern u32 ck_lines, ck_linesbad; static void ck_states(St *z, const s16 *v, const s16 *pv, const u8 *t, u8 all, u8 some) { static St y[128]; u16 i; ck_lines++; states_c(y, v, pv, t, all, some); states68(z, v, pv, t, all, some); for (i = 0; i <= all; i++) if (y[i].fin != z[i].fin || y[i].used != z[i].used || y[i].left != z[i].left || y[i].letters != z[i].letters) { ck_linesbad++; break; } }
static void ck_squares(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Sq *s, u32 mask) { static Sq y[17]; u8 i; ck_lines++; squares_c(l, x, z, o, y, mask); squares68(l, x, z, o, s, mask); for (i = 0; i < 16; i++) if (y[i].set != s[i].set || y[i].tile != s[i].tile || (i < 15 && (y[i].across != s[i].across || y[i].tpts != s[i].tpts || (!y[i].tile && (y[i].pts != s[i].pts || y[i].kind != s[i].kind))))) { ck_linesbad++; break; } }
static void ck_fit(void) { static Fit y[16]; u8 i; ck_lines++; fitline(); for (i = 0; i < 16; i++) y[i] = FIT[i]; fit68(L + line, X + line, S + line, bon + line, FIT, rmask, high); for (i = 0; i < 16; i++) if (y[i].k != FIT[i].k || (y[i].k > 1 && y[i].w != FIT[i].w) || ((y[i].k == Q_TILE || y[i].k == Q_CROSS) && y[i].p != FIT[i].p) || (y[i].k == Q_CROSS && y[i].b != FIT[i].b)) { ck_linesbad++; break; } }
#define STATES ck_states
#define SQUARES ck_squares
#define FITLINE ck_fit
#endif
static void states(void) { u8 i, n, h, j; s16 pv[8], v; static s16 w[128]; static u8 t[7]; for (i = 0; i < 27; i++) { GEN.slot[i] = 0; v = SUBBED(i) ? 0 : points[i]; v <<= 3; pt68[0][i] = v; pt68[1][i] = v + v; pt68[2][i] = v + v + v; }
  for (i = 0; i < nrack; i++) { j = rtile[i]; if (!j && sub[0] != 255) j = sub[i]; t[i] = j; GEN.slot[j] |= (u8)(1 << i); }
  if (!GEN.take[1]) { u16 b = 8; for (i = 1; i < 128; i++) { if (i >= (u8)(b >> 2)) b += b; GEN.take[i] = b; } }
#ifdef ASM68
  for (n = 0, i = 11; --i; ) for (j = 0; j < nrack; j++) if (points[h = rtile[j]] == i && (!j || h != rtile[j - 1])) { u32 m = bit[h]; high[n].m[0] = m >> 16; high[n].m[1] = m; high[n++].p = i; } high[n].m[0] = high[n].m[1] = 0xFFFF; high[n].p = 0;
#endif
  if (inbag) { h = 0; for (i = 0; i <= nrack; i++) { pv[i] = peg_value(i); if (pv[i]) h = 1; } STATES(st68, lval, pv, t, full, h); }
  else { v = 0; for (i = 0; i < nrack; i++) v += points[rtile[i]]; w[0] = -(v << 4) - 80; for (n = 0, h = 1; n < nrack; n++, h <<= 1) { v = points[rtile[n]] << 4; for (i = 0; i < h; i++) w[i | h] = w[i] + v; } w[full] = out_bonus; STATES(st68, w, pv, t, full, 0); }
  if (nrack == 7) st68[127].fin += 400; st68[0].fin = -30000; }
/* the squares of a line, once a search */
static Sq *squares(void) { u8 n = (line >> 4) + (D ? 15 : 0); Sq *q = sqr.q[n];     /* a wall on both sides */ if (!sqdone[n]) { sqdone[n] = 1; SQUARES(L + line, X + line, S + line, bon + line, q, rmask); } return q; }
/* a start's words, or an end's: what the walk needs in GEN, then from_c. Nothing, if its bounds have fallen behind */
#if !defined(ASM68) || defined(CHECK68)
static void start_c(const Start *z) { Sq *q, *s, *l; Side *w = side + z->back; Fix *f = GEN.fix; u8 k = 0, i, j; setline(z->d, z->sq & 0xF0); first = z->sq & 15; q = squares(); stp = z->back ? -1 : 1;
  for (i = z->last; z->e[i] <= thresh; i -= stp) if (i == first) return; N(n_starts++); N(n_back += z->back); GEN.z = z; l = GEN.lim = q + i; q += first; GEN.from = q; for (s = q; !s->tile && s->across < 0 && s != l; s += stp) k++; GEN.conn = s;
  while (w->levels < k && w->levels < LEVELS && !w->fullup) level_up(w); j = k < w->levels ? k : w->levels; GEN.laid = j; GEN.want = s->set; if (j < k) GEN.want = rmask;
  GEN.wm = 1; for (i = 0; i < j; i++, q += stp) { if (q->pts == pt68[1]) { f->off = (const u8 *)&((Pre *)0)->t[i] - (const u8 *)0; f->pts = pt68[0]; f++; } else if (q->pts == pt68[2]) { f->off = (const u8 *)&((Pre *)0)->t[i] - (const u8 *)0; f->pts = pt68[1]; f++; } else if (q->kind) GEN.wm = q->kind == 1 ? GEN.wm + GEN.wm : GEN.wm + GEN.wm + GEN.wm; } f->off = 0; GEN.wm--;
  GEN.sets = w->sets; GEN.rest = w->rest; FROM(w->lev[j], q); }
#endif
#ifdef ASM68
extern void start2(const Start *z);
void level_more(Side *w) { level_up(w); }
/* line n is wanted for the first time in this search */
void squares_of(u32 n) { u8 d = n >= 15, l = (d ? n - 15 : n) << 4; sqdone[n] = 1; SQUARES(let[d] + l, csc[d] + l, crs[d] + l, bon + l, sqr.q[n], rmask); }
#endif
#ifdef CHECK68
static void ck_start(const Start *z) { u32 n, s; if (z->e[z->sq & 15] > thresh) { ck = ck_plain = 1; ck_n = ck_sum = 0; start_c(z); n = ck_n; s = ck_sum; ck_n = ck_sum = 0; start2(z); ck = ck_plain = 0; ck_starts_n++; if (n != ck_n || s != ck_sum) ck_startsbad++; } start_c(z); }
#define start_at ck_start
#elif defined(ASM68)
#define start_at start2
#else
#define start_at start_c
#endif
static void first_play(void) { u8 k, n, i; Sq *s; setline(0, 0x70); fitline(); stp = 1; for (k = 0; k < 8; k++) { u8 l; for (n = 0; n < 9; n++) openb[k][n] = NOEQ; l = ends_c(k, start[0].e, 0);       /* the assembly is for a board with tiles */ if (l != 255) for (n = nrack; n >= 8 - k; n--) { openb[k][n] = start[0].e[k + n - 1]; if (n < nrack && openb[k][n + 1] > openb[k][n]) openb[k][n] = openb[k][n + 1]; } }
  for (i = 0, s = open_; i < 17; i++, s++) { s->set = rmask; s->pts = nopts; s->across = -1; s->kind = 0; s->tile = 0; s->tpts = 0; }
  GEN.opens = 1; olim = nrack - 1; openlimit(); setthresh(); GEN.conn = GEN.from = open_; GEN.want = rmask; GEN.wm = 0; GEN.fix[0].off = 0; GEN.sets = side[0].sets; GEN.rest = side[0].rest; GEN.cur = GEN.rest; if (GEN.lim) FROM(0, open_); GEN.opens = 0; }
#ifdef ASM68
void start_over(const Start *z) { u8 d = D, ln = line; start_at(z); setline(d, ln); }     /* no room to queue it */
#endif
static u16 place_of(s16 v) { v >>= 4; if (v < -64) v = -64; if (v > 191) v = 191; return v + 64; }
static void queue(u8 n, u16 b) { start[n].next = bucket[b]; bucket[b] = n; }
/* the bounds of a walk: forward from c, the best that ends at a square or beyond; backward from p, the best that starts at one or before */
static void from(Start *w, u8 n, u8 c, u8 last) { const s16 *f = bnd[n][c]; const u8 *cb = coverb[n]; s16 best = NOEQ; u8 i; s16 *e = w->e + last + 1; f += last; cb += last; for (i = last - c; ; i--, f--, cb--) { if (*f > best && c < *cb) best = *f; *--e = best; if (!i) break; } w->sq = (w->sq & 0xF0) | c; w->last = last; w->back = 0; }
static void towards(Start *w, u8 n, u8 p, u8 lo) { s16 best = NOEQ, v; u8 i; const s16 *f = bnd[n][lo] + p; const u8 *g = lastend[n] + lo, *h = covered[n] + lo; s16 *e = w->e + lo; for (i = p - lo; ; i--, f += 15, g++, h++) { v = *f; if (v > best && *g != 255 && *h <= p) best = v; *e++ = best; if (!i) break; } w->sq = (w->sq & 0xF0) | p; w->last = lo; w->back = 1; }
#include "cost2.h"
/* what a walk costs, by its features: 8 x log2, in units that do not matter. n: line; q: the first square on the way that joins the board; k: open squares before it; m: those from it on that may still be filled */

static u8 cost(u8 n, u8 g, u8 q, u8 k, u8 m) { const Side *z = side + g; u8 b = GEN.slot[0] & (GEN.slot[0] - 1) ? 1 : 0, i = (u8)((n >= 15 ? n - 15 : n) << 4 | q), c = let[n >= 15][i], h; if (m > nrack - k) m = nrack - k;
  if (c) c = walk2[b][g][0][k][m] + tile2[g][c & 31]; else { u32 s = crs[n >= 15][i] & ALL_LETTERS; h = 0; while (s) { s &= s - 1; h++; } c = walk2[b][g][1][k][m] + cross2[g][h]; }
  if (k > z->levels && !z->fullup) { h = build2[b][g][z->levels][k]; if (h > c) { i = c; c = h; h = i; } h = c - h; c += h < 4 ? 7 : h < 12 ? 4 : h < 20 ? 2 : 0; } return c; }      /* c = log2 of a sum */
#ifdef TRAIN
#include "train2.h"
#endif
/* the start i has come up in bucket b: its walk, or that of the end of its best pair, until its best is behind others' */
static void bothways(u8 i, u16 b) { Start *z = start + i; static Start w; u8 n = (z->sq >> 4) + (z->d ? 15 : 0), c = z->sq & 15, e, x, last, lo, p = 0; const s16 *row = bnd[n][c]; u8 *cb = coverb[n]; s16 best; u16 y;
  for (;;) { { const s16 *f = row + z->last, *g = row + c; const u8 *h = cb + z->last; best = thresh; last = 255; for (; f >= g; f--, h--) if (*f > thresh && c < *h) { if (last == 255) last = f - row; if (*f > best) best = *f, p = f - row; } }
    if (last == 255) return; y = place_of(best); if (y < b) { queue(i, y); return; }
    { const s16 *f = bnd[n][0] + p; const u8 *g = lastend[n], *h = covered[n]; for (lo = 0; lo < p; lo++, f += 15, g++, h++) if (*f > thresh && *g != 255 && *h <= p) break; }
    w.sq = z->sq; w.d = z->d;
    { u8 k = before[n][c], q = c + k, j = after[n][p], r = p - j; 
#ifdef TRAIN
      x = train(n, c, last, p, lo, q, k, r, j);
#else
      x = cost(n, 1, r, j, opens[n][r + 1] - opens[n][lo]) + MARGIN2 < cost(n, 0, q, k, opens[n][last + 1] - opens[n][q]);
#endif
    }
    if (x) { towards(&w, n, p, lo); cb[p] = lo; start_at(&w); }
    else { from(&w, n, c, last); covered[n][c] = last + 1; start_at(&w); return; } } }
static void before_c(const Fit *f, u8 *bf) { u8 far = 99, c, k; for (c = 16; c--; ) { k = f[c].k; far = k == Q_TILE || k == Q_CROSS ? 0 : k == Q_SHUT ? 99 : far < 99 ? far + 1 : 99; bf[c] = far; } }
/* one way: a line's starts with their bounds, from start n on, queued; returns their number */
static u32 starts_c(const u8 *bf, const u8 *l, Start *z, u32 n) { u8 c, last; for (c = 0; c < 15; c++) { if (bf[c] > nrack || (c && l[c - 1])) continue; last = ends_c(c, z->e, 1); if (last == 255 || z->e[c] <= thresh) continue; z->sq = line | c; z->d = D; z->last = last; z->back = 0;
    if (n == MAXSTART) { u8 d = D, ln = line; start_at(z); setline(d, ln); continue; } queue(n, place_of(z->e[c])); n++; z++; } return n; }
#ifdef CHECK68
static void ck_before(const Fit *f, u8 *bf) { static u8 y[16]; u8 i; before_c(f, y); before2(f, bf); ck_lines++; for (i = 0; i < 16; i++) if (y[i] != bf[i]) { ck_linesbad++; break; } }
static u32 ck_starts(const u8 *bf, const u8 *l, Start *z, u32 n) { static u8 keep[256], bk[256], nx[60]; static Start w[16]; u32 a, b, i, j; for (i = 0; i < 256; i++) keep[i] = bucket[i]; a = starts_c(bf, l, z, n); for (i = 0; i < 256; i++) { bk[i] = bucket[i]; bucket[i] = keep[i]; } for (i = n; i < a; i++) { w[i - n] = start[i]; start[i].next = 0; }
  b = starts2(bf, l, z, n, (u16)(D << 8) | line); ck_lines++; if (a != b) ck_linesbad++; else { for (i = 0; i < 256; i++) if (bk[i] != bucket[i]) { ck_linesbad++; break; } for (i = n; i < a; i++) { const Start *x = w + (i - n), *y = start + i; if (x->sq != y->sq || x->next != y->next || x->last != y->last || x->d != y->d || y->back) { ck_linesbad++; break; } for (j = x->sq & 15; j <= x->last; j++) if (x->e[j] != y->e[j]) { ck_linesbad++; break; } } } return b; }
#define BEFORE ck_before
#define STARTS ck_starts
#elif defined(ASM68)
#define BEFORE before2
#define STARTS(b, l, z, n) starts2(b, l, z, n, (u16)(D << 8) | line)
#else
#define BEFORE before_c
#define STARTS starts_c
#endif
static void search(void) { u8 d, r, c, i, n = 0, x; u16 b; s16 v; u8 ft[16];
  states(); GEN.mask = rmask; for (i = 0; i < 30; i++) sqdone[i] = 0; both = TWOWAY && GEN.slot[0];
  for (i = 0; i < SIDES; i++) { Side *z = side + i; z->root = i ? rootB : rootF; z->sets = sets2 + (i ? PRES : 0); z->rest = rest2 + (i ? PRES : 0); z->lev[0] = 0; z->lev[1] = 2; z->levels = z->fullup = 0; z->sets[0] = ALL_LETTERS; z->sets[1] = ~(u32)0; z->rest[0].node = z->root; z->rest[0].at = 0; z->rest[0].sum = 0; }
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  if (!onboard) { both = 0; first_play(); return; } setthresh(); for (b = 0; b < 256; b++) bucket[b] = 255;
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { u8 ln = r + (d ? 15 : 0), far, k, *bf = both ? before[ln] : ft; TICK; if (simcut) return; setline(d, r << 4); if (both) for (c = 0; c < 15; c++) lastend[ln][c] = 255; { const u32 *x = (const u32 *)(L + line), *y = (const u32 *)(X + line); /* the 16th place is a wall: no tile, nothing across */ if (!(x[0] | x[1] | x[2] | x[3]) && !~(y[0] & y[1] & y[2] & y[3])) continue; } FITLINE();
      BEFORE(FIT, bf); if (!both) { n = STARTS(bf, L + line, start + n, n); continue; }
      for (far = 99, x = c = 0; c < 15; c++) { k = FIT[c].k; far = k == Q_TILE || k == Q_CROSS ? 0 : k == Q_SHUT ? 99 : far < 99 ? far + 1 : 99; after[ln][c] = far; opens[ln][c] = x; if (k != Q_TILE) x++; opens[ln][c + 1] = x; covered[ln][c] = 0; coverb[ln][c] = 99; }
      for (c = 0; c < 15; c++) { Start *z = start + n; s16 *e = bnd[ln][c], best = NOEQ; u8 last; if (bf[c] > nrack || L[(u8)((line | c) - 1)]) continue; last = ENDS(c, e, 0); if (last == 255) continue;
        { const s16 *f = e + c, *g = e + last; for (; f <= g; f++) if (*f > best) best = *f; } lastend[ln][c] = last; if (best <= thresh) continue; z->sq = line | c; z->d = d; z->last = last; z->back = 0;
        if (n == MAXSTART) { static Start w; w.sq = z->sq; w.d = d; from(&w, ln, c, last); covered[ln][c] = last + 1; start_at(&w); setline(d, r << 4); continue; } queue(n, place_of(best)); n++; } }
  for (b = 256; b--; ) while ((i = bucket[b]) != 255) { bucket[b] = start[i].next; TICK; if (simcut) return; if (both) bothways(i, b); else start_at(start + i); } }
