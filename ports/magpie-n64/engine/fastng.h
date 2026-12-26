/* The word graph's search for the Nintendo 64: engine.c's lay, tiles, left and right (see magpie-psp/psp/fastpsp.h, of which this is a relative) on the graph of host/mkng.c: 16 bits a node, 32 if its child
   is far, 8 to 16 of them in what one miss of the data cache brings. With 4 MB a part of the graph is on the cartridge: a pointer into it holds only until the next piece is read, so a list is
   looked up again if pieces were read below it. It visits the plays in the same order as engine.c's, so of plays worth the same it keeps the same one. Part of engine.c (FASTGEN); the same on the Mac */
typedef const u16 *Gp;
typedef struct { u32 set[17]; int xs[17], lm[17], wm[17]; u8 let[17], pad[3]; int laid, used, most, a, left, thr; u32 rm; int n[27], base[27], pt[32]; s16 fin[128]; } Fast;
/* The processor's data cache is 8 KB, each address with one place in it: where the search's tables and its stack fell on the same places it ran at half its speed, and where they fell was luck. So both are in
   one piece of 8 KB that begins where the cache does (n64/link.ld): the tables first, the stack at its end */
#ifdef N64
static union { Fast f; u8 room[8192]; } fz_ __attribute__((section(".hot8k"), aligned(8192)));
#define fz fz_.f
extern void on_stack(void (*f)(void), void *top);
#define OWN_STACK(f) on_stack(f, fz_.room + 8192)
#else
static Fast fz;
#define OWN_STACK(f) f()
#endif
static void fast_prepare(void) { int i; Fast *z = &fz; prepare(); for (i = 0; i <= full; i++) z->fin[i] = fin[i]; z->most = nrack; z->rm = rmask; for (i = 0; i < 27; i++) { z->n[i] = rk[i]; z->base[i] = lbase[i]; z->pt[i] = SUBBED(i) ? 0 : points[i]; } }
#define PREPARE fast_prepare()
/* a node's child list as an address (0 none) and as a pointer */
#define NEAR(w) (!((w) & 0x8000))
static inline Gp kid(Gp p, u32 w) { if (NEAR(w)) return w & 255 ? p + (w & 255) : 0; return ng_at((w & 255) << 16 | p[1]); }
static __attribute__((noinline)) void fast_note(Fast *z, int a, int b, int ms, int cs, int wm) { used = z->used; laid = z->laid; plays_seen--; record((u8)a, (u8)b, (s16)ms, (s16)cs, (u8)wm); z->thr = thresh; }
/* most plays are not good enough: seen here, before anything is written down */
static inline void fast_record(Fast *z, int a, int b, int ms, int cs, int wm) { int sc; plays_seen++; sc = ms * wm + cs; if (onboard && (sc << 3) + z->fin[z->used] <= z->thr) return; fast_note(z, a, b, ms, cs, wm); }
static void fast_right(Fast *z, int c, Gp l, int from, int ms, int cs, int wm);
static void fast_tiles(Fast *z, int c, Gp l, int from, int ms, int cs, int wm, u32 set);
static inline __attribute__((always_inline)) void fast_lay(Fast *z, int c, Gp p, u32 n, int from, int ms, int cs, int wm) { Gp l; z->laid++;      /* ms, cs, wm have the tile in them */
  if (from == LEFTWARD) { int a = z->a + 1; if ((n & F_ACC) && !z->let[a]) fast_record(z, c, a - 1, ms, cs, wm);
    if ((n & 0x80FF) && (z->laid < z->most || z->let[a])) { u32 m; int more = c != z->left && z->laid < z->most; u32 s = more ? z->set[c - 1] : 0; int sep = z->let[a] || z->set[a]; if (s || sep) { l = kid(p, n); m = *l;
        if (s) { u32 far = ng_loads, q = ng_piece(l); fast_tiles(z, c - 1, l, LEFTWARD, ms, cs, wm, s); if (q && far != ng_loads) l = ng_at(q + ((unsigned long)l / 2 & (NG_PAGE - 1))); }
        if (sep && !(m & 0x1F00) && (l = kid(l, m)) != 0) fast_right(z, a, l, c, ms, cs, wm); } } }
  else { c++; if ((n & F_ACC) && !z->let[c]) fast_record(z, from, c - 1, ms, cs, wm); if ((n & 0x80FF) && (z->let[c] || (z->laid < z->most && z->set[c]))) fast_right(z, c, kid(p, n), from, ms, cs, wm); }
  z->laid--; }
/* set: letters that fit the square and are on the rack (or are a blank's). dead: nothing can follow the tile, so only those that end a word are of use */
static void fast_tiles(Fast *z, int c, Gp l, int from, int ms, int cs, int wm, u32 set) { int u = z->used, xs = z->xs[c], lm = z->lm[c], w = z->wm[c], wm2 = wm * w, n0 = z->n[0]; u32 pc_ = ng_piece(l), far = ng_loads;      /* the piece that the list is in: 0 if it lies in memory */
  int dead = from == LEFTWARD ? z->laid + 1 == z->most && !z->let[z->a + 1] : !z->let[c + 1] && (z->laid + 1 == z->most || !z->set[c + 1]);
#ifdef PROFILE
  prof[NG_ADDR(l)]++;
#endif
#define AGAIN if (far != ng_loads) { far = ng_loads; if (pc_) l = ng_at(pc_ + ((unsigned long)l / 2 & (NG_PAGE - 1))); }
  if (dead) { u32 n; do { n = *l; { int t = n >> 8 & 31, v; if ((set >> t & 1) && (n & F_ACC)) { int a_, b_, k; if (from == LEFTWARD) { a_ = c; b_ = z->a; } else { a_ = from; b_ = c; } z->laid++;
        if ((k = z->n[t]) != 0) { z->used = u | 1 << (z->base[t] + k - 1); v = z->pt[t] * lm; strip[c] = t; fast_record(z, a_, b_, ms + v, xs < 0 ? cs : cs + (xs + v) * w, wm2); }
        if (n0) { z->used = u | 1 << (n0 - 1); strip[c] = t | BLANK; fast_record(z, a_, b_, ms, xs < 0 ? cs : cs + xs * w, wm2); } z->laid--; }
      if (!(set >> t >> 1)) break; } l += NEAR(n) ? 1 : 2; } while (!(n & F_END)); z->used = u; return; }
  for (;;) { u32 n = *l; int t = n >> 8 & 31, v; if (set >> t & 1) { int k = z->n[t];
      if (k) { z->n[t] = --k; z->used = u | 1 << (z->base[t] + k); v = z->pt[t] * lm; strip[c] = t; fast_lay(z, c, l, n, from, ms + v, xs < 0 ? cs : cs + (xs + v) * w, wm2); z->n[t] = k + 1; AGAIN }
      if (n0) { z->n[0] = n0 - 1; z->used = u | 1 << (n0 - 1); strip[c] = t | BLANK; fast_lay(z, c, l, n, from, ms, xs < 0 ? cs : cs + xs * w, wm2); z->n[0] = n0; AGAIN } }
    if ((n & F_END) || !(set >> t >> 1)) break; l += NEAR(n) ? 1 : 2; }
  z->used = u; }
static void fast_right(Fast *z, int c, Gp l, int from, int ms, int cs, int wm) { int t; u32 s, n;
  while ((t = z->let[c]) != 0) { int q = t & 31;
#ifdef PROFILE
    prof[NG_ADDR(l)]++;
#endif
    for (;;) { n = *l; if ((int)(n >> 8 & 31) == q) break; if (n & F_END) return; l += NEAR(n) ? 1 : 2; } if (!(t & BLANK)) ms += points[q]; strip[c] = 0; if ((n & F_ACC) && z->laid && !z->let[c + 1]) fast_record(z, from, c, ms, cs, wm); if (!(n & 0x80FF)) return; l = kid(l, n); c++; }
  if (z->laid < z->most && (s = z->set[c]) != 0) fast_tiles(z, c, l, from, ms, cs, wm, s); }
static void fast_line(Fast *z) { int c, b; z->a = A; z->left = LEFT; z->thr = thresh; z->laid = z->used = 0; for (c = 0; c < 16; c++) { int i = line | c; b = bon[i]; z->let[c] = L[i]; z->set[c] = S[i] & rmask; z->xs[c] = X[i] == NOCROSS ? -1 : X[i]; z->lm[c] = lmul[b]; z->wm[c] = wmul[b]; } }
static int from_c, from_ms; static Gp from_l; static u32 from_s;
static void go_right(void) { fast_right(&fz, A, from_l, from_c, from_ms, 0, 1); } static void go_left(void) { fast_tiles(&fz, A, from_l, LEFTWARD, 0, 0, 1, from_s); }
static void fast_from(int c, addr a, s16 ms) { fast_line(&fz); from_l = ng_at(a); from_c = c; from_ms = ms; OWN_STACK(go_right); }
static void fast_left(void) { Fast *z = &fz; u32 s; fast_line(z); s = z->set[A] & anchorset; if (s && nrack) { from_l = ng_at(NG_ROOT); from_s = s; OWN_STACK(go_left); } }
#define RIGHT(a, c, ms) fast_from(c, a, ms)
#define LEFTGEN fast_left()
