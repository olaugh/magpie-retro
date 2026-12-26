/* hx: like px, with the emulator of this directory */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "h6.h"
int main(int c, char **v) { static uint8_t im[4 << 20], pic[1024 * 512 * 3]; int ev[4096][2], n = 0, i, f, z, N = atoi(v[2]), a, b, h, w; const char *out = 0, *vr = 0, *ra = 0, *br = 0; FILE *F = fopen(v[1], "rb"); H6 *e; clock_t t = clock(); if (!F) return 1; z = fread(im, 1, sizeof im, F); fclose(F); e = h6_new(im, z);
  for (i = 3; i < c; i++) { if (sscanf(v[i], "%d:%d", &a, &b) == 2) { ev[n][0] = a; ev[n++][1] = b; } else if (!strcmp(v[i], "-cd")) h6_cd(e, 1); else if (!strcmp(v[i], "-v")) vr = v[++i]; else if (!strcmp(v[i], "-r")) ra = v[++i]; else if (!strcmp(v[i], "-b")) br = v[++i]; else if (!strcmp(v[i], "-B")) { F = fopen(v[++i], "rb"); fread(h6_bram(e), 1, 2048, F); fclose(F); } else if (!strcmp(v[i], "-o")) out = v[++i]; }
  for (f = 1; f < N; f++) { for (i = 0; i < n; i++) if (ev[i][0] == f) h6_pad(e, ev[i][1]); h6_frames(e, 1); if (h6_bad(e)) { printf("stopped: %x at %04x\n", h6_bad(e), h6_pc(e)); break; } }
  if (getenv("PC")) { for (i = 0; i < 12; i++) { h6_frames(e, 1); printf("%04x ", h6_pc(e)); } puts(""); }
  { double d = (double)(clock() - t) / CLOCKS_PER_SEC; printf("h6: %d frames in %.2f s (%.0f a second)\n", N, d, N / d); }
  if (vr) { F = fopen(vr, "wb"); fwrite(h6_vram(e), 2, 32768, F); fclose(F); } if (ra) { F = fopen(ra, "wb"); fwrite(h6_ram(e), 1, 8192, F); fclose(F); } if (br) { F = fopen(br, "wb"); fwrite(h6_bram(e), 1, 2048, F); fclose(F); }
  if (out) { w = h6_pic(e, pic, &h); F = fopen(out, "wb"); fprintf(F, "P6\n%d %d\n255\n", w, h); fwrite(pic, 3, w * h, F); fclose(F); } return 0; }
