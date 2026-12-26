/* the demo's stand-in for the engine: common/engine.c in C, with a word list small enough to be read from ROM as it is */
typedef u32 addr; u16 lex_rd(addr a); addr lex_kid(addr a, u16 w); s16 lex_leaf(u32 i); u8 keep_known(u8 turn);
#define RD(a) lex_rd(a)
#define CHILD(a, w) lex_kid(a, w)
#define NEXT(a, w) ((a) + ((w) & 0x8000u ? 4 : 2))
#define ROOT CHILD(0, RD(0))
#define LEAF(i) lex_leaf(i)
#define WK_AT(i) 0
#define KNOWN(i) keep_known(i)
#define LOWTIME 45
#define ENDPLAY 24
#define ENDREVIEW 24
#define BAGPLAYS 4
#define BAGTIME 60
