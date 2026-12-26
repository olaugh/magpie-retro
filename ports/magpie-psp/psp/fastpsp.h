/* The word graph's search for the PSP: engine.c's lay, tiles, left and right with 32-bit registers, everything they read in one struct that a register points to, and lists passed over by their mask of
   letters. It visits the plays in the same order as engine.c's, so of plays worth the same it keeps the same one. Part of engine.c (FASTGEN). prepare() there fills fin[]: what is left is worth,
   by the tiles used, with the bingo in it. Compiled on the Mac as well, for the tests */
typedef struct { u32 set[17]; int xs[17], lm[17], wm[17]; u8 let[17], pad[3]; const u32 *g; int laid, used, most, a, left, thr; u32 aset, rm; int n[27], base[27], pt[32]; s16 fin[128]; } Fast;
static Fast fz;
static void fast_prepare(void) { int i; Fast *z = &fz; prepare(); for (i = 0; i <= full; i++) z->fin[i] = fin[i]; z->g = GDG; z->most = nrack; z->rm = rmask; for (i = 0; i < 27; i++) { z->n[i] = rk[i]; z->base[i] = lbase[i]; z->pt[i] = SUBBED(i) ? 0 : points[i]; } }
#define PREPARE fast_prepare()
static __attribute__((noinline)) void fast_note(Fast *z, int a, int b, int ms, int cs, int wm) { used = z->used; laid = z->laid; plays_seen--; record((u8)a, (u8)b, (s16)ms, (s16)cs, (u8)wm); z->thr = thresh; }
/* most plays are not good enough: seen here, before anything is written down */
static inline void fast_record(Fast *z, int a, int b, int ms, int cs, int wm) { int sc; plays_seen++; sc = ms * wm + cs; if (onboard && (sc << 3) + z->fin[z->used] <= z->thr) return; fast_note(z, a, b, ms, cs, wm); }
static void fast_right(Fast *z, int c, const u32 *l, int from, int ms, int cs, int wm);
static void fast_tiles(Fast *z, int c, const u32 *l, int from, int ms, int cs, int wm, u32 set);
static inline void fast_lay(Fast *z, int c, u32 n, int from, int ms, int cs, int wm) { u32 k = KID(n); const u32 *l; z->laid++;      /* ms, cs, wm have the tile in them */
  if (from == LEFTWARD) { int a = z->a + 1; if ((n & 0x2000) && !z->let[a]) fast_record(z, c, a - 1, ms, cs, wm);
    if (k && (z->laid < z->most || z->let[a])) { l = z->g + k; if (c != z->left && z->laid < z->most) { u32 s = z->set[c - 1] & *l; if (s) fast_tiles(z, c - 1, l, LEFTWARD, ms, cs, wm, s); } if ((z->let[a] || z->set[a]) && (*l & 1) && (k = KID(l[1])) != 0) fast_right(z, a, z->g + k, c, ms, cs, wm); } }
  else { c++; if ((n & 0x2000) && !z->let[c]) fast_record(z, from, c - 1, ms, cs, wm); if (k && (z->let[c] || (z->laid < z->most && z->set[c]))) fast_right(z, c, z->g + k, from, ms, cs, wm); }
  z->laid--; }
/* set: letters that are in the list, fit the square and are on the rack (or are a blank's). dead: nothing can follow the tile, so only those that end a word are of use */
static void fast_tiles(Fast *z, int c, const u32 *l, int from, int ms, int cs, int wm, u32 set) { int u = z->used, xs = z->xs[c], lm = z->lm[c], w = z->wm[c], wm2 = wm * w;
  int dead = from == LEFTWARD ? z->laid + 1 == z->most && !z->let[z->a + 1] : !z->let[c + 1] && (z->laid + 1 == z->most || !z->set[c + 1]);
  do { u32 n = *++l; int t = n >> 8 & 31, v; if (!(set >> t & 1)) continue; set ^= (u32)1 << t; if (dead && !(n & 0x2000)) continue;
    if (z->n[t]) { int k = --z->n[t]; z->used = u | 1 << (z->base[t] + k); v = z->pt[t] * lm; strip[c] = t; fast_lay(z, c, n, from, ms + v, xs < 0 ? cs : cs + (xs + v) * w, wm2); z->n[t]++; }
    if (z->n[0]) { int k = --z->n[0]; z->used = u | 1 << k; strip[c] = t | BLANK; fast_lay(z, c, n, from, ms, xs < 0 ? cs : cs + xs * w, wm2); z->n[0]++; }
  } while (set); z->used = u; }
static void fast_right(Fast *z, int c, const u32 *l, int from, int ms, int cs, int wm) { int t; u32 s, n, k;
  while ((t = z->let[c]) != 0) { int q = t & 31; if (!(*l >> q & 1)) return; do n = *++l; while ((int)(n >> 8 & 31) != q); if (!(t & BLANK)) ms += points[q]; strip[c] = 0; if ((n & 0x2000) && z->laid && !z->let[c + 1]) fast_record(z, from, c, ms, cs, wm); k = KID(n); if (!k) return; l = z->g + k; c++; }
  if (z->laid < z->most && (s = z->set[c] & *l) != 0) fast_tiles(z, c, l, from, ms, cs, wm, s); }
static void fast_line(Fast *z) { int c, b; z->a = A; z->left = LEFT; z->thr = thresh; z->laid = z->used = 0; for (c = 0; c < 16; c++) { int i = line | c; b = bon[i]; z->let[c] = L[i]; z->set[c] = S[i] & rmask; z->xs[c] = X[i] == NOCROSS ? -1 : X[i]; z->lm[c] = lmul[b]; z->wm[c] = wmul[b]; } }
static void fast_from(int c, addr a, s16 ms) { Fast *z = &fz; fast_line(z); fast_right(z, A, z->g + a - 1, c, ms, 0, 1); }
static void fast_left(void) { Fast *z = &fz; u32 s; const u32 *l = GDG + GDG[0]; fast_line(z); s = z->set[A] & anchorset & *l; if (s && nrack) fast_tiles(z, A, l, LEFTWARD, 0, 0, 1, s); }
#define RIGHT(a, c, ms) fast_from(c, a, ms)
#define LEFTGEN fast_left()
