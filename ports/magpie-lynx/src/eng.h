#ifndef ENG_H
#define ENG_H
#include "mg.h"
#define JMAX 150
void board_clear(void), board_play(const Play *p), board_all(void), board_hold(void), board_back(void), board_free(void);
extern u8 rt[7], full, nrack; void rack_set(void); s16 peg_value(u8 n), leave_after(const Play *p), opening(const u8 *t, u8 c, u8 len); u8 used_by(const Play *p);
void search(void); u8 words_ok(const Play *p);
#endif
