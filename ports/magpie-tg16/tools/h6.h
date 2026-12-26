#include <stdint.h>
typedef struct H6 H6;
#ifdef __cplusplus
extern "C" {
#endif
H6 *h6_new(const void *rom, int len); void h6_reset(H6 *), h6_frames(H6 *, int), h6_bench(H6 *, int pc); int64_t h6_poked(H6 *), h6_cycles(H6 *), h6_waits(H6 *); uint8_t *h6_ram(H6 *), *h6_bram(H6 *); uint16_t *h6_vram(H6 *); int h6_pc(H6 *), h6_a(H6 *), h6_bad(H6 *), h6_pic(H6 *, uint8_t *rgb, int *h); void h6_seta(H6 *, int), h6_setx(H6 *, int), h6_sety(H6 *, int), h6_mpr(H6 *, int window, int bank), h6_pad(H6 *, int), h6_live(H6 *, int on), h6_cd(H6 *, int on), h6_poke(H6 *, int frames, int at, int v);
#ifdef __cplusplus
}
#endif
