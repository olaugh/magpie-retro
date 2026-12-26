/* the C side of hw.s's search */
typedef struct { u16 cnt, ub, pt[3], mlo, mhi, may; } Letter;
#define LETP(l) ((volatile Letter *)(0x200 + ((u16)(l) << 8)))
#define ST ((volatile u16 *)0x200)      /* page 0 by words: the state, the line */
#define FINP ((volatile s16 *)0x1D00)
void letters_init(void) { u8 i, p; for (i = 0; i < 27; i++) { volatile Letter *l = LETP(i); p = points[i]; l->pt[0] = p << 3; l->pt[1] = p << 4; l->pt[2] = (p << 3) + (p << 4); l->mlo = i < 16 ? (u16)1 << i : 0; l->mhi = i >= 16 ? (u16)1 << (i - 16) : 0; } }
static void prepare_sn(void) { u8 i; prepare(); for (i = 0; i < 27; i++) { LETP(i)->cnt = rk[i]; LETP(i)->ub = (u16)2 << lbase[i]; { u8 p = SUBBED(i) ? 0 : points[i]; LETP(i)->pt[0] = p << 3; LETP(i)->pt[1] = p << 4; LETP(i)->pt[2] = (p << 3) + (p << 4); if (i) LETP(i)->may = (allowed & bit[i]) != 0; } } LETP(0)->pt[0] = allowed != ALL_LETTERS; for (i = 0; ; i++) { FINP[i] = fin[i]; if (i == full) break; } }
static void layout(u8 left) { u8 i, k, b, x; volatile u16 *s = ST + 16; u32 z; for (i = 0; i < 16; i++, s++) { k = line | i; b = bon[k]; x = L[k]; s[0] = x; if (i == 15) { s[0] = 0; break; } s[96] = 0; if (x) { s[64] = x & BLANK ? 0 : points[x] << 3; continue; }
    z = S[k]; if (left && i == A) z &= anchorset; s[16] = b == 1 ? 6 : b == 2 ? 8 : 4; s[32] = (u16)z; s[48] = (u16)(z >> 16); x = X[k]; s[64] = x == NOCROSS ? 0xFFFF : (u16)x << 3; s[80] = b >= 3 ? b - 2 : 0; }
  ST[7] = 0; ST[8] = 0; ST[9] = 1; ST[10] = 0x1D00 - 0x200; ST[11] = A << 1; ST[12] = LEFT << 1; ST[13] = A << 1; ST[15] = thresh; ST[47] = nrack; }
__attribute__((reentrant, used, noinline)) void record_sn(void) { Play q; s16 e = ST[95]; u8 a = ST[14] >> 1, u = (u8)((ST[10] - (0x1D00 - 0x200)) >> 1), n, i, k = 0; volatile u16 *s = ST + 16 + a; plays_seen++; n = (u8)(ST[127] >> 1) - a + 1;
  for (i = 0; i < n; i++, s++) if (!s[0]) { k++; q.t[i] = (u8)s[96]; } else q.t[i] = 0; if (k == 1 && D && X[line | A] != NOCROSS) return; for (i = n; i < 16; i++) q.t[i] = 0;
  q.score = (e - fin[u]) >> 3; if (k == 7) q.score += 50; if (!onboard) { e += opening(q.t, a, n); if (e <= thresh) return; } q.eq = e; q.sq = D ? SWAP((u8)(line | a)) : (u8)(line | a); q.dir = D; q.len = n; q.n = k; place(&q); ST[15] = thresh; }
static void gen_left(addr a) { PAR->a = (u16)a; PAR->bank = (u8)(a >> 16); HWG(1); }
static void gen_right(addr a) { PAR->a = (u16)a; PAR->bank = (u8)(a >> 16); HWG(2); }
static s16 shadow_sn(u8 a, u8 l) { PAR->p3 = (u16)a << 3; PAR->p4 = (u16)l << 3; PAR->p5 = (u16)nrack << 1; HW(11); return (s16)PAR->p3; }     /* shadow_c */
#define SHADOW(a, l) shadow_sn(a, l)
#define SHADOWPREP { u8 z; for (z = 0; z < 9; z++) ((volatile u16 *)0x3A0)[z] = dsum[z]; }
#define PREPARE prepare_sn()
#define RIGHT(a, c, ms) { layout(0); ST[14] = (u16)(c) << 1; ST[7] = (ms) << 3; gen_right(a); }
#define LEFTGEN { layout(1); gen_left(ROOT); }
