#include "../../common/engine.h"
#include "platform.h"
static void at(addr a) { PAR->a = (u16)a; PAR->bank = (u8)(a >> 16); }
u16 lex_rd(addr a) { at(a); HW(3); return PAR->p3; }
addr lex_child(addr a, u16 w) { if (w & 0x8000) return (u32)(u8)w << 16 | lex_rd(a + 2); return (u8)w ? a + ((u16)(u8)w << 1) : 0; }
s16 lvs_at(u32 i) { return (s16)lex_rd(LVSBASE + (i << 1)); }
addr arc(addr a, u8 l, u8 *acc) { *acc = 0; if (!a) return 0; at(a); PAR->p3 = l; HW(4); *acc = PAR->p4 != 0; return (u32)PAR->bank << 16 | PAR->a; }
static u32 collect(addr a, u16 need) { if (!a) return 0; at(a); PAR->p5 = need; HW(5); return ((u32)PAR->p4 << 16 | PAR->p3) & ALL_LETTERS; }
u32 accepting(addr a) { return collect(a, 0x2000); }
u32 letters_at(addr a) { return collect(a, 0); }
const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
