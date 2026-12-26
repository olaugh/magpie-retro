/* limit_on(ticks), 18.2 a second, before generate(), limit_off() after it: 1 if it was cut short. limit_end() before the program goes back to DOS */
#ifndef CLOCK86_H
#define CLOCK86_H
void limit_on(u16 ticks); u8 limit_off(void); void limit_end(void); u16 v_ticks(void);
#endif
