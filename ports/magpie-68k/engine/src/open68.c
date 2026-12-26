/* Takes in the tables a port has read (magpie68.h) */
#include "magpie68.h"
extern u8 *d68; extern u16 *k68; extern u32 wrap68; extern void *pre68; s16 *leaves; u8 *wknow, leaf5;
u32 m68_split(const void *head) { u32 n = *(const u32 *)head; return 4 + n + (n & 1); }
u8 m68_open(const Tables68 *t) { u32 n = *(const u32 *)t->words; if (n < 2 || n > 0x60000UL || !t->room || (((u32)t->words | (u32)t->children | (u32)t->leaves | (u32)t->room) & 1)) return 0;
  if (t->leavesize == 402750UL) { leaf5 = 1; leaves = (s16 *)t->leaves; } else if (t->leavesize == 62948UL) { leaf5 = 0; leaves = (s16 *)t->leaves + 10; } else return 0;
  d68 = (u8 *)t->words + 4; k68 = t->children ? (u16 *)t->children : (u16 *)((u8 *)t->words + m68_split(t->words)); wrap68 = (n + 65535UL) & 0xFFFF0000UL; wknow = (u8 *)t->know; pre68 = t->room; return 1; }
