/* the tables in the cartridge, for each word list: tools/mkrom.py puts this at TABLES */
#ifndef WORDS_H
#define WORDS_H
#include "engine.h"
#define TABLES 0x840000UL
typedef struct { const u32 *graph; u32 size; const s16 *leaves; const u8 *know; } Words;
#define WORDLIST ((const Words *)TABLES)
extern u8 lexcsw;
void words_open(u8 lex);        /* 0 NWL23, 1 CSW24: the graph goes to its place in the DRAM */
#endif
