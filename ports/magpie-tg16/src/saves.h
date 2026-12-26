/* What is kept in our file of the backup RAM, so that the power may go at any byte written: the settings twice, in turn; the game as a list of plays that only grows, a record a turn. The rest of a game comes back from its seed */
#ifndef SAVES_H
#define SAVES_H
#include "game.h"
#include "bram.h"
#define SV_SET 24       /* bytes of settings */
#define SV_TURNS 48     /* the longest of 700 games had 37; a longer one is played on and no longer kept */
#define SV_HEAD 5       /* seed, who begins, minutes, dictionary */
#define SV_REC 15       /* a turn: 14 and its check */
#define SV_SIZE (2 * (SV_SET + 2) + SV_HEAD + 2 + SV_TURNS * SV_REC)
#define SV_SMALL (2 * (SV_SET + 2))     /* only the settings, where there is no more room */
u8 sv_begin(void);      /* at power on, and before each save if a card may come and go: 0 nothing can be kept, 1 settings, 2 the game too */
u8 sv_set_get(u8 *s); void sv_set_put(const u8 *s);
void sv_game_new(const u8 *head), sv_game_none(void); u8 sv_game_get(u8 *head);        /* 1: there is a game, its head */
void sv_turn_put(u8 i, const Play *p, u16 left, u8 frac); u8 sv_turn_get(u8 i, Play *p, u16 *left, u8 *frac);      /* left: the mover's seconds, after it. get: 0 if the game ends before turn i */
#endif
