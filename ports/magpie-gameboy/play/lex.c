/* bank 0: everything that reads the word graph and the leaves */
#include "../../common/engine.h"
#include "platform.h"
#define SW(b) (rROMB0 = (b))
extern u32 bit[];
u16 lex_rd(addr a) NONBANKED { u8 old = _current_bank; const u8 *p = (const u8 *)(u16)a; u16 w; SW((u8)(a >> 16)); w = (u16)p[0] << 8 | p[1]; SW(old); return w; }
static addr child(const u8 *p, u8 bk) { u8 o = p[1]; if (p[0] & 0x80) return (u32)o << 16 | (u16)(p[2] | (u16)p[3] << 8); return o ? (u32)bk << 16 | (u16)(p + ((u16)o << 1)) : 0; }
addr lex_child(addr a) NONBANKED { u8 old = _current_bank, bk = (u8)(a >> 16); addr r; SW(bk); r = child((const u8 *)(u16)a, bk); SW(old); return r; }
addr lex_root(void) NONBANKED { return lex_child(((u32)LEXBANK << 16) + 0x4000); }
s16 lvs_at(u32 i) NONBANKED { u8 old = _current_bank; const s16 *p = (const s16 *)(0x4000 + (((u16)i & 0x1FFF) << 1)); s16 v; SW(LVSBANK + (u8)(i >> 13)); v = *p; SW(old); return v; }
u8 wk_at(u32 i) NONBANKED { u8 old = _current_bank, v; const u8 *p = (const u8 *)(0x4000 + ((u16)i & 0x3FFF)); SW(WKBANK + (u8)((u16)(i >> 8) >> 6)); v = *p; SW(old); return v; }
addr arc(addr a, u8 l, u8 *acc) NONBANKED { u8 old, bk, f; const u8 *p; addr r = 0; *acc = 0; if (!a) return 0; old = _current_bank; bk = (u8)(a >> 16); p = (const u8 *)(u16)a; SW(bk);
  for (;;) { f = *p; if ((f & 31) == l) { *acc = (f & 0x20) != 0; r = child(p, bk); break; } if (f & 0x40) break; p += f & 0x80 ? 4 : 2; } SW(old); return r; }
static u32 collect(addr a, u8 need) { u8 old, f; const u8 *p; u32 m = 0; if (!a) return 0; old = _current_bank; p = (const u8 *)(u16)a; SW((u8)(a >> 16)); for (;;) { f = *p; if ((f & need) == need) m |= bit[f & 31]; if (f & 0x40) break; p += f & 0x80 ? 4 : 2; } SW(old); return m & ALL_LETTERS; }
u32 accepting(addr a) NONBANKED { return collect(a, 0x20); }
u32 letters_at(addr a) NONBANKED { return collect(a, 0); }
const u8 lvs_bank = LVSBANK;
const u8 points[27] = {0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10};
