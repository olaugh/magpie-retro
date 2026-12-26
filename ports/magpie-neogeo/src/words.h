/* the word lists: 0 NWL23 in bank 1, 1 CSW24 in bank 0. words_open makes one the engine's; words_room gives the search its work space */
#include "engine.h"
extern u8 lexcsw;
void words_open(u8 lex); void words_room(void *at, u32 size);
