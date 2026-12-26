/* the trial of the word search: loads the tables, then waits for positions. host/bench (an emulator without a window) puts them at $2000 and says 1 at $1FFE */
#include <lynx.h>
extern void __fastcall__ cart_block(unsigned char b); extern void load_tables(void), sweep_search(void);
extern unsigned st_sweeps, st_over; extern unsigned char st_states[3];
#define CMD (*(volatile unsigned char *)0x1FFE)
unsigned char scr;
void main(void) { load_tables(); CMD = 0x55; for (;;) { while (CMD != 1) ; sweep_search(); *(unsigned *)0x2010 = st_sweeps; *(unsigned *)0x2012 = st_over; *(unsigned char *)0x2014 = st_states[0]; *(unsigned char *)0x2015 = st_states[1]; *(unsigned char *)0x2016 = st_states[2]; CMD = 2; } }
