/* The search of the 68000 machines: a DAWG read left to right, by the square a word starts on. The idea is that of magpie-dos/pc5150 (search86.h).
   What a rack can spell on open squares is the same everywhere, so it is worked out once: level k holds every way to lay k tiles that begins a word, with
   its node, the tiles used and the letters that may follow. A word's first square that is crossed or holds a tile comes k open squares after its start: the
   entries of level k that go on with a letter allowed there are carried on square by square. Starts go in the order of their bounds, the best first; end
   squares have bounds of their own, which stop a word where nothing further can be enough.
   Everything about the tiles left is found by the set of those used (St), so nothing has to be put back on the way out.
   The C below is what the assembly (search68.s) does, line by line; CHECK68 runs both and compares */
#define PRES 5400                /* entries: 12 bytes each, and all within 64 KB */
#ifndef LEVELS
#define LEVELS 7
#endif
typedef struct { u32 node, set; u16 from; u8 used, t; } Pre;    /* from: bytes from pre[0] */
typedef struct { s16 fin; u8 used, left; u32 letters; } St;     /* fin: eighths, what these tiles used add to the score; letters: of those left, bit 0 a blank */
typedef struct { u32 set; const s16 *pts; s16 across; u16 wbonus; u8 tile, laid; s16 tpts; } Sq;       /* across: eighths or -1; wbonus: 0, 1 double, 2 triple; pts: eighths by letter */
struct { s16 thresh; u8 opens, spare; Sq *lim, *conn, *from; u8 *d; u16 *k; u32 wrap; u8 slot[32]; u16 take[128]; } GEN;       /* lim: the last square worth reaching, 0 none; conn: the first that joins the word to the board; slot: the
                                                                           places of a letter's tiles in the set; take: 8 x the highest bit */
Pre *pre68; static u16 lev[10]; static u8 levels, fullup;       /* level k: pre[lev[k]] to pre[lev[k + 1]]; pre68: room for PRES of them */
St st68[128]; s16 pt68[3][32]; static const s16 nopts[32]; static Sq sqs[30][17]; static u8 sqdone[30]; static Sq open_[17];
#define MAXSTART 200
typedef struct { s16 e[15]; u8 sq, next, last, d; } Start; static Start start[MAXSTART]; static u8 bucket[256];      /* e: the best that a word from here ending at a square or later can be */
static u8 *L, *X; static u32 *S; static u8 D, line, first; static s16 *ends_; static u8 laststart;
#define NOEQ (-32000)
static void setline(u8 d, u8 ln) { D = d; line = ln; L = let[d]; X = csc[d]; S = crs[d]; }
static u32 letters_of(u32 a) { u32 m = 0; u8 o; do { o = ARC(a); a++; m |= bit[o & 31]; N(n_prearcs++); } while (!(o & A_END)); return m; }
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
#endif
void record68(const Sq *b, const St *u, s32 eq) { static Play q; u8 n, i, k = 0; const Sq *a = GEN.from, *s; 
#ifdef CHECK68
  if (ck) { ck_note(b, u, eq); return; }
#endif
  N(n_rec++); plays_seen++; n = (u8)(b - a) + 1; if (GEN.opens) { anywhere(n, u); return; }
  for (s = a, i = 0; i < n; i++, s++) if (!s->tile) { k++; q.t[i] = s->laid; if (D && s->across >= 0 && !(u->used & (u->used - 1))) return; } else q.t[i] = 0;     /* one tile, and found across as well */
  for (; i < 16; i++) q.t[i] = 0; q.eq = (s16)eq; q.score = ((s16)eq - u->fin) >> 3; if (k == 7) q.score += 50; q.sq = D ? SWAP((u8)(line | first)) : (u8)(line | first); q.dir = D; q.len = n; q.n = k; place(&q); setthresh();
  { const s16 *e = ends_ + (GEN.lim - a) + first; Sq *l = GEN.lim; if (!l) return; while (*e <= thresh) { if (l == a) { l = 0; break; } l--; e--; } GEN.lim = l; } }

/* ---- the words from one list on ---- */
#if !defined(ASM68) || defined(CHECK68)
static u8 hib(u8 m) { u8 b = 128; while (!(m & b)) b >>= 1; return b; }
static void on(Sq *q, u32 a, const St *t, u8 wm, s16 ms, s16 cs);
static void put(Sq *q, u32 a, u8 o, const St *u, u8 l, s16 v, u8 wm, s16 ms, s16 cs) { s16 x = q->across, e; u8 i; u32 ch; N(n_lay++); q->laid = l; ms += v; if (x >= 0) x += v; else x = 0; cs += x; if (q->wbonus) { cs += x; if (q->wbonus == 2) { cs += x; wm = wm + wm + wm; } else wm += wm; }
  if ((o & A_ACC) && !q[1].tile) { e = cs + u->fin; for (i = wm; i; i--) e += ms; if (e > GEN.thresh && q >= GEN.conn) record68(q, u, e); }
  if (q < GEN.lim && (ch = to(a, o)) != 0) on(q + 1, ch, u, wm, ms, cs); }
static void on(Sq *q, u32 a, const St *t, u8 wm, s16 ms, s16 cs) { u8 o, l, m, i; u32 s; s16 e;
  while (q->tile) { l = q->tile & 31; for (;; a++) { o = ARC(a); N(n_arcs++); if ((o & 31) == l) break; if (o & A_END) return; } ms += q->tpts;
    if ((o & A_ACC) && !q[1].tile) { e = cs + t->fin; for (i = wm; i; i--) e += ms; if (e > GEN.thresh && q >= GEN.conn) record68(q, t, e); } if (q >= GEN.lim) return; a = to(a, o); if (!a) return; q++; }
  s = q->set; if (!(t->letters & 1)) s &= t->letters; if (!s) return;
  for (;; a++) { o = ARC(a); N(n_arcs++); l = o & 31;
    if (s & bit[l]) { if ((m = GEN.slot[l] & t->left) != 0) put(q, a, o, t + hib(m), l, q->pts[l], wm, ms, cs); if ((m = GEN.slot[0] & t->left) != 0) put(q, a, o, t + hib(m), l | BLANK, 0, wm, ms, cs); if (q > GEN.lim) return; }
    if (o & A_END) return; } }
/* the entries p to e that go on with a letter of want: their tiles laid from square a, then on from q */
static void from_c(const Pre *p, const Pre *e, u32 want, Sq *a, Sq *q) { const Pre *m; Sq *s; u8 wm; s16 ms; for (; p < e; p++) { N(n_test++); if (!(p->set & want)) continue; N(n_hit++); ms = 0; wm = 1;
    for (s = q, m = p; s != a; m = (const Pre *)((const u8 *)pre68 + m->from)) { s--; s->laid = m->t; if (!(m->t & BLANK)) ms += s->pts[m->t]; if (s->wbonus) wm = s->wbonus == 1 ? wm + wm : wm + wm + wm; }
    on(q, p->node, st68 + p->used, wm, ms, 0); if (!GEN.lim) return; } }
/* the next level from entries p to e, at q: returns its end, or 0 when there is no room */
static Pre *level_c(const Pre *p, const Pre *e, Pre *q, u32 mask) { u8 o, l, m, k; u32 a, ch, set; const St *t; for (; p < e; p++) { set = p->set & mask; t = st68 + p->used; if (!(t->letters & 1)) set &= t->letters; if (!set) continue;
    for (a = p->node; ; a++) { o = ARC(a); N(n_prearcs++); l = o & 31; if ((set & bit[l]) && (ch = to(a, o)) != 0) { u32 z = letters_of(ch); for (k = 0; k < 2; k++) if ((m = GEN.slot[k ? 0 : l] & t->left) != 0) { q->node = ch; q->set = z; q->used = t->used | hib(m); q->t = k ? l | BLANK : l; q->from = (u16)((const u8 *)p - (const u8 *)pre68); q++; }
        if (q > pre68 + PRES - 2) return 0; }
      if (o & A_END) break; } } return q; }
#endif
/* the bounds of the words that start at square c, as the line is in FIT: e[]; returns the last square one may end at, or 255 */
static u8 ends_c(u8 c, s16 *e) { Span s; const Fit *f = FIT + c; u8 i, any = 0, last = 255; s16 v, t; for (i = 0; i < 15; i++) e[i] = NOEQ; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0;
  for (i = c; ; i++, f++) { if (f->k == Q_TILE) { s.p += f->p; any = 1; } else { if (!f->k || s.n == nrack) break; s.n++; if (f->w > 1) s.w = f->w == 2 ? s.w + s.w : s.w + s.w + s.w; if (f->k == Q_CROSS) { any = 1; s.p += f->p; s.b += f->b; } else { s.m++; if (f->k > Q_FREE) { s.n2++; if (f->k > Q_FREE + 1) s.n3++; } } if (!onboard && i == 7) any = 1; N(n_span++); }
    if (any && s.n && f[1].k != Q_TILE) { v = s.p + dsum[s.m] + dsum[s.n2] + dsum[s.n3]; t = v; { u8 w; for (w = s.w; w > 1; w--) t += v; } e[i] = ((t + s.b) << 3) + keepval[nrack - s.n]; last = i; } }
  if (last == 255) return 255; v = NOEQ; for (i = last + 1; i-- > c; ) { if (e[i] > v) v = e[i]; e[i] = v; } return last; }
#ifdef ASM68
extern void from68(const Pre *p, const Pre *e, u32 want, Sq *a, Sq *q); extern Pre *level68(const Pre *p, const Pre *e, Pre *q, u32 mask); extern u32 ends68(const Fit *f, s16 *e); static u8 ends_a(u8 c, s16 *e) { u8 l = (u8)ends68(FIT + c, e + c); return l == 255 ? l : l + c; }
#endif
#ifdef CHECK68
#include "check68.h"
#elif defined(ASM68)
#define FROM from68
#define LEVEL level68
#define ENDS ends_a
#else
#define FROM from_c
#define LEVEL level_c
#define ENDS ends_c
#endif

static u8 level_up(void) { Pre *q = LEVEL(pre68 + lev[levels], pre68 + lev[levels + 1], pre68 + lev[levels + 1], rmask); if (!q) { fullup = 1; return 0; } levels++; lev[levels + 1] = (u16)(q - pre68); N(n_pre += lev[levels + 1] - lev[levels]); return 1; }
/* what every set of tiles used is worth, and leaves. t: the rack's tiles, pv: what n tiles laid are worth besides, or none */
#if !defined(ASM68) || defined(CHECK68)
static void states_c(St *z, const s16 *v, const s16 *pv, const u8 *t, u8 all, u8 some) { u8 i, j, u, n; z[all].letters = 0; for (i = 0; ; i++) { u = all ^ i; n = 0; for (j = u; j; j >>= 1) n += j & 1; z[u].used = u; z[u].left = i; z[u].fin = v[u] + (some ? pv[n] : 0); if (i) { for (j = 0; !(i >> j & 1); j++) ; z[u].letters = z[u | (1 << j)].letters | bit[t[j]]; } if (i == all) break; } }
static void squares_c(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Sq *s, u32 mask) { u8 i, k, b; for (i = 0; i < 15; i++, s++) { k = *l++; b = *o++; s->laid = 0; s->tile = k; if (k) { s->set = bit[k & 31]; s->across = s->wbonus = -1; s->tpts = k & BLANK ? 0 : points[k] << 3; z++; x++; continue; }
    s->set = *z++ & mask; s->pts = pt68[b == 1 ? 1 : b == 2 ? 2 : 0]; s->wbonus = b >= 3 ? b - 2 : 0; s->across = *x == NOCROSS ? -1 : (s16)*x << 3; x++; s->tpts = 0; } s->tile = 0; s->set = 0; }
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
static void ck_squares(const u8 *l, const u8 *x, const u32 *z, const u8 *o, Sq *s, u32 mask) { static Sq y[17]; u8 i; ck_lines++; squares_c(l, x, z, o, y, mask); squares68(l, x, z, o, s, mask); for (i = 0; i < 16; i++) if (y[i].set != s[i].set || y[i].tile != s[i].tile || (i < 15 && (y[i].across != s[i].across || y[i].tpts != s[i].tpts || (!y[i].tile && (y[i].pts != s[i].pts || y[i].wbonus != s[i].wbonus))))) { ck_linesbad++; break; } }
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
static Sq *squares(void) { u8 n = (line >> 4) + (D ? 15 : 0); Sq *q = sqs[n]; if (!sqdone[n]) { sqdone[n] = 1; SQUARES(L + line, X + line, S + line, bon + line, q, rmask); } return q; }
static void walk(u8 k, u32 want, Sq *q) { u8 j; while (levels < k && levels < LEVELS && !fullup) level_up(); j = k < levels ? k : levels; if (j < k) want = ALL_LETTERS; FROM(pre68 + lev[j], pre68 + lev[j + 1], want, q, q + j); }
static void start_at(const Start *z) { Sq *q, *s; u8 k = 0, i; setline(z->d, z->sq & 0xF0); first = z->sq & 15; ends_ = (s16 *)z->e; q = squares(); 
  for (i = z->last; z->e[i] <= thresh; i--) if (i == first) return; N(n_starts++); GEN.lim = q + i; q += first; GEN.from = q; for (s = q; !s->tile && s->across < 0 && s < GEN.lim; s++) k++; GEN.conn = s;
  walk(k, s->set, q); }
static void first_play(void) { u8 k, n, i; Sq *s; setline(0, 0x70); fitline(); for (k = 0; k < 8; k++) { for (n = 0; n < 9; n++) openb[k][n] = NOEQ; if (ends_c(k, start[0].e) != 255) for (n = 8 - k; n <= nrack; n++) openb[k][n] = start[0].e[k + n - 1]; }
  for (i = 0, s = open_; i < 17; i++, s++) { s->set = rmask; s->pts = nopts; s->across = -1; s->wbonus = 0; s->tile = 0; s->tpts = 0; }
  GEN.opens = 1; olim = nrack - 1; openlimit(); setthresh(); GEN.conn = GEN.from = open_; if (GEN.lim) FROM(pre68, pre68 + 1, ALL_LETTERS, open_, open_); GEN.opens = 0; }
static u8 reach[16];     /* open squares before one that joins the board */
static void search(void) { u8 d, r, c, i, n = 0, last; s16 v; u16 b;
  GEN.d = d68; GEN.k = k68; GEN.wrap = wrap68; states(); for (i = 0; i < 30; i++) sqdone[i] = 0; lev[0] = 0; lev[1] = 1; levels = fullup = 0; pre68[0].node = DROOT; pre68[0].used = 0; pre68[0].set = ALL_LETTERS; pre68[0].from = 0;
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  if (!onboard) { first_play(); return; } setthresh(); for (b = 0; b < 256; b++) bucket[b] = 255;
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { TICK; if (simcut) return; setline(d, r << 4); { const u8 *x = L + line, *y = X + line; for (i = 15; i && !*x && *y == NOCROSS; i--) x++, y++; if (!i) continue; } FITLINE(); { u8 far = 99; for (c = 16; c--; ) { u8 k = FIT[c].k; far = k == Q_TILE || k == Q_CROSS ? 0 : k == Q_SHUT ? 99 : far < 99 ? far + 1 : 99; reach[c] = far; } }
      for (c = 0; c < 15; c++) { Start *z = start + n; if (reach[c] > nrack || L[(u8)((line | c) - 1)]) continue; last = ENDS(c, z->e); if (last == 255 || z->e[c] <= thresh) continue; z->sq = line | c; z->d = d; z->last = last; if (n == MAXSTART - 1) { start_at(z); setline(d, r << 4); continue; }
        v = z->e[c] >> 4; if (v < -64) v = -64; if (v > 191) v = 191; b = v + 64; z->next = bucket[b]; bucket[b] = n++; } }
  for (b = 256; b--; ) for (i = bucket[b]; i != 255; i = start[i].next) { TICK; if (simcut) return; if (start[i].e[start[i].sq & 15] > thresh) start_at(start + i); } }
