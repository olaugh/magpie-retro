/* the hooks, one after another */
#include "nspsys.h"
void *memcpy(void *, const void *, unsigned long); int memcmp(const void *, const void *, unsigned long); void *memset(void *, int, unsigned long);
volatile unsigned counter; static void num(unsigned x) { char b[12]; int i = 11; b[11] = 0; do b[--i] = '0' + x % 10; while (x /= 10); sys_puts(b + i); }
int main(void) { unsigned short *s = (unsigned short *)sys_heap; unsigned x, y, f, t; char *buf = (char *)sys_heap + 160000; sys_puts("hello\n");
  for (y = 0; y < 240; y++) for (x = 0; x < 320; x++) s[y * 320 + x] = (x * 31 / 319) << 11 | (y * 63 / 239) << 5 | ((x ^ y) & 31); sys_blit(s);
  f = sys_frame_wait(); t = sys_ticks(); for (x = 0; x < 60; x++) sys_frame_wait(); sys_puts("60 frames: "); num(sys_frame() - f); sys_puts(" frames, "); num(sys_ticks() - t); sys_puts(" ticks\n");
  sys_puts("size "); num(sys_file_size("hello.txt")); y = sys_file_read("hello.txt", buf, 100, 6); sys_puts(", read "); num(y); sys_puts(": "); sys_write(buf, y); if (sys_file_size("../nspemu.c") != -1) return 1; if (sys_file_write("out.tmp", buf, y) != (int)y) return 2; memset(buf, 0, 100); if (sys_file_read("out.tmp", buf + 1, 100, 0) != (int)y) return 3;
  t = sys_ticks(); sys_sleep(1000000); num(sys_ticks() - t); sys_puts(" ticks in a second\n");
  while (!(sys_keys() & 64)) { sys_frame_wait(); counter++; } sys_puts("the A key, after "); num(counter); sys_puts(" frames\n"); return 42; }
