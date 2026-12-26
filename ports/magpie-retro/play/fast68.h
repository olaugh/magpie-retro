/* the C side of gen68k.s: lays out the line for it and takes the plays it finds */
typedef struct { u32 set; const s16 *pts; s16 across; u16 wbonus; u8 tile, laid; s16 tpts; } Sq;        /* 16 bytes, known to gen68k.s */
struct { u8 cnt[32]; u16 take[32]; s16 thresh; Sq *from, *leftsq; } GEN;                               /* likewise */
static s16 pt[3][32]; static Sq sq[17]; u32 fmask;
extern void gen_left(addr a, Sq *s, s32 pts), gen_right(addr a, Sq *s, s32 pts); Sq *gen_after; 
static void prepare68(void) { u8 i; prepare(); for (i = 0; i < 27; i++) { GEN.cnt[i] = rk[i]; GEN.take[i] = 2 << lbase[i]; { u8 v = SUBBED(i) ? 0 : points[i]; pt[0][i] = v << 3; pt[1][i] = v << 4; } pt[2][i] = pt[0][i] + pt[1][i]; } fmask = 0; for (i = 0; i < 27; i++) if (rk[i]) fmask |= bit[i]; }
static void layout(void) { u8 i, k, b; Sq *s = sq; for (i = 0; i < 16; i++, s++) { k = line | i; b = bon[k]; s->set = S[k] & allowed; s->pts = pt[b == 1 ? 1 : b == 2 ? 2 : 0]; s->wbonus = b >= 3 ? b - 2 : 0; s->across = X[k] == NOCROSS ? -1 : (s16)X[k] << 3; s->laid = 0; s->tile = L[k]; s->tpts = L[k] & BLANK ? 0 : points[L[k]] << 3; } sq[16].tile = 0; sq[16].set = 0; GEN.thresh = thresh; gen_after = &sq[A + 1]; }
void record68(Sq *a, Sq *b, const s16 *lv, s32 eq) { static Play q; s16 e = (s16)eq; u8 used = (u8)(lv - fin), n, i, k = 0; Sq *s;
  plays_seen++; n = (u8)(b - a) + 1; for (s = a, i = 0; i < n; i++, s++) if (!s->tile) { k++; q.t[i] = s->laid; } else q.t[i] = 0;
  if (k == 1 && D && X[line | A] != NOCROSS) return; for (i = n; i < 16; i++) q.t[i] = 0; i = (u8)(a - sq); q.score = (e - fin[used]) >> 3; if (k == 7) q.score += 50; if (!onboard) { e += opening(q.t, i, n); if (e <= thresh) return; }
  q.eq = e; q.sq = D ? SWAP((u8)(line | i)) : (u8)(line | i); q.dir = D; q.len = n; q.n = k; place(&q); GEN.thresh = thresh; }
extern s16 shadow68(u32 a, u32 lft);     /* shadow_c */
#define SHADOW(a, l) shadow68(a, l)
#define SHADOWPREP
#define PREPARE prepare68()
#define RIGHT(a, c, ms) { layout(); GEN.from = &sq[c]; gen_right(a, &sq[A], (s32)(ms) << 3); }
#define LEFTGEN { layout(); sq[A].set &= anchorset; GEN.leftsq = &sq[LEFT]; gen_left(ROOT, &sq[A], 0); }
