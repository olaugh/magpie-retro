/* The search, for a console with 2 MB: a graph that reads words from their first letter only, and no word map. From magpie-68k/twoway68 (search2.h), with one of its two ways.
   What a rack can spell on open squares is worked out once for all lines, level by level: level k holds every way to lay k tiles that begins a word, with its node and the letters that may go on. A play from
   square s is found by the walk on from the entries of level k, where k open squares lie before the first that is crossed or holds a tile. A start's bounds say what the best word from it that ends at a square or
   beyond can be; the starts are walked from the best bound on, each only as far as its bounds promise more than the best play so far.
   GEN and the walk's stack lie in the processor's fast memory on the console (FAST, see psx/hw.h). The same C on the Mac */
#ifndef PRES
#define PRES 5400                /* entries, 20 bytes each with their set */
#endif
#define LEVELS 7
typedef struct { u32 node; s16 sum; u8 used, t[7], spare[2]; } Pre;     /* sum: eighths, the tiles' points; used: which tiles; t: the tiles, the first laid first. The letters that go on are apart, in presets, so that a list of them is tested quickly */
typedef struct { s16 fin; u8 used, left; u32 letters; } St;     /* fin: eighths, what these tiles used add to the score; letters: of those left, all bits with a blank */
#define LB(l) (0x80000000u >> (l))      /* the bit of a letter in the search's own sets; those of the board (crs, rmask) have it at 1 << l */
static u32 turned(u32 m) { u32 r = 0; u8 l; for (l = 1; l < 27; l++) if (m >> l & 1) r |= LB(l); return r; }
#define EVERY 0x7FFFFFE0u
typedef struct { u32 set; const s16 *pts; s16 across, tpts; u8 kind, tile, laid, mul; } Sq;       /* across: eighths or -1; pts: eighths by letter; tpts: a tile's; mul: 1, 2 double word, 3 triple */
typedef struct { u16 off; const s16 *pts; } Fix;
typedef struct Start_ { s16 e[15]; u8 sq, next, last, d; } Start;       /* e: the best that a word from here that ends at a square or beyond it can be */
typedef struct { s32 thresh; Sq *lim, *conn, *from; const Pre *cur; const Start *z; u32 want; s16 wm; u8 opens, laid; Fix fix[8]; u8 slot[32]; } Gen;
/* lim: the last square worth reaching (0: none); conn: the first that joins the word to the board; from: the word's first square; cur: the entry a word goes on from, with laid tiles; wm: word multiplier of the squares before;
   fix: which of cur's tiles lie on letter bonuses, and what they gain, ending in off 0; z: the start whose walk it is; slot: the places of a letter's tiles in the set */
#ifdef PSX
#define GEN (*(Gen *)0x1F800000)
#define pt_ ((s16 (*)[32])0x1F800188)           /* 392 and 584: psx/walk.S */
#define hib8 ((u16 *)0x1F800248)
#define st_ST
#else
static Gen gen_; static s16 pt_[3][32]; static u16 hib8[128];
#define GEN gen_
#define st_ST static
#endif
static u16 lev[LEVELS + 3]; static u8 levels, fullup;  /* level k: from lev[k], ending in a set of all bits */
u32 *presets; void *prerest;       /* room for PRES of each */
#define REST ((Pre *)prerest)
st_ST St st_[128]; static u32 rset; static const s16 nopts[32]; static struct { Sq wall, q[30][17]; } sqr; static u8 sqdone[30]; static Sq open_[17];
#define MAXSTART 250
static Start start[MAXSTART + 1]; static u8 bucket[256];
#define NOEQ (-32000)
static void setline(u8 d, u8 ln) { D = d; line = ln; L = let[d]; X = csc[d]; S = crs[d]; }
static u32 letters_of(u32 a) { u32 m = 0, w; do { w = ARC(a); a += 4; m |= LB(w & 31); } while (!A_LAST(w)); return m; }
static void setthresh(void) { GEN.thresh = GEN.opens ? -32767 : thresh < -20000 ? -20000 : thresh; }      /* st_[0].fin is lower: a word must have a new tile. The first play's words are valued in anywhere() */

/* ---- a play that is enough: its last square, the tiles used, its equity ---- */
static s16 openb[8][9]; static u8 olim;
static void openlimit(void) { u8 k; for (;; olim--) { for (k = 0; k < 8; k++) if (openb[k][olim + 1] > thresh) { GEN.lim = open_ + olim; return; } if (!olim) { GEN.lim = 0; return; } } }
/* the first play: every word the rack makes is found once, from square 0, and tried from every start that has it cross the centre. openb: the bounds, by the start and the number of letters */
static void anywhere(u8 n, const St *u) { static Play q; u8 i, k, t, b, v, wm; s16 ms, e; for (k = n > 7 ? 0 : 8 - n; k < 8; k++) if (openb[k][n] > thresh) { ms = 0; wm = 1;
    for (i = 0; i < n; i++) { t = open_[i].laid; b = bon[0x70 | (k + i)]; v = 0; if (!(t & BLANK) && !SUBBED(t)) { v = points[t]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } ms += v; if (b == 3) wm += wm; else if (b == 4) wm = wm + wm + wm; q.t[i] = t; }
    e = 0; for (i = wm; i; i--) e += ms; q.score = e + (u->used == 127 ? 50 : 0); e = (e << 3) + u->fin + opening(q.t, k, n); if (e <= thresh) continue;
    for (; i < 16; i++) if (i >= n) q.t[i] = 0; q.eq = e; q.sq = 0x70 | k; q.dir = 0; q.len = q.n = n; place(&q); } openlimit(); setthresh(); }
/* a play that is enough: from GEN.from to b; the tiles used; its equity */
st_ST __attribute__((noinline)) void record1(const Sq *b, const St *u, s32 eq) { static Play q; u8 n, i, k = 0, c, first; const Sq *a = GEN.from, *s; const u8 *t = GEN.cur->t;
  if (GEN.opens) { plays_seen++; anywhere((u8)(b - a) + 1, u); return; }
  D = GEN.z->d; line = GEN.z->sq & 0xF0; first = GEN.z->sq & 15; n = (u8)(b - a) + 1; plays_seen++; c = GEN.laid;
  for (s = a, i = 0; ; s++, i++) { if (c) { c--; q.t[i] = *t++; k++; } else if (!s->tile) { k++; q.t[i] = s->laid; if (D && s->across >= 0 && !(u->used & (u->used - 1))) return; } else q.t[i] = 0; if (s == b) break; }     /* one tile, and found across as well */
  for (i = n; i < 16; i++) q.t[i] = 0; q.eq = (s16)eq; q.score = ((s16)eq - u->fin) >> 3; if (k == 7) q.score += 50; q.sq = D ? SWAP((u8)(line | first)) : (u8)(line | first); q.dir = D; q.len = n; q.n = k; place(&q); setthresh();
  { Sq *l = GEN.lim; const s16 *e; if (!l) return; e = GEN.z->e + first + (l - a); while (*e <= thresh) { if (l == a) { l = 0; break; } l--; e--; } GEN.lim = l; } }

/* ---- the words from one list on: q the square, a the list, t the tiles used, wm the word's multiplier, ms and cs the points so far of the word and of those across, s the letters that may lie on q ---- */
#ifdef PSX
extern void walk(u32 p, Sq *q);
#define from_level walk
#else
static void on(Sq *q, u32 a, const St *t, s32 wm, s32 ms, s32 cs, u32 s);
#define PUT(m_, l_, v_) { const St *u = t + (hib8[m_] >> 3); s32 ms2 = ms + (v_), cs2 = cs, wm2 = wm * q->mul; q->laid = (l_); if (q->across >= 0) cs2 += (q->across + (v_)) * q->mul; \
    if ((w & A_ACC) && !q[1].tile) { s32 e = cs2 + u->fin + ms2 * wm2; if (e > GEN.thresh && q >= GEN.conn) record1(q, u, e); } \
    if (A_KID(w) && q < GEN.lim) { u32 z = q[1].set; if (q[1].tile || (z &= u->letters) != 0) on(q + 1, KID(w), u, wm2, ms2, cs2, z); } }
static void on(Sq *q, u32 a, const St *t, s32 wm, s32 ms, s32 cs, u32 s) { u32 w, m;
  while (q->tile) { u32 l = q->tile & 31; for (;; a += 4) { w = ARC(a); if ((w & 31) == l) break; if (A_LAST(w)) return; } ms += q->tpts;
    if ((w & A_ACC) && !q[1].tile) { s32 e = cs + t->fin + ms * wm; if (e > GEN.thresh && q >= GEN.conn) record1(q, t, e); } if (q >= GEN.lim || !A_KID(w)) return; a = KID(w); q++; s = q->set; if (!q->tile && !(s &= t->letters)) return; }
  for (;; a += 4) { w = ARC(a);
    if (s << (w & 31) >> 31) { u32 l = w & 31; if ((m = GEN.slot[l] & t->left) != 0) PUT(m, l, q->pts[l]) if ((m = GEN.slot[0] & t->left) != 0) PUT(m, l | BLANK, 0) if (q > GEN.lim) return; if (!(s &= ~LB(l))) return; }
    if (A_LAST(w)) return; } }
/* the entries of a level from number p on that go on with a letter of GEN.want, from square q on */
static void from_level(u32 p, Sq *q) { const u32 *z = presets + p; u32 s, want = GEN.want; const Pre *m; const Fix *f; const St *t; s32 ms;
  for (; ; z++) { u32 y = *z; if (!(s = y & want)) continue; if (y == ~(u32)0) return; m = REST + (z - presets); t = st_ + m->used; if (!q->tile && !(s &= t->letters)) continue; ms = m->sum; for (f = GEN.fix; f->off; f++) { u8 l = ((const u8 *)m)[f->off]; if (!(l & BLANK)) ms += f->pts[l]; } GEN.cur = m;
    on(q, m->node, t, GEN.wm, ms, 0, s); if (q > GEN.lim) return; } }
#endif
/* the next level, or none when there is no room */
static u8 level_up(void) { u32 p = lev[levels], q = lev[levels + 1], set, a, w, ch, x, m; const St *t; Pre *r; const Pre *b; u8 l, k;
  for (; (set = presets[p]) != ~(u32)0; p++) { b = REST + p; t = st_ + b->used; set &= rset & t->letters; if (!set) continue;
    for (a = b->node; ; a += 4) { w = ARC(a); if ((set << (w & 31) >> 31) && A_KID(w)) { l = w & 31; ch = KID(w); x = letters_of(ch); for (k = 0; k < 2; k++) if ((m = GEN.slot[k ? 0 : l] & t->left) != 0) { r = REST + q; *r = *b; r->node = ch; presets[q++] = x; r->used = t->used | hib8[m] >> 3; r->t[levels] = k ? l | BLANK : l; r->sum = b->sum + (k ? 0 : pt_[0][l]); }
        if (q > PRES - 3) { fullup = 1; return 0; } }
      if (A_LAST(w)) break; } } presets[q++] = ~(u32)0; levels++; lev[levels + 1] = (u16)q; return 1; }

/* the bounds of the words that start at square c, as the line is in FIT: e[], for every square one may end at, NOEQ elsewhere, with max the best from each on; returns the last such, or 255 */
static u8 ends(u8 c, s16 *e, u8 max) { const Fit *f = FIT + c; u8 any = 0, last = 255, i; s32 p = 0, b = 0, w = 1, n = 0, m = 0, n2 = 0, n3 = 0, v, k; for (i = c; i < 15; i++) e[i] = NOEQ;
  for (i = c; ; i++, f++) { k = f->k; if (k == Q_TILE) { p += f->p; any = 1; } else { if (!k || n == nrack) break; n++; w *= f->w; if (k == Q_CROSS) { any = 1; p += f->p; b += f->b; } else { m++; if (k > Q_FREE) { n2++; if (k > Q_FREE + 1) n3++; } } if (!onboard && i == 7) any = 1; }
    if (any && n && f[1].k != Q_TILE) { v = p + dsum[m] + dsum[n2] + dsum[n3]; e[i] = ((v * w + b) << 3) + keepval[nrack - n]; last = i; } }
  if (max && last != 255) { v = NOEQ; for (i = last + 1; i-- > c; ) { if (e[i] > v) v = e[i]; e[i] = v; } } return last; }

/* what every set of tiles used is worth, and leaves. t: the rack's tiles, pv: what n tiles laid are worth besides, or none */
static void states2(St *z, const s16 *v, const s16 *pv, const u8 *t, u8 all) { u32 i, j, u; static u8 cnt[128]; if (!cnt[127]) for (i = 1; i < 128; i++) cnt[i] = cnt[i >> 1] + (i & 1); z[all].letters = 0; for (i = 0; ; i++) { u = all ^ i; z[u].used = u; z[u].left = i; z[u].fin = v[u] + pv[cnt[u]]; if (i) { for (j = 0; !(i >> j & 1); j++) ; z[u].letters = t[j] ? z[u | (1 << j)].letters | LB(t[j]) : ~(u32)0; } if (i == all) break; } }
static void states(void) { u8 i, n, h, j; for (i = 1; i < 128; i++) { n = i; for (h = 64; !(n & h); h >>= 1) ; hib8[i] = h << 3; } rset = turned(rmask); s16 pv[8], v; static s16 w[128]; static u8 t[7]; for (i = 0; i < 27; i++) { GEN.slot[i] = 0; v = SUBBED(i) ? 0 : points[i]; v <<= 3; pt_[0][i] = v; pt_[1][i] = v + v; pt_[2][i] = v + v + v; }
  for (i = 0; i < nrack; i++) { j = rtile[i]; if (!j && sub[0] != 255) j = sub[i]; t[i] = j; GEN.slot[j] |= (u8)(1 << i); } for (i = 0; i < 8; i++) pv[i] = 0;
  if (inbag) { for (i = 0; i <= nrack; i++) pv[i] = peg_value(i); states2(st_, lval, pv, t, full); }
  else { v = 0; for (i = 0; i < nrack; i++) v += points[rtile[i]]; w[0] = -(v << 4) - 80; for (n = 0, h = 1; n < nrack; n++, h <<= 1) { v = points[rtile[n]] << 4; for (i = 0; i < h; i++) w[i | h] = w[i] + v; } w[full] = out_bonus; states2(st_, w, pv, t, full); }
  if (nrack == 7) st_[127].fin += 400; st_[0].fin = -30000; }
/* the squares of a line, once a search */
static Sq *squares(void) { u8 n = (line >> 4) + (D ? 15 : 0), i, k, b, x; Sq *q = sqr.q[n], *s = q; if (sqdone[n]) return q; sqdone[n] = 1;
  for (i = 0; i < 15; i++, s++) { k = L[line | i]; b = bon[line | i]; x = X[line | i]; s->laid = 0; s->tile = k; if (k) { s->set = LB(k & 31); s->across = -1; s->kind = 255; s->mul = 1; s->tpts = k & BLANK ? 0 : points[k] << 3; continue; }
    s->set = x == NOCROSS ? rset : turned(S[line | i] & rmask); s->pts = pt_[b == 1 ? 1 : b == 2 ? 2 : 0]; s->kind = b; s->mul = b == 3 ? 2 : b == 4 ? 3 : 1; s->across = x == NOCROSS ? -1 : (s16)x << 3; s->tpts = 0; } s->tile = 0; s->set = 0; return q; }       /* a wall on both sides */
/* a start's words: what the walk needs in GEN, then from_level. Nothing, if its bounds have fallen behind */
static void start_at(const Start *z) { Sq *q, *s, *l; Fix *f = GEN.fix; u8 k = 0, i, j, c = z->sq & 15; s32 wm = 1;
  for (i = z->last; z->e[i] <= thresh; i--) if (i == c) return; setline(z->d, z->sq & 0xF0); q = squares(); GEN.z = z; l = GEN.lim = q + i; q += c; GEN.from = q; for (s = q; !s->tile && s->across < 0 && s != l; s++) k++; GEN.conn = s;
  while (levels < k && levels < LEVELS && !fullup) level_up(); j = k < levels ? k : levels; GEN.laid = j; GEN.want = j < k ? rset : s->set;
  for (i = 0; i < j; i++, q++) { if (q->kind == 1 || q->kind == 2) { f->off = (u16)((const u8 *)&((Pre *)0)->t[i] - (const u8 *)0); f->pts = pt_[q->kind - 1]; f++; } else wm *= q->mul; } f->off = 0; GEN.wm = wm; from_level(lev[j], q); }
static void first_play(void) { static Start w; u8 k, n, i; Sq *s; setline(0, 0x70); fitline(); for (k = 0; k < 8; k++) { u8 l; for (n = 0; n < 9; n++) openb[k][n] = NOEQ; l = ends(k, w.e, 0); if (l != 255) for (n = nrack; n >= 8 - k; n--) { openb[k][n] = w.e[k + n - 1]; if (n < nrack && openb[k][n + 1] > openb[k][n]) openb[k][n] = openb[k][n + 1]; } }
  for (i = 0, s = open_; i < 17; i++, s++) { s->set = rset; s->pts = nopts; s->across = -1; s->kind = 0; s->mul = 1; s->tile = 0; s->tpts = 0; }
  GEN.opens = 1; olim = nrack - 1; openlimit(); setthresh(); GEN.conn = GEN.from = open_; GEN.want = rset; GEN.wm = 1; GEN.laid = 0; GEN.fix[0].off = 0; GEN.cur = REST; if (GEN.lim) from_level(0, open_); GEN.opens = 0; }
static void search(void) { u8 d, r, c, i, n = 0, last; u16 b; s16 v; static u8 bf[16]; Start *z = start;
  states(); for (i = 0; i < 30; i++) sqdone[i] = 0; lev[0] = 0; lev[1] = 2; levels = fullup = 0; presets[0] = EVERY; presets[1] = ~(u32)0; REST[0].node = root_; REST[0].used = 0; REST[0].sum = 0;
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  GEN.opens = 0; if (!onboard) { first_play(); return; } setthresh(); for (b = 0; b < 256; b++) bucket[b] = 255;
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) { u8 far; TICK; if (simcut) return; setline(d, r << 4); { const u32 *x = (const u32 *)(L + line), *y = (const u32 *)(X + line); /* the 16th place is a wall: no tile, nothing across */ if (!(x[0] | x[1] | x[2] | x[3]) && !~(y[0] & y[1] & y[2] & y[3])) continue; } fitline();
      for (far = 99, c = 16; c--; ) { i = FIT[c].k; far = i == Q_TILE || i == Q_CROSS ? 0 : i == Q_SHUT ? 99 : far < 99 ? far + 1 : 99; bf[c] = far; }        /* open squares before the first that joins the board */
      for (c = 0; c < 15; c++) { if (bf[c] > nrack || (c && L[line | (c - 1)])) continue; last = ends(c, z->e, 1); if (last == 255 || z->e[c] <= thresh) continue; z->sq = line | c; z->d = D; z->last = last;
        if (n == MAXSTART) { start_at(z); setline(d, r << 4); continue; } v = z->e[c] >> 4; if (v < -64) v = -64; if (v > 191) v = 191; v += 64; z->next = bucket[v]; bucket[v] = n++; z++; } }
  for (b = 256; b--; ) while ((i = bucket[b]) != 255) { bucket[b] = start[i].next; TICK; if (simcut) return; start_at(start + i); } }
