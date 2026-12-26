/* between pix.c and the loops (pix68.s knows these offsets). pat: an ink's four rows of four words; row: which is first, times 8 */
#ifndef PIX_H
#define PIX_H
typedef struct { u8 *d; u32 line; const u16 *pat; u16 row, h, n, z; u32 m; } FillJob;           /* 0 4 8 12 14 16 18 20 */
typedef struct { const u8 *s; u8 *d; u32 stride, line; const u16 *pat; u16 row, sh, h; } GlyJob; /* 0 4 8 12 16 20 22 24 */
void k_mask(const FillJob *j);  /* one plane: a word in each row, where the low half of m has bits */
void k_maskl(const FillJob *j); /* one plane, words that adjoin: two */
void k_mask2(const FillJob *j); /* 2 planes in turn: a word of each, m the mask twice */
void k_mask4(const FillJob *j); /* 4 */
void k_run1(const FillJob *j);  /* n whole words of a plane whose words adjoin */
void k_run2(const FillJob *j);  /* n longs, a row's first and second in turn */
#define V_BN 0                  /* a byte a row, inside one word */
#define V_BW 1                  /* a byte, over two words */
#define V_WN 2                  /* a word, inside one */
#define V_WR 3                  /* a word over two, moved right by up to 8 */
#define V_WL 4                  /* by more */
typedef void Kern(const GlyJob *j);
extern Kern *const k_set[5], *const k_clr[5], *const k_p1[5], *const k_i2[5], *const k_p2[5], *const k_i4[5];
#ifdef __m68k__
#define MULU(a, b) ({ u32 r_ = (u16)(a); __asm__("mulu.w %1,%0" : "+d"(r_) : "dm"((u16)(b)) : "cc"); r_; })
#else
#define MULU(a, b) ((u32)(u16)(a) * (u16)(b))
#endif
#endif
