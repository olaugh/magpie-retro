/* A word list made ready: its graph is copied from the cartridge to the DRAM, where it is linked for (tools/mkrom.py), so that the search reads it at the DRAM's speed */
#include <string.h>
#include "hw.h"
#include "words.h"
extern u8 form68; extern u32 root68, pres68; extern void *pre68; extern s16 *leaves; extern u8 *wknow; u8 leaf5 = 1, lexcsw; s16 *leaves; u8 *wknow;
void words_open(u8 lex) { const Words *w = WORDLIST + lex; memcpy((void *)GRAPH, w->graph, w->size); lexcsw = lex; form68 = 4; root68 = GRAPH + 4; leaves = (s16 *)w->leaves; wknow = (u8 *)w->know; pre68 = (void *)WORK; pres68 = PRES; }
