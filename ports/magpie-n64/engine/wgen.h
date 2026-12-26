/* The search with the word map. Part of engine_p.c, after the shared engine.c, whose board, rack, leaves and list of best plays it uses. After the prototype in
   ../../magpie-nspire/wmp. It finds plays worth the same as the graph's search does (of equal ones perhaps another), as many as are wanted.
   Every anchor is split by how many groups of tiles its plays go through and how many tiles they lay; each such slot has a bound; the best bound is looked at first,
   until none is above the worst play kept. In a slot, each different set of the rack's tiles is looked up together with the tiles played through. */
#define WMAX 2000
typedef struct { Bits k; u32 h; s16 lv; u8 mask, nb; const WEnt *e; u32 set; u8 ds[8]; } Sub;     /* the letters; their sum; value of what it leaves (50 points in it for seven); its tiles; blanks among them;
   what it makes by itself: the entry; sums of its k highest tiles */
typedef struct { Bits k; u32 h; s16 b, fx; u8 sq, dir, n, len, c0, c1, w, m, n2, n3; } Slot;    /* the tiles played through; the most its plays can score, eighths; anchor; tiles to lay; word length; leftmost and rightmost start.
   For a bound by the tiles themselves, the most of each over its placements: fx points whatever is laid, w word multiplier, m free tiles, n2 and n3 on DL or better and on TL */
static Sub sub_[128]; static u8 sfrom[9], sfrom_end[9]; static s16 npbest[8]; static u8 npword[8];
static Slot slot_[WMAX]; static u32 heap_[WMAX + 1]; static int nslot;
static struct { s16 b, fx; u8 c0, c1, len, on, w, m, n2, n3; u32 h; Bits k; } tab[9][8], *T_; static u8 tabmost;
static Bits LB[27]; u32 w_looks, w_hits, w_slots, w_done;
#define ADDL(b, l) (((u32 *)&(b))[(l) >> 3] += (u32)1 << (((l) & 7) << 2))
#define ADDB(x, y) { (x).a += (y).a; (x).b += (y).b; (x).c += (y).c; (x).d += (y).d; }
/* 64 x 64 bits, the low 64 */
#define MUL64(lo, hi, cl, ch) { unsigned long long p_ = (unsigned long long)(lo) * (cl); hi = (hi) * (cl) + (lo) * (ch) + (u32)(p_ >> 32); lo = (u32)p_; }
static u32 bucket(const Bits *k) { u32 hl = k->c, hh = k->d, lo = k->a ^ hl, hi = k->b ^ hh; /* low ^= high; low ^= high rotated left by 17 */
  lo ^= hl << 17 | hh >> 15; hi ^= hh << 17 | hl >> 15; lo ^= hi >> 1; MUL64(lo, hi, 0xED558CCDu, 0xFF51AFD7u) lo ^= hi >> 1; MUL64(lo, hi, 0x1A85EC53u, 0xC4CEB9FEu) return lo ^ hi >> 1; }
#define PASSES(L_, t, h) ({ u32 h_ = (h), b_ = (u32)1 << (h_ & 31) | (u32)1 << (h_ >> 5 & 31); ((L_)->f[t][h_ >> (L_)->fs[t]] & b_) == b_; })
static const WEnt *w_get(const WTab *t, const Bits *k) { u32 i, e; const WEnt *p; w_looks++; if (!t->st) return 0; i = bucket(k) & t->mask; e = t->st[i + 1]; i = t->st[i]; for (p = t->e + i; i < e; i++, p++) if (!((p->k.a ^ k->a) | (p->k.b ^ k->b) | (p->k.c ^ k->c) | (p->k.d ^ k->d))) { w_hits++; return p; } return 0; }
/* the entry of these letters, nb blanks among them, as a word of length l */
static const WEnt *w_entry(u32 l, const Bits *k, u32 h, u8 nb) { const WLen *w = &wl[l]; if (nb < 2 && !PASSES(w, nb, h)) return 0; return w_get(&w->t[nb], k); }
static void w_subs(void) { u8 m, i, n, cnt[9]; static u32 hh[128]; static Bits kk[128]; static u8 pc[128]; Sub *s; u8 byp[7], a = 0; for (i = 11; i--; ) for (n = 0; n < nrack; n++) if (points[rtile[n]] == i) byp[a++] = n; for (i = 0; i < 9; i++) cnt[i] = 0; hh[0] = 0; pc[0] = 0;
  for (m = 1; ; m++) { u8 low = m & (m - 1); for (i = 0; !(m >> i & 1); i++) ; hh[m] = hh[low] + R27[rtile[i]]; kk[m] = kk[low]; ADDL(kk[m], rtile[i]); pc[m] = pc[low] + 1; cnt[pc[m]]++; if (m == full) break; }
  sfrom[1] = 0; for (i = 1; i < 8; i++) { sfrom[i + 1] = sfrom[i] + cnt[i]; cnt[i] = sfrom[i]; }
  for (m = 1; ; m++) { for (i = 0; i + 1 < nrack; i++) if (rtile[i] == rtile[i + 1] && (m >> i & 1) && !(m >> (i + 1) & 1)) break;
    if (i + 1 >= nrack) { u8 k = 0, t = 0; n = pc[m]; s = &sub_[cnt[n]++]; s->k = kk[m]; s->h = hh[m]; s->mask = m; s->lv = leave_value(m, n) + (n == 7 ? 400 : 0); s->nb = 0; for (i = 0; i < rk[0]; i++) s->nb += m >> i & 1; s->e = 0; s->ds[0] = 0; for (i = 0; i < nrack; i++) if (m >> byp[i] & 1) { t += desc[i]; s->ds[++k] = t; } } if (m == full) break; }
  for (i = 1; i < 8; i++) sfrom_end[i] = cnt[i];
  for (n = 2; n <= nrack; n++) { npbest[n] = -32000; npword[n] = 0; for (i = sfrom[n]; i < sfrom_end[n]; i++) { s = &sub_[i]; if ((s->e = w_entry(n, &s->k, s->h, s->nb)) != 0) { npword[n] = 1; if (s->lv > npbest[n]) npbest[n] = s->lv; } } } }
/* ---- bounds: as shadow_c, but kept apart by how many groups of tiles a play goes through and how many it lays ---- */
static void w_bound(const Span *s, u8 c, u8 e, u8 g, u32 h, const Bits *k) { s16 v, t, f; u8 i; if (e == c) return; v = s->p + dsum[s->m] + dsum[s->n2] + dsum[s->n3]; f = s->p; t = v; for (i = s->w; i > 1; i--) { t += v; f += s->p; } t += s->b; f += s->b; t <<= 3; f <<= 3; T_ = &tab[g][s->n];
  if (!T_->on) { T_->on = 1; if (g > tabmost) tabmost = g; T_->b = t; T_->fx = f; T_->c0 = T_->c1 = c; T_->len = e - c + 1; T_->h = h; T_->k = *k; T_->w = s->w; T_->m = s->m; T_->n2 = s->n2; T_->n3 = s->n3; }
  else { if (t > T_->b) T_->b = t; if (f > T_->fx) T_->fx = f; if (s->w > T_->w) T_->w = s->w; if (s->m > T_->m) T_->m = s->m; if (s->n2 > T_->n2) T_->n2 = s->n2; if (s->n3 > T_->n3) T_->n3 = s->n3; T_->c0 = c; } }
static void w_right(Span s, u8 c, u8 f, u8 g, u32 h, Bits k, const u8 *l) { const Fit *q = FIT + f; /* c: where the word starts, f: the square to look at */
  for (;;) { if (q->k == Q_TILE) { g++; do { u8 x = l[f] & 31; s.p += q->p; h += R27[x]; ADDL(k, x); q++; f++; } while (q->k == Q_TILE); } w_bound(&s, c, f - 1, g, h, &k); if (s.n == nrack || !q->k) return; grow(&s, q); q++; f++; } }
static void w_anchor(u8 a, u8 lft) { Span s; u8 c = a, g = 0, n; const Fit *f = FIT + a, *p = f; const u8 *l = L + line; u32 h = 0; Bits k; k.a = k.b = k.c = k.d = 0; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; if (!f->k) return;
  if (a && p[-1].k == Q_TILE) { while (c && p[-1].k == Q_TILE) { u8 x; c--; p--; x = l[c] & 31; s.p += p->p; h += R27[x]; ADDL(k, x); } lft = c; g = 1; }
  tabmost = 0; grow(&s, f); for (;;) { w_right(s, c, a + 1, g, h, k, l); if (c == lft || s.n == nrack) break; c--; p--; if (!p->k) break; grow(&s, p); }
  for (g = 0; g <= tabmost; g++) for (n = 1; n <= nrack; n++) if (tab[g][n].on) { s16 v = tab[g][n].b; T_ = &tab[g][n]; T_->on = 0;
    if (g) { v += keepval[nrack - n]; if (v <= thresh) continue; if (n == nrack && n > 1) { const Sub *q = &sub_[sfrom[n]]; Bits x = T_->k; ADDB(x, q->k) if (T_->len > 15 || !w_entry(T_->len, &x, T_->h + q->h, q->nb)) continue; } }
    else { if (n < 2 || !npword[n]) continue; v += npbest[n]; if (v <= thresh) continue; }
    { Slot *q = &slot_[nslot]; u32 x = (u32)(v + 32768) << 16 | (u32)nslot; int i; if (nslot == WMAX - 1) continue; i = ++nslot; q->k = T_->k; q->h = T_->h; q->b = T_->b; q->sq = line | a; q->dir = D; q->n = n; q->len = T_->len; q->c0 = T_->c0; q->c1 = T_->c1; q->fx = T_->fx; q->w = T_->w; q->m = T_->m; q->n2 = T_->n2; q->n3 = T_->n3;
      while (i > 1 && heap_[i / 2] < x) { heap_[i] = heap_[i / 2]; i /= 2; } heap_[i] = x; } } }
/* ---- the words of a slot ---- */
static u16 cols[27]; static u8 colsdone; static const Slot *W; static u32 wopen;       /* cols: the columns where a letter may be; wopen: the letters that some empty square takes */
static void w_cols(void) { u8 c, l, e = W->c1 + W->len, c0 = W->c0; u16 all = 0; u32 m; const u8 *p = L + line; const u32 *q = S + line; colsdone = 1; wopen = 0; for (c = c0; c < e; c++) if (!p[c] && q[c] == ALL_LETTERS) all |= 1 << c;
  for (l = 1; l < 27; l++) cols[l] = all; if (all) wopen = ALL_LETTERS;
  for (c = c0; c < e; c++) if (!(all >> c & 1)) { if (p[c]) cols[p[c] & 31] |= 1 << c; else { m = q[c]; wopen |= m; for (l = 1, m >>= 1; m; l++, m >>= 1) if (m & 1) cols[l] |= 1 << c; } } }
/* the word w from column c, the tiles of s, blanks where bl has its bits */
static void w_score(const u8 *w, u8 c, const Sub *s, u32 bl) { u8 i, n = W->len, v, b, wm = 1; s16 ms = 0, cs = 0, x, e; const u8 *p = L + line + c, *y = X + line + c, *o = bon + (line | c); static Play q;
  for (i = 0; i < n; i++) { if (p[i]) { if (!(p[i] & BLANK)) ms += points[p[i]]; continue; } b = o[i]; v = bl >> i & 1 ? 0 : points[w[i]]; if (b == 1) v += v; else if (b == 2) v += v + v; ms += v; x = y[i]; if (b >= 3) wm = b == 3 ? wm + wm : wm + wm + wm; if (x != NOCROSS) { x += v; cs += b < 3 ? x : b == 3 ? x + x : x + x + x; } }
  plays_seen++; e = (s16)((ms * wm + cs) << 3) + s->lv; if (onboard) { if (e <= thresh) return; } else { e += opening(w, c, n); if (e <= thresh) return; }
  q.eq = e; q.score = ms * wm + cs + (W->n == 7 ? 50 : 0); q.sq = D ? SWAP((u8)(line | c)) : (u8)(line | c); q.dir = D; q.len = n; q.n = W->n; for (i = 0; i < 16; i++) q.t[i] = i < n && !p[i] ? w[i] | (bl >> i & 1 ? BLANK : 0) : 0; place(&q); }
static void w_try(const u8 *w, const Sub *s, u8 b1, u8 b2) { u32 m = ((u32)2 << W->c1) - ((u32)1 << W->c0); u8 i, c, j, n = W->len; for (i = 0; i < n; i++) if (!(m &= (u32)cols[w[i]] >> i)) return;
  for (c = W->c0; c <= W->c1; c++) if (m >> c & 1) { if (D && W->n == 1 && X[line | A] != NOCROSS) continue; if (!b1) { w_score(w, c, s, 0); continue; }
    for (i = 0; i < n; i++) if (w[i] == b1 && !L[line | (u8)(c + i)]) { if (!b2) w_score(w, c, s, (u32)1 << i); else for (j = b1 == b2 ? i + 1 : 0; j < n; j++) if (j != i && w[j] == b2 && !L[line | (u8)(c + j)]) w_score(w, c, s, (u32)1 << i | (u32)1 << j); } } }
/* every word of an entry: up to 16 bytes of them in it, or elsewhere */
static void w_words(const WEnt *e, const Sub *s, u8 b1, u8 b2) { const u8 *p = (const u8 *)e->v; u8 l = W->len; u32 n; if (!colsdone) w_cols(); if (*p) { for (n = 16; n >= l && *p; n -= l, p += l) w_try(p, s, b1, b2); } else { p = wl[l].words + e->v[2]; for (n = e->v[3]; n; n--, p += l) w_try(p, s, b1, b2); } }
/* m: what a blank can be with the letters k: each is sure to be there */
static void w_blank(u32 m, const Bits *k, const Sub *s, u8 b1) { u8 l; const WTab *t = &wl[W->len].t[0]; for (l = 1, m >>= 1; m; l++, m >>= 1) if (m & 1) { Bits x = *k; const WEnt *e; ADDL(x, l); if ((e = w_get(t, &x)) != 0) { if (b1) w_words(e, s, b1, l); else w_words(e, s, l, 0); } } }
static void w_slot(const Slot *q) { u8 i, n = q->n; W = q; setline(q->dir, q->sq & 0xF0); A = q->sq & 15; colsdone = 0;
  for (i = sfrom[n]; i < sfrom_end[n]; i++) { const Sub *s = &sub_[i]; const WEnt *e; Bits x; u32 h; if (s->lv + q->b <= thresh || s->lv + q->fx + (s16)(q->w * (s->ds[q->m] + s->ds[q->n2] + s->ds[q->n3]) << 3) <= thresh) continue;
    if (n == q->len) { if (!(e = s->e)) continue; x = s->k; } else { h = s->h + q->h; if (s->nb < 2 && !PASSES(&wl[q->len], s->nb, h)) continue; x = s->k; ADDB(x, q->k) if (!(e = w_get(&wl[q->len].t[s->nb], &x))) continue; }
    if (!s->nb) { w_words(e, s, 0, 0); continue; } if (!colsdone) w_cols(); x.a &= ~15u;
    if (s->nb == 1) w_blank(e->v[2] & wopen, &x, s, 0);
    else { u32 m = e->v[2] & wopen; u8 k; for (k = 1, m >>= 1; m; k++, m >>= 1) if (m & 1) { Bits y = x; const WEnt *f; y.a |= 1; ADDL(y, k); if ((f = w_get(&wl[q->len].t[1], &y)) != 0) { y.a &= ~15u; w_blank(f->v[2] & wopen & ~(((u32)1 << k) - 1), &y, s, k); } } } } }
static void w_search(void) { u8 d, r, c, i, lft; s16 v; nslot = 0;
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  w_subs();
  if (!onboard) { setline(0, 0x70); fitline(); w_anchor(7, 0); }
  else for (d = 0; d < 2; d++) { TICK; for (r = 0; r < 15; r++) { setline(d, r << 4); lft = 0; for (c = 0; c < 15; c++) { i = line | c; if (L[i]) continue; if (X[i] != NOCROSS || L[(u8)(i + 1)] || L[(u8)(i - 1)]) { if (!fitted) fitline(); w_anchor(c, lft); lft = c + 1; } } } }
  w_slots += nslot;
  while (nslot) { u32 x = heap_[1], y; int k = 1, j; if ((s16)((s32)(x >> 16) - 32768) <= thresh) break; if (simcut) return; w_done++; w_slot(&slot_[x & 0xFFFF]); y = heap_[nslot--]; while ((j = 2 * k) <= nslot) { if (j < nslot && heap_[j + 1] > heap_[j]) j++; if (heap_[j] <= y) break; heap_[k] = heap_[j]; k = j; } heap_[k] = y; } }
void generate_w(void) { u8 i; ntop = 0; thresh = -32000; plays_seen = 0; steps = 0; if (inbag >= 7) exchanges(); if (nrack) w_search();
  if (!ntop) { for (i = 0; i < 16; i++) top[0].t[i] = 0; top[0].eq = -32000; top[0].score = 0; top[0].dir = PASS; top[0].len = top[0].n = 0; top[0].sq = 0; ntop = 1; } }
