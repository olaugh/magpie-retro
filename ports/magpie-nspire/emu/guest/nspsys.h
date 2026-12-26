/* What a program may ask of the machine it runs on. sys_emu.c answers for the emulator in this directory; a file with the same functions made of Ndless calls would answer on the calculator. */
#ifndef NSPSYS_H
#define NSPSYS_H
typedef unsigned long long sys_u64;
extern unsigned char *sys_heap, *sys_heapend;               /* free RAM (set by start.s) */
void sys_exit(int code) __attribute__((noreturn));
void sys_putc(int c);
void sys_write(const char *s, unsigned n);
void sys_puts(const char *s);                               /* no newline added */
unsigned sys_frame_wait(void);                              /* sleeps until the next 60th of a second; returns the frame's number */
unsigned sys_frame(void);
sys_u64 sys_keys(void);                                     /* the keys held now, a bit each: the program says which is which */
unsigned sys_ticks(void);                                   /* 32768 a second */
sys_u64 sys_cycles(void);                                   /* of the CPU: only here, not on the calculator */
void sys_blit(const unsigned short *pixels);                /* 320 x 240, RGB 565 */
int sys_file_size(const char *name);                        /* -1: none */
int sys_file_read(const char *name, void *to, unsigned n, unsigned from);
int sys_file_write(const char *name, const void *p, unsigned n);
void sys_code_changed(void);
void sys_sleep(unsigned microseconds);
#endif
