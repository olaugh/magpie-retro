#include "emu.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#define SYSTEM_H_ONLY
#include "system.h"
#include "handy.h"
void handy_log(enum retro_log_level, const char *f, ...) { if (getenv("LOG")) { va_list a; va_start(a, f); vfprintf(stderr, f, a); va_end(a); } }
const char *emu_name = "Handy"; static CSystem *l; static UBYTE fb[160 * 160 * 4]; static ULONG frames; static UBYTE *shown(ULONG) { frames++; return fb; }
void emu_open(const char *f) { FILE *h = fopen(f, "rb"); if (!h) exit(1); static UBYTE b[600000]; size_t n = fread(b, 1, sizeof b, h); fclose(h); l = new CSystem(f, b, n, "", true, "/dev/null"); gAudioEnabled = FALSE; l->DisplaySetAttributes(MIKIE_NO_ROTATE, MIKIE_PIXEL_FORMAT_32BPP, 160 * 4, shown, 0); }
uint8_t *emu_ram() { return l->GetRamPointer(); } static uint64_t total; uint64_t emu_ticks() { return total; }
void emu_step(int n) { while (n--) { ULONG a = gSystemCycleCount; l->Update(); if (gSystemCycleCount > a) total += gSystemCycleCount - a; } }     /* Handy sets its counter back now and then */
void emu_picture(uint8_t *p) { ULONG f = frames; while (frames < f + 3) l->Update(); for (int i = 0; i < 160 * 102; i++) { p[3 * i] = fb[4 * i + 2]; p[3 * i + 1] = fb[4 * i + 1]; p[3 * i + 2] = fb[4 * i]; } }
void emu_keys(int k) { l->SetButtonData((k & 1 ? BUTTON_A : 0) | (k & 2 ? BUTTON_B : 0) | (k & 4 ? BUTTON_OPT2 : 0) | (k & 8 ? BUTTON_OPT1 : 0) | (k & 16 ? BUTTON_RIGHT : 0) | (k & 32 ? BUTTON_LEFT : 0) | (k & 64 ? BUTTON_DOWN : 0) | (k & 128 ? BUTTON_UP : 0) | (k & 256 ? BUTTON_PAUSE : 0)); }
uint8_t *emu_eeprom(int *n) { *n = 0; return 0; }
int emu_pc() { C6502_REGS r; l->GetRegs(r); return r.PC; }
