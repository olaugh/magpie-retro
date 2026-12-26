/* the two dictionaries: bank 0 CSW24, bank 1 NWL23. words_open makes one the engine's; room: the search's work space */
#include "engine.h"
#define L_CSW24 0
#define L_NWL23 1
void words_open(u8 lex, void *room, u32 size);
