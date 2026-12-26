/* The search for the Z80, its inner parts in searchz.s: magpie-dos/pc5150/src/fast86.h with a page of 256 bytes for a line, in cartridge RAM. What a line looks like is worked out once a turn */
#define LEVELS 7
#define PAGE(d, r) ((u8 *)((u16)((d ? 0x8F : 0x80) + (r)) << 8))
enum { F_K = 0, F_XM = 0x10, F_TL = 0x20, F_ST = 0x30, F_P8 = 0x40, F_SW = 0x50, F_XB = 0x60, F_PB = 0x70, F_PQ = 0x80, F_FL = 0x90, F_XL = 0xA0, F_XH = 0xB0 };
u8 __at(0xC100) tmask[256]; u8 __at(0xC200) ptpage[3][256]; u8 __at(0xC500) finp[256]; s16 __at(0xC040) endb[18];
u8 letm, blkm, bits7[128]; static u16 fkind[8]; u8 fitl[8][4], fitn, desc8[16]; u32 rmk; const u8 *letp, *cscp, *bonp; s16 openb[8][9]; u8 lim, limn, opens, conn, first, lpage, joinq, tj, fullx, fullup, wsq, wleft; const u8 *fitp;
u16 lwant, want, pin, pend, pout, prelim; static u16 lev[10]; static u8 levels; static u8 *lp;
#ifdef COUNTS
u16 cstarts, cpre;
#endif
void onz(void); void testsz(void); void levelz(void); u8 mklinez(void); void endsz(u8 c);
static void limit(void) { u8 l = lim; if (!opens) { while (l != 255 && endb[l] <= thresh) l--; lim = l; } limn = l == 255 ? 0 : l; }
static void score86(u8 e) { static Play q; u8 c, t, b, x, v, wm = 1, i; s16 ms = 0, cs = 0, sc, eq;
  if (e < conn || endb[e] <= thresh) return; plays_seen++;
  if (laid == 1 && D) for (c = first; c <= e; c++) if (strip[c] && X[line | c] != NOCROSS) return;
  for (c = first; c <= e; c++) { t = strip[c]; if (!t) { t = L[line | c]; if (!(t & BLANK)) ms += points[t]; continue; }
    b = bon[line | c]; v = 0; if (!(t & BLANK) && !SUBBED(t)) { v = points[t]; if (b == 1) v += v; else if (b == 2) v = v + v + v; } ms += v; if (b == 3) wm += wm; else if (b == 4) wm = wm + wm + wm;
    x = X[line | c]; if (x != NOCROSS) { x += v; cs += x; if (b >= 3) { cs += x; if (b == 4) cs += x; } } }
  sc = cs; for (i = wm; i; i--) sc += ms; if (laid == 7) sc += 50;
  eq = (s16)(sc << 3) + leave_value(used, laid); if (onboard && eq <= thresh) return; i = e - first + 1; if (!onboard) { eq += opening(strip + first, first, i); if (eq <= thresh) return; }
  q.eq = eq; q.score = sc; q.sq = D ? SWAP((u8)(line | first)) : (u8)(line | first); q.dir = D; q.len = i; q.n = laid; for (c = 0; c < i; c++) q.t[c] = strip[first + c]; for (; c < 16; c++) q.t[c] = 0; place(&q); limit(); }
static void anywhere(u8 e) { static u8 w[8]; u8 i, k, n = e + 1; for (i = 0; i < n; i++) w[i] = strip[i]; for (k = n > 7 ? 0 : 8 - n; k < 8; k++) if (openb[k][n] > thresh) { first = k; for (i = 0; i < n; i++) strip[k + i] = w[i]; endb[k + e] = 32000; conn = 7; score86(k + e); }
  conn = 0; for (i = 0; i < n; i++) strip[i] = w[i]; for (;; lim--) { for (k = 0; k < 8; k++) if (openb[k][lim + 1] > thresh) return; if (!lim) { lim = 255; return; } } }
/* searchz.s calls it for a word worth more than thresh; on the first play, for any */
void word86(void) { u8 i; const u8 *p = lp + F_ST; used = full & ~wleft; laid = bits7[used]; for (i = first; i <= wsq; i++) strip[i] = p[i];
  if (opens) { anywhere(wsq); first = 0; limn = lim == 255 ? 0 : lim; } else score86(wsq); }
static u8 tileof(u8 i) { u8 t = rtile[i]; return !t && sub[0] != 255 ? sub[i] : t; }
/* what the rack is for the assembly */
static void turn86(void) { u8 i, j, l, t, m; u8 *f; static u8 done; rmk = rmask;
  if (!done) { done = 1; for (i = 1; i < 128; i++) bits7[i] = bits7[i >> 1] + (i & 1); memset(ptpage, 0, sizeof ptpage); for (i = 0; i < 30; i++) memset((u8 *)0x8000 + ((u16)i << 8), 9, 15); }
  for (l = 1; l < 27; l++) { t = points[l] << 3; if (SUBBED(l)) t = 0; ptpage[0][l] = t; ptpage[1][l] = t + t; ptpage[2][l] = t + t + t; }
  fullx = full | 0x80; letm = blkm = 0; for (i = 0; i < nrack; i++) if (!tileof(i)) blkm |= (u8)(1 << i); else letm |= (u8)(1 << i);
  for (l = 0, f = tmask; l < 32; l++, f++) { m = l && l < 27 && (rmask & bit[l]) ? blkm : 0; for (i = 0; i < nrack; i++) if (l && tileof(i) == l) m |= (u8)(1 << i); f[0] = f[32] = f[128] = f[160] = m; f[64] = f[96] = f[192] = f[224] = m | 0x80; }
  for (i = 0; i < nrack; i++) desc8[i] = desc[i] << 3; for (; i < 16; i++) desc8[i] = 0;
  fitn = 0; for (i = 11; i--; ) for (j = 0; j < nrack; j++) if ((t = tileof(j)) != 0 && (SUBBED(t) ? 0 : points[t]) == i) { fkind[fitn] = LETKIND(t); f = fitl[fitn++]; f[0] = t >> 3; f[1] = (u8)(1 << (t & 7)); f[2] = (u8)(1 << j); f[3] = i; }
  { s16 pv[8], v; static s16 fin[128]; if (inbag) { for (i = 0; i <= nrack; i++) pv[i] = peg_value(i); for (i = 0; ; i++) { fin[i] = lval[i] + pv[bits7[i]]; if (i == full) break; } }
    else { v = 0; for (i = 0; i < nrack; i++) v += points[rtile[i]]; fin[0] = -(v << 4) - 80; for (i = 1; i && i <= full; i++) { for (j = 0; !(i >> j & 1); j++) ; fin[i] = fin[i & (u8)(i - 1)] + (points[rtile[j]] << 4); } fin[full] = out_bonus; }
    if (nrack == 7) fin[127] += 400; for (i = 0; ; i++) { finp[full ^ i] = (u8)fin[i]; finp[0x80 | (full ^ i)] = (u8)((u16)fin[i] >> 8); if (i == full) break; } } }
static u16 kinds(u32 s) { u8 i, *f; u16 w = 0; if (blkm) { for (i = 1; i < 27; i++) if (s & bit[i]) w |= LETKIND(i); } else for (f = fitl[0], i = 0; i < fitn; i++, f += 4) if (((u8 *)&s)[f[0]] & f[1]) w |= fkind[i]; return w; }
static void setcur(void) { lp = PAGE(D, line >> 4); lpage = (u8)((u16)lp >> 8); fitp = (u8 *)(S + line); }
/* a line as the board and the rack are now; 0 when nothing is on it or crosses it (linesz.s) */
static u8 mkline(u8 d, u8 r) { setline(d, r << 4); setcur(); letp = L + line; cscp = X + line; bonp = bon + line; return mklinez(); }
#define ends(c) endsz(c)
static void open86(void) { u8 k, n; mkline(0, 7); fitline();
  for (k = 0; k < 8; k++) { static Span s; const Fit *f = FIT + k; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; for (n = 0; n < 9; n++) openb[k][n] = -32000; for (n = 1; n <= nrack; n++, f++) { grow(&s, f); if (k + n > 7) { bestb = -32000; bound(&s); openb[k][n] = bestb; } } for (n = 7; n--; ) if (openb[k][n + 1] > openb[k][n] && k + n > 7) openb[k][n] = openb[k][n + 1]; }
  lim = limn = nrack - 1; opens = 1; used = laid = 0; conn = 0; first = 0; for (n = 0; n < 16; n++) endb[n] = 32000; onz(); opens = 0; }
static void start86(u8 d, u8 i) { u8 c, k, j; setline(d, i & 0xF0); setcur(); first = c = i & 15; ends(c); limit(); if (lim == 255) return;
#ifdef COUNTS
  cstarts++;
#endif
  for (k = 0; !lp[c]; c++) k++;
  conn = c; if (levels < k && !fullup) { do { pin = lev[levels]; pend = pout = lev[levels + 1]; lwant = kinds(rmask); levelz(); if (fullup) break; levels++; lev[levels + 1] = pout; } while (levels < k); } j = k < levels ? k : levels;
#ifdef COUNTS
  cpre = (pout - 0x8000) >> 3;
#endif
  want = j < k ? 0xFFFF : L[line | c] ? LETKIND(L[line | c] & 31) : kinds(S[line | c] & rmask); tj = j; joinq = first + j; pin = lev[j]; pend = lev[j + 1]; testsz(); }
#include "starts86.h"
static void search(void) { u8 d, r, c, i; s16 v; 
  RAMCTL = 12; *(u16 *)0x8000 = 0xFFFF; *(u16 *)0x8002 = 0x4001; *(u8 *)0x8004 = LBANK; *(u8 *)0x8005 = *(u8 *)0x8006 = *(u8 *)0x8007 = 0; RAMCTL = 8;
  lev[0] = 0x8000; lev[1] = pout = 0x8008; prelim = PRELIM; levels = fullup = 0; turn86();
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  if (!onboard) { open86(); return; }
  memset(sthead, 255, 256); stn = 0;
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) if (mkline(d, r)) { for (c = 0; c < 15; c++) if (!c || lp[c - 1] != 2) if (ends(c), lim != 255 && endb[c] > thresh) { start_put(d, line | c, endb[c]); } }
  PHASE; starts_run(); }
