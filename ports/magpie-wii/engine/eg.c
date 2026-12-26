/* See eg.h.

   Plays are kept by line. What a player can lay in a row or column depends on that line's tiles, on the letters that fit its squares crosswise, and on the rack; so the plays with the whole rack are found once for each state
   of a line, kept under a hash of that state, and at a node only those are taken whose tiles the player still has. A play changes about ten of the thirty lines, and the same states come again and again in the tree,
   so words are looked up rarely. Racks are masks of the tiles at the start: equal tiles are taken from the lowest bit up, so that equal racks are equal masks. */
#include <string.h>
#include "engine.h"
#include "platform.h"
#include "eg.h"
#ifdef GC
#define ARC(a) (*(const u32 *)(a))
#define KID(w) ((u32)lexmem + ((w) >> 6 & 0x3FFFFC))
#else
#define ARC(a) (*(const u32 *)(lexmem + (a)))
#define KID(w) ((w) >> 6 & 0x3FFFFC)
#endif
#define A_ACC 32u
#define A_KID 0x0FFFFF00u
#define A_LAST(w) ((s32)(w) < 0)
extern u32 root_;
#define LINES 30
#define MAXPLY 40
#define LOST (-30000)
typedef struct { s16 score; u16 used, id; u8 n, line, start, t[7]; } Mv;    /* t: the tiles on the free squares from start on; id: a hash of it all, for the table */
typedef struct { u16 n; s16 spare[7]; Mv m[1]; } List;
typedef struct { u32 k[LINES][2]; const List *l[2][LINES]; } Path;
typedef struct { u32 a, b; const List *l; u32 spare; } Slot;
typedef struct { u32 key[3]; s16 val[3]; u16 mv[3]; u8 df[3]; u8 age, spare[4]; } Bucket;      /* 32 bytes, a line of the cache. df: depth << 2 | kind */
typedef struct { u32 node, kids; u16 used; u8 t[7]; } Pre;
#define MAXR 11         /* tiles of a side: seven, and in a pre-endgame up to four that are drawn */
#define MASKS (1 << MAXR)
typedef struct { u8 d, sq, csc; u32 crs; } Undo1;
typedef struct { u8 n, sq[8]; u8 nu; Undo1 u[40]; } Undo;
#define EXACT 1
#define LOWER 2
#define UPPER 3
#define PURE 63
EgInfo eg; u8 (*eg_stop)(void); void (*eg_news)(const Play *, s16, u8); u32 wk_arcs, wk_moves, wk_makes, wk_lines, wk_nodes;
static Bucket *tt; static u32 ttmask; static u8 *pool; static u32 poolsize, poolat, gen_;
#define NSLOT 16384
static Slot *slots;
static Path path[MAXPLY + 2]; static u8 ply; static u8 stopped, age_; static u32 horizon, untilcheck;
static u8 rt[2][MAXR], rn[2]; static u16 rem_[2]; static u32 avail[2][MASKS]; static u16 grp[2][27]; static u8 face[2][MASKS]; static u32 sidekey[2][MASKS], rackhash[2], roothash; static u8 levdirty[2];
#define PRE_MAX 6000
static Pre *pre[2]; static u16 lev[2][9]; static u8 levels[2];
static u32 zt[2][15][64], zp;   /* by place in the line and tile */
static u32 zb[225];
static u32 rs = 0x9E3779B9u; static u32 rnd32(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
#define CROSSES 2048
typedef struct { u32 a, b, set; u32 csc; } CrossMemo; static CrossMemo *memo;
static u8 keep_let[2][256], keep_csc[2][256], keep_on; static u32 keep_crs[2][256];

void eg_memory(void *t, u32 tb, void *l, u32 lb) { u8 *p = l; u32 i, k; tt = t; ttmask = tb / sizeof(Bucket) - 1; memset(t, 0, tb);
  slots = (Slot *)p; p += NSLOT * sizeof(Slot); memo = (CrossMemo *)p; p += CROSSES * sizeof(CrossMemo); pre[0] = (Pre *)p; p += PRE_MAX * sizeof(Pre); pre[1] = (Pre *)p; p += PRE_MAX * sizeof(Pre); pool = p; poolsize = lb - (u32)(p - (u8 *)l);
  memset(memo, 0, CROSSES * sizeof(CrossMemo)); for (k = 0; k < 2; k++) for (i = 0; i < 15 * 64; i++) zt[k][0][i] = rnd32(); for (i = 0; i < 225; i++) zb[i] = rnd32(); zp = rnd32(); for (k = 0; k < 2; k++) for (i = 0; i < MASKS; i++) sidekey[k][i] = rnd32(); }

/* ---- words ---- */
static u32 step_(u32 a, u8 l, u8 *acc) { u32 w; *acc = 0; if (a) for (;; a += 4) { w = ARC(a); wk_arcs++; if ((w & 31) == l) { *acc = (w & A_ACC) != 0; return w & A_KID ? KID(w) : 0; } if (A_LAST(w)) break; } return 0; }
static u32 kids_of(u32 a) { u32 m = 0, w; do { w = ARC(a); a += 4; wk_arcs++; m |= (u32)1 << (w & 31); } while (!A_LAST(w)); return m; }

/* ---- the state of lines ---- */
#define LN(d, i) ((d) * 15 + ((i) >> 4))
static inline void crosskey(u32 *k, u8 at, u32 set, u8 sc) { u32 x = (set ^ (u32)sc << 27 ^ sc) * 0x9E3779B1u + at * 0x85EBCA77u; x ^= x >> 15; x *= 0xC2B2AE3Du; k[0] ^= x ^ x >> 13; x *= 0x27D4EB2Fu; k[1] ^= x ^ x >> 16; }
static inline u8 tcode(u8 t) { return (t & 31) | (t & BLANK) >> 2; }
/* the letters that fit square i of line direction d, and the points across. A word's two halves are looked up once */
static void cross_(Path *z, u8 d, u8 i, Undo *u) { const u8 *p = let[1 - d]; u8 j = SWAP(i), a = j, b = j, k, s = 0, acc; u32 ha = 0x811C9DC5u, hb, set = 0, n; CrossMemo *m; Undo1 *o;
  if ((i & 15) == 15 || i >= 240 || let[d][i]) return; while (p[(u8)(a - 1)]) a--; while (p[(u8)(b + 1)]) b++; if (a == b) return;
  for (k = a; k <= b; k++) { ha = (ha ^ (k == j ? 63 : tcode(p[k]))) * 0x01000193u; ha ^= ha >> 15; } hb = ha * 0x9E3779B1u ^ (u32)(b - a) << 4 ^ (u32)(j - a); if (!hb) hb = 1;
  m = &memo[ha & (CROSSES - 1)];
  if (m->a != ha || m->b != hb) { for (k = a; k <= b; k++) if (k != j && !(p[k] & BLANK)) s += points[p[k]]; n = root_; for (k = a; k != j && n; k++) n = step_(n, p[k] & 31, &acc);
    if (n) for (;; n += 4) { u32 w = ARC(n), x; wk_arcs++; acc = (w & A_ACC) != 0; if (j != b) { x = w & A_KID ? KID(w) : 0; for (k = j; k != b; ) { k++; if (!x) { acc = 0; break; } x = step_(x, p[k] & 31, &acc); } } if (acc) set |= (u32)1 << (w & 31); if (A_LAST(w)) break; }
    m->a = ha; m->b = hb; m->set = set; m->csc = s; }
  o = &u->u[u->nu++]; o->d = d; o->sq = i; o->csc = csc[d][i]; o->crs = crs[d][i]; { u32 *q = z->k[LN(d, i)]; if (o->csc != NOCROSS) crosskey(q, i & 15, o->crs, o->csc); crosskey(q, i & 15, m->set, (u8)m->csc); } csc[d][i] = (u8)m->csc; crs[d][i] = m->set; z->l[0][LN(d, i)] = z->l[1][LN(d, i)] = 0; }
static void linekey(Path *z, u8 d, u8 ln) { u8 i; u32 *k = z->k[d * 15 + ln]; k[0] = 0x1234567u * (d * 15 + ln + 1); k[1] = ~k[0] * 0x9E3779B1u;    /* the premiums differ from line to line, so the line is in the key */
  for (i = 0; i < 15; i++) { u8 q = ln << 4 | i, t = let[d][q]; if (t) { k[0] ^= zt[0][i][tcode(t)]; k[1] ^= zt[1][i][tcode(t)]; } else if (csc[d][q] != NOCROSS) crosskey(k, i, crs[d][q], csc[d][q]); } }

/* ---- the plays of a line, with the whole rack ---- */
static u8 gp, gd, gline, gstart; static const u8 *gL, *gX; static const u32 *gS; static u8 gt[8]; static Mv *gout; static u16 gn; static u8 gfull, gmost;
static void note(int end, u16 used, int sum, int cs, int wm, int nt) { Mv *m; int i; u32 h; if (nt == 1 && gd) { for (i = gstart; gL[i]; i++) ; if (gX[i] != NOCROSS) return; }
  if (poolat + (gn + 2) * sizeof(Mv) > poolsize) { gfull = 1; return; }
  (void)end; m = &gout[gn++]; m->score = sum * wm + cs + (nt == 7 ? 50 : 0); m->used = used; m->n = nt; m->line = gd * 15 + gline; m->start = gstart; h = (m->line * 37 + gstart) * 0x9E3779B1u; for (i = 0; i < nt; i++) { m->t[i] = gt[i]; h = (h ^ gt[i]) * 0x01000193u; h ^= h >> 13; } for (; i < 7; i++) m->t[i] = 0; h ^= h >> 16; m->id = (u16)h ? (u16)h : 1; }
static void ext(int i, u32 a, u16 used, int sum, int cs, int wm, int nt) { u32 w, set; u8 t, l; const u16 *g = grp[gp];
  while ((t = gL[i]) != 0) { l = t & 31; for (;; a += 4) { w = ARC(a); wk_arcs++; if ((w & 31) == l) break; if (A_LAST(w)) return; } if (!(t & BLANK)) sum += points[l]; if ((w & A_ACC) && nt && !gL[i + 1]) note(i, used, sum, cs, wm, nt); if (!(w & A_KID)) return; a = KID(w); i++; }
  if (i >= 15 || nt >= 7) return; set = avail[gp][used] & gS[i]; if (!set) return;
  { u8 b = bon[gline << 4 | i], x = gX[i]; int lm = b == 1 ? 2 : b == 2 ? 3 : 1, m = b == 3 ? 2 : b == 4 ? 3 : 1, wm2 = wm * m;
    for (;; a += 4) { w = ARC(a); wk_arcs++; l = w & 31;
      if (set >> l & 1) { u16 f = g[l] & (u16)~used; int k; for (k = 0; k < 2; k++, f = g[0] & (u16)~used) if (f) { int v = k ? 0 : points[l] * lm, c2 = cs; u16 us = used | (f & -f); if (x != NOCROSS) c2 += (x + v) * m; gt[nt] = k ? l | BLANK : l; if ((w & A_ACC) && !gL[i + 1]) note(i, us, sum + v, c2, wm2, nt + 1); if (w & A_KID) ext(i + 1, KID(w), us, sum + v, c2, wm2, nt + 1); } }
      if (A_LAST(w)) return; } } }
/* level k: every way to lay k tiles that begins a word */
static void levels_of(u8 p) { u32 q, from, to; Pre *z = pre[p]; u8 k; z[0].node = root_; z[0].kids = kids_of(root_); z[0].used = 0; memset(z[0].t, 0, 7); lev[p][0] = 0; lev[p][1] = 1; levels[p] = 0; q = 1;
  for (k = 0; k < rn[p] - 0 && k < 7; k++) { from = lev[p][k]; to = lev[p][k + 1];
    for (; from < to; from++) { const Pre *b = z + from; u32 set = avail[p][b->used] & b->kids, a = b->node, w; if (set) for (;; a += 4) { w = ARC(a); wk_arcs++; { u8 l = w & 31, j; u16 f; if ((set >> l & 1) && (w & A_KID)) { f = grp[p][l] & (u16)~b->used; for (j = 0; j < 2; j++, f = grp[p][0] & (u16)~b->used) if (f) { Pre *n; if (q >= PRE_MAX) return; n = z + q++; *n = *b; n->node = KID(w); n->kids = kids_of(n->node); n->used = b->used | (f & -f); n->t[k] = j ? l | BLANK : l; } } } if (A_LAST(w)) break; } }
    levels[p] = k + 1; lev[p][k + 2] = q; if (q == to) { break; } } }
static void byscore(Mv *m, int n) { int i, j, g; static const int gaps[] = {301, 132, 57, 23, 10, 4, 1}; for (g = 0; g < 7; g++) { int h = gaps[g]; for (i = h; i < n; i++) if (m[i].score > m[i - h].score) { Mv x = m[i]; for (j = i; j >= h && m[j - h].score < x.score; j -= h) m[j] = m[j - h]; m[j] = x; } } }
static const List nolist;
static void flush(void) { memset(slots, 0, NSLOT * sizeof(Slot)); poolat = 0; gen_++; }
static u8 canstop;             /* set while a search runs whose unfinished result is thrown away: then the clock can end it in the middle of the lists too */
static const List *line_list(Path *z, u8 p, u8 ln) { const u32 *k = z->k[ln]; u32 a = k[0] ^ rackhash[p], b = k[1]; Slot *s = &slots[(a ^ a >> 14) & (NSLOT - 2)]; List *l; int c, i; 
  if (s->l && s->a == a && s->b == b) return z->l[p][ln] = s->l; if (s[1].l && s[1].a == a && s[1].b == b) return z->l[p][ln] = s[1].l; if (s->l) { if (s[1].l) s[1] = s[0]; else s++; }
  if (poolat + 4096 > poolsize) { flush(); for (i = 0; i < LINES; i++) z->l[0][i] = z->l[1][i] = 0; }
 again: if (canstop) { if (!stopped && eg_stop && eg_stop()) stopped = 1; if (stopped) return &nolist; }
  if (levdirty[p]) { levels_of(p); levdirty[p] = 0; } wk_lines++; gp = p; gd = ln >= 15; gline = gd ? ln - 15 : ln; gL = let[gd] + (gline << 4); gX = csc[gd] + (gline << 4); gS = crs[gd] + (gline << 4); l = (List *)(pool + poolat); gout = l->m; gn = 0; gfull = 0;
  for (c = 0; c < 15; c++) { int f = 0, j = c, lv; const Pre *q, *e; if (c && gL[c - 1]) continue; while (j < 15 && !gL[j] && gX[j] == NOCROSS) j++; if (j == 15) break; f = j - c; if (f > rn[p] || (f == rn[p] && !gL[j])) continue; gstart = c;
    lv = f < levels[p] ? f : levels[p]; if (lv < f && lev[p][lv] == lev[p][lv + 1]) continue; q = pre[p] + lev[p][lv]; e = pre[p] + lev[p][lv + 1];
    { int lm[7], wm = 1, y; u32 want = lv < f ? ~(u32)0 : gL[j] ? (u32)1 << (gL[j] & 31) : gS[j]; for (y = 0; y < lv; y++) { u8 b = bon[gline << 4 | (c + y)]; lm[y] = b == 1 ? 2 : b == 2 ? 3 : 1; if (b == 3) wm *= 2; if (b == 4) wm *= 3; }
      for (; q < e; q++) { u32 s = q->kids & want; int sum = 0; wk_arcs++; if (!gL[c + lv]) s &= avail[p][q->used]; if (!s) continue; for (y = 0; y < lv; y++) { u8 t = gt[y] = q->t[y]; if (!(t & BLANK)) sum += points[t] * lm[y]; } ext(c + lv, q->node, q->used, sum, 0, wm, lv); } } }
  if (gfull) { flush(); for (i = 0; i < LINES; i++) z->l[0][i] = z->l[1][i] = 0; s = &slots[(a ^ a >> 14) & (NSLOT - 2)]; goto again; }
  if (!gn) { s->a = a; s->b = b; s->l = &nolist; return z->l[p][ln] = &nolist; }
  byscore(l->m, gn); l->n = gn; l->spare[0] = gmost == rn[p]; poolat += 16 + gn * sizeof(Mv); { int j; l->spare[0] = 1; (void)j; } s->a = a; s->b = b; s->l = l; return z->l[p][ln] = l; }
#define LISTOF(z, p, i) ((z)->l[p][i] ? (z)->l[p][i] : line_list(z, p, i))

/* ---- laying and taking back ---- */
static u32 make(const Mv *m, Undo *u) { Path *z = &path[ply + 1]; u8 d = m->line >= 15, ln = d ? m->line - 15 : m->line, i, k = 0, sq, s0 = ln << 4 | m->start, e; u8 *l = let[d], *o = let[1 - d]; u32 h = 0; static u32 g; wk_makes++;
  path[ply + 1] = path[ply]; ply++; (void)g; u->n = u->nu = 0;
  for (sq = s0; k < m->n; sq++) if (!l[sq]) { u8 t = m->t[k++], c = SWAP(sq), v = tcode(t); u32 *a = z->k[LN(d, sq)], *b = z->k[LN(1 - d, c)]; if (csc[d][sq] != NOCROSS) crosskey(a, sq & 15, crs[d][sq], csc[d][sq]); if (csc[1 - d][c] != NOCROSS) crosskey(b, c & 15, crs[1 - d][c], csc[1 - d][c]);
      a[0] ^= zt[0][sq & 15][v]; a[1] ^= zt[1][sq & 15][v]; b[0] ^= zt[0][c & 15][v]; b[1] ^= zt[1][c & 15][v]; l[sq] = o[c] = t; u->sq[u->n++] = d ? c : sq; { u8 r = d ? c : sq; h ^= zb[(r >> 4) * 15 + (r & 15)] * (2 * v + 1); } z->l[0][LN(d, sq)] = z->l[1][LN(d, sq)] = z->l[0][LN(1 - d, c)] = z->l[1][LN(1 - d, c)] = 0; }
  for (e = sq; l[e]; e++) ; for (; l[(u8)(s0 - 1)]; s0--) ; cross_(z, 1 - d, SWAP((u8)(s0 - 1)), u); cross_(z, 1 - d, SWAP(e), u);
  for (i = 0; i < u->n; i++) { u8 c = d ? u->sq[i] : SWAP(u->sq[i]), a = c, b = c; while (o[(u8)(a - 1)]) a--; while (o[(u8)(b + 1)]) b++; cross_(z, d, SWAP((u8)(a - 1)), u); cross_(z, d, SWAP((u8)(b + 1)), u); }
  return h; }
static void unmake(const Undo *u) { u8 i; for (i = u->nu; i--; ) { const Undo1 *o = &u->u[i]; csc[o->d][o->sq] = o->csc; crs[o->d][o->sq] = o->crs; } for (i = 0; i < u->n; i++) let[0][u->sq[i]] = let[1][SWAP(u->sq[i])] = 0; ply--; }
/* the lists of this place on the path are of no use after the pool was cleared */
static u32 pathgen[MAXPLY + 2];
static inline void fresh(void) { if (pathgen[ply] != gen_) { memset(path[ply].l, 0, sizeof path[ply].l); pathgen[ply] = gen_; } }

/* ---- both take the most points, to the end ---- */
static const Mv *greedy(Path *z, u8 p, u16 rem, int out) { const Mv *b = 0; int best = -1, i; u16 no = (u16)~rem;
  for (i = 0; i < LINES; i++) { const List *l = LISTOF(z, p, i); const Mv *m = l->m, *e = m + l->n; for (; m < e; m++) { int v = m->score; wk_moves++; if (v + out <= best) break; if (m->used & no) continue; if (m->used == rem) v += out; if (v > best) { best = v; b = m; } } } return b; }
static u16 left_after(u8 p, u16 r, const Mv *c) { int k; for (k = 0; k < c->n; k++) { u16 g = grp[p][c->t[k] & BLANK ? 0 : c->t[k]] & r; while (g & (g - 1)) g &= g - 1; r ^= g; } return r; }
static int playout(u8 p, u8 passed) { const Mv *m; Undo u; int v; u16 r = rem_[p], o = rem_[1 - p]; Mv c; if (ply >= MAXPLY) return face[1 - p][o] - face[p][r]; fresh(); m = greedy(&path[ply], p, r, 2 * face[1 - p][o]);
  if (!m) { if (passed) return face[1 - p][o] - face[p][r]; return -playout(1 - p, 1); } if (m->used == r) return m->score + 2 * face[1 - p][o];
  c = *m; make(&c, &u); pathgen[ply] = gen_; rem_[p] = left_after(p, r, &c); v = c.score - playout(1 - p, 0); rem_[p] = r; unmake(&u); return v; }

/* ---- the search ---- */
typedef struct { s16 est; u16 at; } Ord;        /* at: number of the play among the node's */
#define STACKMV 60000
#define ROOTS 9000     /* a rack with two blanks can have thousands of plays; when there are more than fit, nothing is called solved */
static Mv *mvs; static Ord *ords; static u32 mvat; static Mv mvs_[STACKMV]; static Ord ords_[STACKMV];
static void store(u32 h, u32 k, int depth, int v, int a0, int b, u16 mv) { Bucket *q = &tt[h & ttmask]; int i, w = 0, low = 1000; u8 kind = v <= a0 ? UPPER : v >= b ? LOWER : EXACT; for (i = 0; i < 3; i++) { if (q->key[i] == k || !q->df[i]) { w = i; break; } if ((q->df[i] >> 2) < low) { low = q->df[i] >> 2; w = i; } }
  if (q->key[w] == k && !mv) mv = q->mv[w]; q->key[w] = k; q->val[w] = v; q->mv[w] = mv; q->df[w] = depth << 2 | kind; }
/* A play that leaves tiles cannot be worth more than what is left of it when the other side goes out at once with a play that it does not touch (native's out_reply_bound). outs: that side's best such plays */
#define MAXOUT 8
typedef struct { u8 n, line[MAXOUT]; s16 v[MAXOUT]; u16 span[MAXOUT]; } Outs;
static void outs_of(Outs *w, u8 p, u16 rem) { int i, j, k; Path *z = &path[ply]; w->n = 0; for (i = 0; i < LINES; i++) { const List *l = LISTOF(z, p, i); const Mv *m = l->m, *e = m + l->n; if (!l->spare[0]) continue; for (; m < e; m++) { wk_moves++; if (m->used == rem) { if (w->n == MAXOUT && m->score <= w->v[MAXOUT - 1]) break; j = w->n < MAXOUT ? w->n++ : MAXOUT - 1; for (; j && w->v[j - 1] < m->score; j--) { w->v[j] = w->v[j - 1]; w->line[j] = w->line[j - 1]; w->span[j] = w->span[j - 1]; } w->v[j] = m->score; w->line[j] = i;
      { const u8 *L = let[i >= 15] + ((i >= 15 ? i - 15 : i) << 4); u32 b = 0; int q = m->start; if (q) b |= 1u << (q - 1); for (k = 0; k < m->n || L[q]; q++) { b |= 1u << q; if (!L[q]) k++; } w->span[j] = b | 1u << q; } } } } }
/* the squares, by line, that a play fills or whose crosswise letters it changes */
static void touches(const Mv *m, u16 *hit) { u8 d = m->line >= 15, ln = d ? m->line - 15 : m->line, sq = ln << 4 | m->start, k = 0, e; const u8 *l = let[d], *o = let[1 - d]; memset(hit, 0, LINES * 2);
#define HIT(d_, i_) { u8 y = (i_); if (y < 240 && (y & 15) < 15) { u8 c_ = SWAP(y); hit[LN(d_, y)] |= 1u << (y & 15); hit[LN(1 - (d_), c_)] |= 1u << (c_ & 15); } }
  for (e = sq; l[(u8)(e - 1)]; e--) ; HIT(d, (u8)(e - 1)) for (e = sq; k < m->n; e++) if (!l[e]) { u8 c = SWAP(e), a = c, b = c; k++; HIT(d, e) while (o[(u8)(a - 1)]) a--; while (o[(u8)(b + 1)]) b++; HIT(1 - d, (u8)(a - 1)) HIT(1 - d, (u8)(b + 1)) } for (; l[e]; e++) ; HIT(d, e) }
static int outbound(const Outs *w, const Mv *c, int base, int alpha) { u16 hit[LINES]; int i; if (base - w->v[0] > alpha) return 32000; touches(c, hit); for (i = 0; i < w->n; i++) { int v = base - w->v[i]; if (v > alpha) break; if (!(hit[w->line[i]] & w->span[i])) return v; } return 32000; }
/* most nodes end after a play or two; the plays after the eighth are sorted all at once */
static void ordsort(Ord *y, int n) { int h = 1, i, j; while (h < n / 9) h = 3 * h + 1; for (; h; h /= 3) for (i = h; i < n; i++) { Ord x = y[i]; for (j = i; j >= h && (y[j - h].est < x.est || (y[j - h].est == x.est && y[j - h].at > x.at)); j -= h) y[j] = y[j - h]; y[j] = x; } }
static int nega(u8 p, int depth, int alpha, int beta, u8 passed, u32 hk) { u16 r = rem_[p], o = rem_[1 - p], no = (u16)~r; int a0 = alpha, best = LOST, i, n = 0, x, outv = 2 * face[1 - p][o]; u32 h = hk ^ sidekey[p][r] ^ sidekey[1 - p][o] * 3 ^ (p ? 0x3C6EF372u : 0) ^ (passed ? zp : 0), k, h0 = horizon, from = mvat; u16 tm = 0, bm = 0; Bucket *q; Path *z; Undo u; Outs w; u8 outed = 0;
  eg.nodes++; wk_nodes++; if (!--untilcheck) { untilcheck = 4; if (eg_stop && eg_stop()) stopped = 1; } if (stopped) return 0;
  h *= 0x9E3779B1u; h ^= h >> 15; k = (hk * 0x85EBCA77u ^ sidekey[p][r] * 5 ^ sidekey[1 - p][o] * 7) + passed + 2 * p; 
  if (!depth) k ^= 0xA5A5A5A5u; { q = &tt[h & ttmask]; for (i = 0; i < 3; i++) if (q->key[i] == k && q->df[i]) { int d = q->df[i] >> 2, v = q->val[i]; tm = q->mv[i]; if (d == depth || d == PURE) { u8 kind = q->df[i] & 3; if (kind == EXACT || (kind == LOWER && v >= beta) || (kind == UPPER && v <= alpha)) { if (d != PURE) horizon++; return v; } if (kind == LOWER) { if (v > alpha) alpha = v; } else if (v < beta) beta = v; if (d != PURE) horizon++; } break; } }
  if (!depth || ply >= MAXPLY - 1) { eg.leaves++; horizon++; x = playout(p, passed); if (stopped) return 0; store(h, k, 0, x, -32000, 32000, 0); return x; }
  fresh(); z = &path[ply];
  for (i = 0; i < LINES; i++) { const List *l = LISTOF(z, p, i); const Mv *m = l->m, *e = m + l->n; for (; m < e; m++) if (!(m->used & no)) { Ord *y; int est; if (mvat >= STACKMV) { horizon++; break; } mvs[mvat] = *m; y = &ords[mvat]; est = m->used == r ? m->score + outv + 2000 : m->score - face[p][m->used]; if (m->id == tm) est += 8000; y->est = est; y->at = mvat++; n++; } wk_moves += l->n; }
  if (stopped) { mvat = from; return 0; }
  if (passed) { /* a second pass ends the game */ best = face[1 - p][o] - face[p][r]; bm = 0; if (best > alpha) alpha = best; if (best >= beta) { mvat = from; store(h, k, PURE, best, a0, beta, 0); return best; } }
  else if (!n) { ply++; path[ply] = path[ply - 1]; pathgen[ply] = pathgen[ply - 1]; x = -nega(1 - p, depth, -beta, -alpha, 1, hk); ply--; mvat = from; if (stopped) return 0; store(h, k, horizon == h0 ? PURE : depth, x, a0, beta, 0); return x; }
  for (i = 0; i < n + !passed; i++) { Mv c; if (i < n) { int j, b = i; Ord t, *y = ords + from; if (i < 8 || n <= 24) { for (j = i + 1; j < n; j++) if (y[j].est > y[b].est) b = j; t = y[i]; y[i] = y[b]; y[b] = t; } else if (i == 8) { ordsort(y + 8, n - 8); if (eg_stop && n > 500 && eg_stop()) stopped = 1; } c = mvs[y[i].at];
      if (c.used == r) x = c.score + outv; else { if (i) { if (!outed) { outed = 1; outs_of(&w, 1 - p, o); } if (w.n) { int rest = left_after(p, r, &c); x = outbound(&w, &c, c.score - 2 * face[p][rest], alpha); if (x <= alpha) { if (x > best) best = x; continue; } } }  u32 dh = make(&c, &u); pathgen[ply] = pathgen[ply - 1]; rem_[p] = left_after(p, r, &c); if (!i) x = c.score - nega(1 - p, depth - 1, c.score - beta, c.score - alpha, 0, hk ^ dh); else { x = c.score - nega(1 - p, depth - 1, c.score - alpha - 1, c.score - alpha, 0, hk ^ dh); if (x > alpha && x < beta && !stopped) x = c.score - nega(1 - p, depth - 1, c.score - beta, c.score - alpha, 0, hk ^ dh); } rem_[p] = r; unmake(&u); } }
    else { if (outed && w.n && (x = -w.v[0] - 2 * face[p][r]) <= alpha) { if (x > best) best = x; continue; } c.id = 0; ply++; path[ply] = path[ply - 1]; pathgen[ply] = pathgen[ply - 1]; x = -nega(1 - p, depth - 1, -beta, -alpha, 1, hk); ply--; }
    if (stopped) { mvat = from; return 0; } if (x > best) { best = x; bm = c.id; if (x > alpha) alpha = x; if (x >= beta) break; } }
  mvat = from; store(h, k, horizon == h0 ? PURE : depth, best, a0, beta, bm); return best; }

/* ---- the root ---- */
static struct { Mv m; s16 v, est; u8 done; } root[ROOTS + 2]; static int nroot; static u8 rootcut; static u8 rootpass, prepared; static int deepest; static s16 prevbest;
static void rack_(u8 p, const u8 *r) { u8 i, t, n = 0; u32 m, h = p ? 0x5BD1E995u : 0x1B873593u; for (t = 0; t < 27; t++) h = (h ^ (r[t] + 1)) * 0x01000193u ^ h >> 15; if (h == rackhash[p]) { rem_[p] = (1 << rn[p]) - 1; return; } rackhash[p] = h; levdirty[p] = 1; for (t = 0; t < 27; t++) { grp[p][t] = 0; for (i = 0; i < r[t]; i++) { grp[p][t] |= 1 << n; rt[p][n++] = t; } } rn[p] = n; rem_[p] = (1 << n) - 1; for (m = 0; m < 1u << n; m++) { avail[p][m] = 0; face[p][m] = 0; for (i = 0; i < n; i++) { if (m >> i & 1) face[p][m] += points[rt[p][i]]; else avail[p][m] |= rt[p][i] ? (u32)1 << rt[p][i] : ALL_LETTERS; } } }
void eg_begin(u8 passed) { u8 d, i; memcpy(keep_let, let, 512); memcpy(keep_csc, csc, 512); memcpy(keep_crs, crs, sizeof keep_crs); keep_on = onboard; mvs = mvs_; ords = ords_; mvat = 0; ply = 0; gen_++; pathgen[0] = gen_; flush(); pathgen[0] = gen_; memset(path[0].l, 0, sizeof path[0].l); memset(tt, 0, (ttmask + 1) * sizeof(Bucket));
  roothash = 0x6A09E667u; rackhash[0] = rackhash[1] = 0; rack_(0, rk); rack_(1, orack); for (d = 0; d < 2; d++) for (i = 0; i < 15; i++) linekey(&path[0], d, i); rootpass = passed; prepared = 0; deepest = 0; memset(&eg, 0, sizeof eg); stopped = 0; untilcheck = 4; }
void eg_end(void) { memcpy(let, keep_let, 512); memcpy(csc, keep_csc, 512); memcpy(crs, keep_crs, sizeof keep_crs); onboard = keep_on; }
static void to_play(const Mv *m, Play *q) { u8 d = m->line >= 15, ln = d ? m->line - 15 : m->line, sq = ln << 4 | m->start, k = 0, i = 0; memset(q, 0, sizeof *q); if (!m->n) { q->dir = PASS; return; } q->dir = d; q->sq = d ? SWAP(sq) : sq; q->score = m->score; q->n = m->n; for (; k < m->n || let[d][sq]; sq++, i++) if (!let[d][sq]) q->t[i] = m->t[k++]; q->len = i; }
s16 eg_greedy(void) { return playout(0, rootpass); }
static void prepare_root(void) { int i; Path *z = &path[0]; nroot = 0; rootcut = 0; fresh(); for (i = 0; i < LINES; i++) { const List *l = LISTOF(z, 0, i); int j; for (j = 0; j < l->n; j++) { if (nroot >= ROOTS) { rootcut = 1; break; } root[nroot].m = l->m[j]; root[nroot].v = l->m[j].used == rem_[0] ? l->m[j].score + 2 * face[1][rem_[1]] + 2000 : l->m[j].score - face[0][l->m[j].used]; nroot++; } } memset(&root[nroot].m, 0, sizeof(Mv)); root[nroot++].v = -500; prepared = 1; }
static void sortroot(void) { int i, j, h; for (h = 3280; h; h /= 3) for (i = h; i < nroot; i++) if (root[i].v > root[i - h].v) { __typeof__(root[0]) x = root[i]; for (j = i; j >= h && root[j - h].v < x.v; j -= h) root[j] = root[j - h]; root[j] = x; } }
/* one play of the root: its value with depth - 1 plies after it */
static int rootplay(const Mv *m, int depth, int alpha, int beta) { Undo u; int x; u16 r = rem_[0]; u32 dh; if (!m->n) { if (rootpass) return face[1][rem_[1]] - face[0][r]; ply++; path[ply] = path[ply - 1]; pathgen[ply] = pathgen[ply - 1]; x = -nega(1, depth - 1, -beta, -alpha, 1, roothash); ply--; return x; }
  if (m->used == r) return m->score + 2 * face[1][rem_[1]]; dh = make(m, &u); pathgen[ply] = pathgen[ply - 1]; rem_[0] = left_after(0, r, m); x = m->score - nega(1, depth - 1, m->score - beta, m->score - alpha, 0, roothash ^ dh); rem_[0] = r; unmake(&u); return x; }
/* a search of all the root's plays with a window; -> the best value, the plays' order as it is found */
static int rootsearch(int depth, int alpha, int beta) { int i, best = LOST, x; for (i = 0; i < nroot; i++) root[i].done = 0; for (i = 0; i < nroot; i++) { Mv m = root[i].m; if (!i) x = rootplay(&m, depth, alpha, beta); else { x = rootplay(&m, depth, alpha, alpha + 1); if (!stopped && x > alpha && x < beta) x = rootplay(&m, depth, alpha, beta); } if (stopped) break; root[i].done = 1; 
    if (x > best) { best = x; if (i && x > alpha) { __typeof__(root[0]) t = root[i]; int j; for (j = i; j; j--) root[j] = root[j - 1]; root[0] = t; } root[0].v = best; if (x > alpha) { alpha = x; if (eg_news) { Play q; to_play(&root[0].m, &q); eg_news(&q, x, depth); } } if (x >= beta) break; } } return best; }
u8 eg_run(Play *best, u8 maxdepth) { int d; if (!prepared) { prepare_root(); sortroot(); eg.value = eg_greedy(); prevbest = eg.value; } stopped = 0; untilcheck = 4; if (eg_stop && eg_stop()) stopped = 1;
  for (d = !deepest ? 1 : deepest == 1 ? 2 : deepest + 2; !eg.solved && !stopped && (!maxdepth || d <= maxdepth) && d < 30; d += d > 1 ? 2 : 1) { u32 h0 = horizon; int w = 12, a = prevbest - w, b = prevbest + w, v;
    for (;;) { canstop = 1; v = rootsearch(d, a, b); canstop = 0; if (stopped) break; if (v <= a) { a = a - w * 4 < -2000 ? -2000 : a - w * 4; w *= 4; } else if (v >= b) { b += w * 4; w *= 4; } else break; }
    if (stopped) { /* the first play of an unfinished depth is a better one if it came to the front */ if (root[0].done) { } break; } deepest = eg.depth = d; prevbest = eg.value = v; if (horizon == h0 && !rootcut) eg.solved = 1; if (nroot == 1) eg.solved = 1; }
  to_play(&root[0].m, best); best->eq = eg.value * 8; return 1; }
s16 eg_window(s16 a, s16 b, u8 maxdepth) { int d, v = EG_NONE; stopped = 0; untilcheck = 4; if (!prepared) { prepare_root(); sortroot(); } for (d = 1; d <= maxdepth; d++) { u32 h0 = horizon; int x; canstop = 1; x = rootsearch(d, a, b); canstop = 0; if (stopped) break; v = x; eg.depth = d; if (horizon == h0 && !rootcut) { eg.solved = 1; break; } } return v; }

/* ---- for the pre-endgame (peg.c): the same board with other racks. Lists and table stay: both know the racks ---- */
void eg_racks(const u8 *me, const u8 *other) { rack_(0, me); rack_(1, other); roothash = 0x6A09E667u ^ rackhash[0] * 5 ^ rackhash[1] * 3; ply = 0; mvat = 0; pathgen[0] = 0; fresh(); stopped = 0; untilcheck = 4; }
/* the value of one play, depth plies looked at (1: the playout after it). exact: it holds to the end. EG_NONE if stopped */
s16 eg_play(const Play *q, int depth, int a, int b, u8 *exact) { Mv m; u32 h0 = horizon; int v, i; u16 left; memset(&m, 0, sizeof m); if (q->dir <= DOWN) { m.score = q->score; m.n = q->n; m.line = (q->dir ? (q->sq & 15) + 15 : q->sq >> 4); m.start = q->dir ? q->sq >> 4 : q->sq & 15; m.id = 1; for (i = v = 0; i < q->len; i++) if (q->t[i]) m.t[v++] = q->t[i]; left = left_after(0, rem_[0], &m); m.used = rem_[0] & ~left; }
  rootpass = 0; canstop = 1; v = rootplay(&m, depth, a, b); canstop = 0; if (stopped) return EG_NONE; if (exact) *exact = horizon == h0; return v; }
/* every play of the first rack that uses only the tiles of k: at most n of them, best by score */
int eg_plays(Play *to, s16 *key, int n, const u8 *k, const s16 *worth) { int i, j, c = 0; for (i = 0; i < LINES; i++) { const List *l = LISTOF(&path[0], 0, i); for (j = 0; j < l->n; j++) { const Mv *m = l->m + j; u8 u[27], x, ok = 1; int e, y; memcpy(u, k, 27); for (x = 0; x < m->n; x++) { u8 t = m->t[x] & BLANK ? 0 : m->t[x]; if (!u[t]--) { ok = 0; break; } } if (!ok) continue;
      e = m->score * 8; if (worth) for (x = 0; x < 27; x++) e += u[x] * worth[x]; if (c == n && e <= key[n - 1]) continue; for (y = c < n ? c++ : n - 1; y && key[y - 1] < e; y--) { key[y] = key[y - 1]; to[y] = to[y - 1]; } key[y] = e; to_play(m, &to[y]); } } return c; }
/* the board has been the engine's in between: as it was at eg_begin() */
void eg_board(void) { memcpy(let, keep_let, 512); memcpy(csc, keep_csc, 512); memcpy(crs, keep_crs, sizeof keep_crs); onboard = keep_on; }
static void as_mv(const Play *q, u8 p, Mv *m) { int i, v; u16 left; memset(m, 0, sizeof *m); if (q->dir > DOWN) return; m->score = q->score; m->n = q->n; m->line = (q->dir ? (q->sq & 15) + 15 : q->sq >> 4); m->start = q->dir ? q->sq >> 4 : q->sq & 15; m->id = 1; for (i = v = 0; i < q->len; i++) if (q->t[i]) m->t[v++] = q->t[i]; left = left_after(p, rem_[p], m); m->used = rem_[p] & ~left; }
/* two plays, mine and the other's, and then depth - 2 plies: for the first side */
s16 eg_two(const Play *q, const Play *r, int depth, int a, int b, u8 *exact) { Mv m[2]; Undo u[2]; u32 h0 = horizon, h = roothash; int v = 0, i, x; u16 was[2]; canstop = 1; for (i = 0; i < 2; i++) { as_mv(i ? r : q, i, &m[i]); was[i] = rem_[i]; if (m[i].n) { h ^= make(&m[i], &u[i]); rem_[i] = left_after(i, rem_[i], &m[i]); } else { ply++; path[ply] = path[ply - 1]; } pathgen[ply] = pathgen[ply - 1]; v += i ? -m[i].score : m[i].score; }
  if (!rem_[1]) x = -2 * face[0][rem_[0]]; else if (!rem_[0]) x = 2 * face[1][rem_[1]]; else x = nega(0, depth > 2 ? depth - 2 : 0, a - v, b - v, !m[1].n, h); for (i = 2; i--; ) { if (m[i].n) unmake(&u[i]); else ply--; rem_[i] = was[i]; } canstop = 0; if (stopped) return EG_NONE; *exact = horizon == h0; return v + x; }
