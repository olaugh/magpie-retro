#include "words.h"
extern u8 form68; extern u32 root68, pres68; extern void *pre68; extern const s16 lvs_csw[], lvs_nwl[];
s16 *leaves; u8 *wknow, leaf5 = 1, lexcsw;
void words_open(u8 lex) { *(volatile u16 *)0x2FFFF0 = !lex; lexcsw = lex; form68 = 4; root68 = 0x200004; leaves = (s16 *)(lex ? lvs_csw : lvs_nwl); wknow = (u8 *)(lex ? WK_CSW : WK_NWL); }
void words_room(void *at, u32 size) { pre68 = at; pres68 = size / 20; }
