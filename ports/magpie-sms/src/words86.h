/* The word graph: magpie-68k's (tools/mkdawgz.cpp), each of its planes in banks of its own: letters, children's low bytes, their high bytes. Read in searchz.s */
#define DROOT 1UL
extern const u8 *fp; extern u8 fa, fj, fb; extern u32 fset; u8 wordz(void); void fitsz(void);
const u8 *fp; u8 fa, fj, fb; u32 fset;
u8 word_ok(const u8 *w, u8 n) FAR { if (n < 2) return 0; fp = w; fa = n; return wordz() != 0; }
static u32 fits(const u8 *p, u8 a, u8 j, u8 b) { fp = p; fa = a; fj = j; fb = b; fitsz(); return fset; }
/* 16 kinds of letters, the common ones by themselves: what a beginning may go on with, in 16 bits. tools/mkinc.py has them too */
static const u16 letkind[27] = {0, 2, 0x8000u, 0x8000u, 0x400, 1, 0x4000, 0x800, 0x1000, 4, 0x800, 0x2000, 0x80, 0x2000, 0x10, 8, 0x4000, 0x800, 0x20, 0x100, 0x40, 0x200, 0x2000, 0x4000, 0x1000, 0x8000u, 0x1000};
#define LETKIND(l) letkind[l]
