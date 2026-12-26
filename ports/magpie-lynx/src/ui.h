/* The screens' part: app.c the title, the turns, the review; view.c the picture; saves.c what the EEPROM keeps */
#ifndef UI_H
#define UI_H
#include "mg.h"
/* the buttons, as the machine numbers them; pause besides */
#define K_A 1
#define K_B 2
#define K_2 4
#define K_1 8
#define K_L 32
#define K_R 16
#define K_D 64
#define K_U 128
#define K_P 256
#define K_ARROWS 0xF0
typedef struct { u8 light, nolabels, nopoints, vowels, lower, styled, noshow, plies, level, lev1, first, clk, watch, pace, flip; } Opts; extern Opts opt;
extern u8 cur, down, focus, slot[7], used[7], sel, np, psq[7], ptile[7], halt, zoom, zx, zy, page, table, cuts, at, best, simming; extern u16 goal;
enum { F_NONE, F_BOARD, F_RACK, F_SWAP };
enum { PG_GAME, PG_REVIEW, PG_SUM };   /* page */
extern Play *hl;                /* the play that is lit; its tiles need not be on the board */
/* text */
extern char line[32]; extern u8 ln; void s_start(void), s_ch(char c), s_str(const char *s), s_num(s16 v), s_tenth(s16 v, u8 sign);
extern char word[36], coor[5]; void s_word(const Play *p), s_coord(const Play *p);
/* picture */
void v_theme(void), v_all(void), v_board(void), v_sq(u8 i), v_side(void), v_rack(void), v_hint(void), v_clocks(void), v_msg(const char *s, u8 c), v_play_msg(const Play *p), v_cursor(u8 was), v_look(void), v_clear(void), v_history(void);
void v_menu(const char *title, const char *const *it, u8 n, u8 at_, u8 all), v_unseen(void);
extern const char *hint[4];     /* what A, B, option 1, option 2 do now; 0 nothing */
extern u8 busy;
/* the review */
extern u8 ord[ARMS], more, rounds, whom, msel, done, todo; typedef struct { u8 count[5], nworst, worst[5]; s16 lost, w; } Summary; extern Summary sum;
u8 grade(const Turn *t); void order(void); s16 eq10(u8 a), win10(u8 a), tenths(s16 v); u8 who(u8 n); u8 whose(u8 n); extern s16 shown[2]; void unpack_t(u8 i, Play *p);
enum { G_BEST, G_GOOD, G_INACC, G_MISTAKE, G_BLUNDER };
/* the EEPROM */
u8 sv_open(void); void sv_opts(void), sv_new(void), sv_turn(void); u8 sv_again(void); extern u8 kept;    /* 0 no game there, 1 one, 2 it became too long */
void app(void);
#endif
