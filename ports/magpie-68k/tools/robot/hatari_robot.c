/* The robot's hands in Hatari: goes to src/robot_hatari.c of a copy; robot/build.sh puts the calls in */
#include "main.h"
#include "ikbd.h"
#include "stMemory.h"
#include "screen.h"
#include "cycles.h"
#include "configuration.h"
#include "event.h"
#include "robot.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
const int rh_amiga = 0; const uint32_t rh_ram[][2] = {{0x800, 0x400000}, {0, 0}};
int rh_read(uint32_t a) { return a < STRamEnd ? STRam[a] : -1; }
void rh_write(uint32_t a, uint8_t v) { if (a < STRamEnd) STRam[a] = v; }
void rh_key(int code, int down) { IKBD_PressSTKey(code, down); }
void rh_mouse(int dx, int dy) { KeyboardProcessor.Mouse.dx += dx; KeyboardProcessor.Mouse.dy += dy; }
void rh_button(int right, int down) { int *b = right ? &Keyboard.bRButtonDown : &Keyboard.bLButtonDown; if (down) *b |= BUTTON_MOUSE; else *b &= ~BUTTON_MOUSE; }
int64_t rh_clock(void) { return (int64_t)CyclesGlobalClockCounter; }
double rh_hz(void) { return 8021247; }
void rh_quit(int code) { fflush(stdout); fflush(stderr); Main_SetQuitValue(code); }
/* the picture as Hatari shows it, without borders */
void rh_shot(const char *path) { uint32_t *p; int w, h, pitch, x, y; uint8_t *rgb, *o; Screen_GetDimension(&p, &w, &h, &pitch); if (!p) return; o = rgb = malloc((size_t)w * h * 3);
  for (y = 0; y < h; y++) for (x = 0; x < w; x++) { uint32_t v = p[y * (pitch / 4) + x]; *o++ = v >> 16; *o++ = v >> 8; *o++ = v; } robot_png(path, w, h, rgb); free(rgb); }
