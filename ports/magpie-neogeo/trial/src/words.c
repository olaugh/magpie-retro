#include "words.h"
extern u8 form68; extern u32 root68, pres68; extern void *pre68; extern const s16 lvs_csw[], lvs_nwl[];
s16 *leaves; u8 *wknow, leaf5 = 1;
void words_open(u8 lex, void *room, u32 size) { *(volatile u16 *)0x2FFFF0 = lex; form68 = 4; root68 = 0x200004; leaves = (s16 *)(lex ? lvs_nwl : lvs_csw); wknow = (u8 *)(lex ? WK_NWL : WK_CSW); pre68 = room; pres68 = size / 20; }
