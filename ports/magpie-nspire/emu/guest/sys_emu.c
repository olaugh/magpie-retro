/* the emulator's answers: one SVC each, arguments in r0 to r3, the answer in r0 (r1) */
#include "nspsys.h"
#define SVC(n, ...) __asm__ volatile("svc %[N]" : "+r"(a), "+r"(b) : [N] "I"(n), ##__VA_ARGS__ : "memory")
#define REGS(x, y) register unsigned a __asm__("r0") = (unsigned)(x); register unsigned b __asm__("r1") = (unsigned)(y)
void sys_exit(int code) { REGS(code, 0); SVC(0); for (;;) ; }
void sys_putc(int c) { REGS(c, 0); SVC(1); }
void sys_write(const char *s, unsigned n) { REGS(s, n); SVC(2); }
void sys_puts(const char *s) { unsigned n = 0; while (s[n]) n++; sys_write(s, n); }
unsigned sys_frame_wait(void) { REGS(0, 0); SVC(3); return a; }
sys_u64 sys_keys(void) { REGS(0, 0); SVC(4); return (sys_u64)b << 32 | a; }
unsigned sys_frame(void) { REGS(0, 0); SVC(5); return a; }
unsigned sys_ticks(void) { REGS(0, 0); SVC(6); return a; }
sys_u64 sys_cycles(void) { REGS(0, 0); SVC(7); return (sys_u64)b << 32 | a; }
void sys_blit(const unsigned short *p) { REGS(p, 0); SVC(8); }
int sys_file_size(const char *n) { REGS(n, 0); SVC(9); return a; }
int sys_file_read(const char *n, void *to, unsigned k, unsigned from) { REGS(n, to); register unsigned c __asm__("r2") = k; register unsigned d __asm__("r3") = from; SVC(10, "r"(c), "r"(d)); return a; }
int sys_file_write(const char *n, const void *p, unsigned k) { REGS(n, p); register unsigned c __asm__("r2") = k; SVC(11, "r"(c)); return a; }
void sys_code_changed(void) { REGS(0, 0); SVC(12); }
void sys_sleep(unsigned us) { REGS(us, 0); SVC(13); }
