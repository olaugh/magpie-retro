/* The search of search86.h for the 8088, its inner parts in gen86.asm: the same plays in the same order. What a line looks like is worked out once a turn. */
#define LEVELS 7
typedef struct { u16 node, set, from; u8 mask, t; } Pre;  /* gen86.asm says what is what; set: the letters that may follow, by their kinds (LETKIND in words86.h) */
extern u16 preseg;
typedef struct { u8 k[18], xm[16], tl[16], st[16], p8[16], sw[16], xb[16], pb[16], fl[18], xl[16], xh[16], pq[16]; } Line;    /* gen86.asm says what is what, and has these places too */
static Line lines[2][15];
u8 tmask[256], letm, blkm, bits7[128]; static u8 ptsroom[1024]; u8 pts8[27], fitl[8][4], fitn; static u16 fkind[8]; u32 bit8[32][2], rmk; s16 fin86[128], openb[8][9], desc8[16]; extern s16 endb[18]; u8 lim, opens; static u8 conn, first; u8 *fitp;
u16 lwant, want, pin, pend, pout, tj, lp, limp, connp, firstp, joinp; u8 fullup, fullx; static u16 lev[10]; static u8 levels;
void __cdecl __far on86(u16 c, u16 a, u16 r2, u16 left); u16 __cdecl __far ends86(u16 c, u16 all); u16 __cdecl __far mkline86(Line *p, const u8 *l, const u8 *x, const u32 *s, const u8 *b); void __cdecl __far level86(void); void __cdecl __far tests86(void);
#ifdef PHASES
extern u32 ph[6]; u32 phnow(void);
#define P0(i) (ph[i] -= phnow())
#define P1(i) (ph[i] += phnow())
#else
#define P0(i)
#define P1(i)
#endif
#define PLACES() (limp = lim == 255 ? 0 : lp + lim, connp = lp + conn, firstp = lp + first)
static void limit(void) { u8 l = lim; if (!opens) { while (l != 255 && endb[l] <= thresh) l--; lim = l; limp = l == 255 ? 0 : lp + l; } }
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
/* gen86.asm calls it for a word worth more than thresh; on the first play, for any */
void __cdecl __far word86(u16 c, u16 left) { u8 i, t; const u8 *p = ((const Line *)lp)->st; used = full & ~(u8)left; laid = bits7[used]; for (i = first; i <= (u8)c; i++) { t = p[i]; if (t) t = t & 1 ? t >> 3 | BLANK : t >> 3; strip[i] = t; }
  if (opens) { anywhere((u8)c); first = 0; PLACES(); } else score86((u8)c); }
static u8 tileof(u8 i) { u8 t = rtile[i]; return !t && sub[0] != 255 ? sub[i] : t; }
/* what the rack is for the assembly */
static void turn86(void) { u8 i, j, l, t, m, *f; static u8 done; Line *p; if (!done) { done = 1; for (i = 1; i < 128; i++) bits7[i] = bits7[i >> 1] + (i & 1);
    for (p = lines[0]; p != lines[0] + 30; p++) { p->k[15] = p->k[16] = 3; p->fl[15] = 128; t = (u8)(p - lines[0]); if (t > 14) t -= 15; for (i = 0; i < 15; i++) { p->k[i] = 9; m = bon[(u8)(t << 4 | i)]; p->pq[i] = (u8)(((u16)ptsroom + 255) >> 8) + (m == 1 ? 1 : m == 2 ? 2 : 0); } } }
  f = (u8 *)(((u16)ptsroom + 255) & 0xFF00u); for (l = 1; l < 27; l++) { f += 8; pts8[l] = t = points[l] << 3; if (SUBBED(l)) t = 0; *f = t; f[256] = t + t; f[512] = t + t + t; }
  rmk = rmask; memset(tmask, 0, sizeof tmask); for (i = 7; ; i += 8) { tmask[i] = tmask[i - 1] = tmask[i - 2] = tmask[i - 3] = 0x80; if (i == 255) break; }
  fullx = full | 0x80; letm = blkm = 0; for (i = 0; i < nrack; i++) if (!tileof(i)) blkm |= (u8)(1 << i); else letm |= (u8)(1 << i);
  if (blkm) for (l = 1; l < 27; l++) if (rmask & bit[l]) for (f = tmask + (l << 3), j = 8; j; j--) *f++ |= blkm;
  for (i = 0; i < nrack; i++) if ((t = tileof(i)) != 0) { m = (u8)(1 << i); for (f = tmask + (t << 3), j = 8; j; j--) *f++ |= m; }
  /* the tiles, best first: for the squares crossed, and for the open ones */
  for (i = 0; i < nrack; i++) desc8[i] = desc[i] << 3; for (; i < 16; i++) desc8[i] = 0;
  fitn = 0; for (i = 11; i--; ) for (j = 0; j < nrack; j++) if ((t = tileof(j)) != 0 && (SUBBED(t) ? 0 : points[t]) == i) { fkind[fitn] = LETKIND(t); f = fitl[fitn++]; f[0] = t >> 3; f[1] = (u8)(1 << (t & 7)); f[2] = (u8)(1 << j); f[3] = i; }
  if (!fitn) { fitn = 1; fitl[0][0] = fitl[0][1] = fitl[0][2] = fitl[0][3] = 0; }
  { s16 pv[8], v, *q = fin86; if (inbag) { for (i = 0; i <= nrack; i++) pv[i] = peg_value(i); for (i = 0; ; i++) { *q++ = lval[i] + pv[bits7[i]]; if (i == full) break; } }
    else { v = 0; for (i = 0; i < nrack; i++) v += points[rtile[i]]; fin86[0] = -(v << 4) - 80; for (i = 1; i && i <= full; i++) { for (j = 0; !(i >> j & 1); j++) ; fin86[i] = fin86[i & (u8)(i - 1)] + (points[rtile[j]] << 4); } fin86[full] = out_bonus; }
    if (nrack == 7) fin86[127] += 400; } }
static u16 kinds(u32 s) { u8 i, *f; u16 w = 0; if (blkm) { for (i = 1; i < 27; i++, s >>= 1) if ((u8)s & 2) w |= LETKIND(i); } else for (f = fitl[0], i = fitn; i; i--, f += 4) if (((u8 *)&s)[f[0]] & f[1]) w |= fkind[fitn - i]; return w; }
static void setcur(void) { lp = (u16)&lines[D][line >> 4]; fitp = (u8 *)(S + line); }
static u8 mkline(u8 d, u8 r) { setline(d, r << 4); return (u8)mkline86(&lines[d][r], L + line, X + line, S + line, bon + line); }
#ifdef CHECKB    /* the assembly's bounds against the C ones */
#include <stdio.h>
static u16 ends_c(u8 c) { static s16 eb[17]; u8 li = 255; Span s; const Fit *f; u8 e, any = 0, r; s16 v; fitline(); f = FIT + c; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; for (e = 0; e < 16; e++) eb[e] = -32000;
  for (e = c; ; e++, f++) { if (f->k == Q_TILE) { s.p += f->p; any = 1; } else { if (!f->k || s.n == nrack) break; if (f->k == Q_CROSS) any = 1; grow(&s, f); } if (any && s.n && f[1].k != Q_TILE) { bestb = -32000; bound(&s); eb[e] = bestb; li = e; } }
  if (li != 255) { v = -32000; for (e = li + 1; e-- > c; ) { if (eb[e] > v) v = eb[e]; eb[e] = v; } } r = (u8)(ends86)(c, 1); if (li != lim || (li != 255 && !r)) printf("line %02x dir %d start %d: lim %d, C %d\n", line, D, c, lim, li); else if (li != 255) for (e = c; e <= li; e++) if (eb[e] != endb[e]) { printf("line %02x dir %d start %d end %d nrack %d: %d, C %d\n", line, D, c, e, nrack, endb[e], eb[e]); break; } return r; }
#define ends86(c, all) ends_c(c)
#endif
static void open86(void) { u8 k, n; mkline(0, 7); setcur(); fitline();
  for (k = 0; k < 8; k++) { static Span s; const Fit *f = FIT + k; s.p = s.b = 0; s.w = 1; s.n = s.m = s.n2 = s.n3 = 0; for (n = 0; n < 9; n++) openb[k][n] = -32000; for (n = 1; n <= nrack; n++, f++) { grow(&s, f); if (k + n > 7) { bestb = -32000; bound(&s); openb[k][n] = bestb; } } for (n = 7; n--; ) if (openb[k][n + 1] > openb[k][n] && k + n > 7) openb[k][n] = openb[k][n + 1]; }
  lim = nrack - 1; opens = 1; used = laid = 0; conn = 0; first = 0; PLACES(); for (n = 0; n < 16; n++) endb[n] = 32000; on86(0, 1, 0, full); opens = 0; }
static void start1(u8 d, u8 i) { u8 c, k, j; setline(d, i & 0xF0); setcur(); first = c = i & 15; ends86(c, 1); limit(); if (lim == 255) return;
  for (k = 0; !((Line *)lp)->k[c]; c++) k++;
  conn = c; PLACES(); if (levels < k && !fullup) { P0(1); do { pin = lev[levels]; pend = pout = lev[levels + 1]; lwant = kinds(rmask); level86(); if (fullup) break; levels++; lev[levels + 1] = pout; } while (levels < k); P1(1); } j = k < levels ? k : levels;
  want = j < k ? 0xFFFF : L[line | c] ? LETKIND(L[line | c] & 31) : kinds(S[line | c] & rmask); tj = j; joinp = firstp + j; pin = lev[j]; pend = lev[j + 1]; P0(3); tests86(); P1(3); }
#define STATIC
#define start86(d, i) start1(d, i)
#include "starts86.h"
#undef start86
u16 stn; void __cdecl __far start86(u16 di) { start1((u8)(di >> 8), (u8)di); }       /* for bounds86, when the lists are full */
void __cdecl __far bounds86(const Line *p, u16 di);
/* called now and then once time is up, by an interrupt if need be: as soon as there is a play the search ends with the best so far */
void halt86(void) { if (ntop) { simcut = 1; thresh = 32767; lim = 255; limp = 0; } }
static void search(void) { u8 d, r, c, i, n; s16 v; Pre __far *p = MK_FP(preseg, 0);
  P0(0); lev[0] = 0; lev[1] = pout = sizeof(Pre); levels = fullup = 0; p->node = 1; p->mask = p->t = 0; p->from = 0; p->set = 0xFFFF; /* every field: the memory is as DOS left it */ turn86();
  for (i = 0; i <= nrack; i++) { if (inbag) v = bestleave[i] + peg_value(nrack - i); else if (!i) v = out_bonus; else { v = dsum[nrack] - dsum[nrack - i]; v = -(v << 4) - 80; } keepval[i] = v; } if (nrack == 7) keepval[0] += 400;
  if (!onboard) { open86(); P1(0); return; }
  starts_clear(); stn = 0;
  for (d = 0; d < 2; d++) for (r = 0; r < 15; r++) if (mkline(d, r)) {
#ifdef CHECKB
      setcur(); for (c = 0; c < 15; c++) if (!c || ((Line *)lp)->k[c - 1] != 2) ends86(c, 1);
#endif
      bounds86(&lines[d][r], (u16)d << 8 | line); }
  P1(0); starts_run(); }
