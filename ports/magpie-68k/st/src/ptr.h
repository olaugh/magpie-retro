/* The mouse's pointer on a machine without sprites: an arrow that the vertical blank moves, and that steps aside while something is drawn under it */
#ifndef PTR_H
#define PTR_H
#include "surf.h"
extern u8 ptr_in, ptr_edge;
void ptr_init(void);            /* after the screen has changed */
void ptr_show(u8 on);
void ptr_move(s16 x, s16 y);    /* from the interrupt */
extern volatile u8 ptr_lock, ptr_drawn;
void ptr_guard(u16 x, u16 y, u16 w, u16 h);         /* before each drawing; see GUARD in pix.c */
#endif
