/* Checks the timing added to PPSSPP (tools/ppsspp-model.patch) against a real console: the same dependent loads in random order as PSPBench's, whose figures from a PSP are 3.3 cycles in the cache, 72 at 32 KB and more */
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <pspkernel.h>
#include <psppower.h>
PSP_MODULE_INFO("chase", 0, 1, 0); PSP_MAIN_THREAD_ATTR(PSP_THREAD_ATTR_USER); PSP_HEAP_SIZE_KB(8192);
int main(void) { static const int kb[] = {4, 8, 16, 32, 64, 256, 1024, 4096}; int i, j, k; unsigned r = 12345, mhz; for (mhz = 222; mhz < 400; mhz += 111) { scePowerSetClockFrequency(mhz, mhz, mhz / 2);
  for (k = 0; k < 8; k++) { int n = kb[k] * 16; void **a = memalign(64, n * 64), **p; int *o = malloc(n * 4); unsigned t; for (i = 0; i < n; i++) o[i] = i; for (i = n - 1; i; i--) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; j = r % (i + 1); { int x = o[i]; o[i] = o[j]; o[j] = x; } } for (i = 0; i < n; i++) a[o[i] * 16] = &a[o[(i + 1) % n] * 16];
    p = a; for (i = 0; i < n; i++) p = *p; t = sceKernelGetSystemTimeLow(); for (i = 0; i < 25000; i++) { p = *p; p = *p; p = *p; p = *p; p = *p; p = *p; p = *p; p = *p; } t = sceKernelGetSystemTimeLow() - t; printf("%u MHz %5d KB: %6.1f ns, %5.1f cycles a load%s\n", mhz, kb[k], t / 200.0, t / 200.0 * mhz / 1000, p ? "" : "!"); free(a); free(o); } } sceKernelExitGame(); return 0; }
