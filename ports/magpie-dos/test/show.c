/* shows the sample in one mode for some seconds: show MODE [l] [SECONDS]; for a look at what the emulated monitor gets */
#include <stdlib.h>
#include "vid.h"
void demo(void);
int main(int c, char **v) { u32 t, n = c > 3 ? atoi(v[3]) * 18UL : 40; vid_detect(); vid.light = c > 2 && v[2][0] == 'l'; if (c < 2 || !vid_set(v[1][0] - '0')) return 1; demo();
#ifdef VID16
  t = *(volatile u32 __far *)MK_FP(0x40, 0x6C); while (*(volatile u32 __far *)MK_FP(0x40, 0x6C) - t < n) ;
#else
  t = _farpeekl(_dos_ds, 0x46C); while (_farpeekl(_dos_ds, 0x46C) - t < n) ;
#endif
  vid_leave(); return 0; }
