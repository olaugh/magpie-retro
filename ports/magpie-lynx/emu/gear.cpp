#include "emu.h"
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "gearlynx.h"
#include "media.h"
#include "memory.h"
#include "m6502.h"
#include "input.h"
#include "mikey.h"
#include "eeprom.h"
#include "lcd_screen.h"
void lynx_decrypt(unsigned char *, const unsigned char *, int);
bool g_mcp_stdio_mode = false; const char *emu_name = "Gearlynx"; static GearlynxCore *c; static u8 fb[160 * 160 * 4]; static s16 snd[65536]; static u8 *rom;
/* no boot ROM: 512 empty bytes stand in for it, and what it does is done here: decrypt the loader at the card's start and go to it */
void emu_open(const char *f) { c = new GearlynxCore; c->Init(GLYNX_PIXEL_RGBA8888); static u8 none[512]; c->LoadBiosFromBuffer(none, 512); if (!c->LoadROM(f)) { fprintf(stderr, "no rom\n"); exit(1); }
  Media *m = c->GetMedia(); u8 b[256], d[256]; m->ShiftRegisterBit(false); for (int i = 0; i < 8; i++) { m->ShiftRegisterStrobe(true); m->ShiftRegisterStrobe(false); } b[0] = m->ReadBank0(); int n = 256 - b[0]; for (int i = 1; i < 1 + 51 * n; i++) b[i] = m->ReadBank0(); lynx_decrypt(d, b, 51); memcpy(c->GetMemory()->GetRAM() + 0x200, d, 50 * n);
  auto s = c->GetM6502()->GetState(); s->PC.SetValue(0x200); s->S.SetValue(0xFF); s->P.SetValue(0x34); c->GetMikey()->GetLcdScreen()->SetBuffer(fb); }
uint8_t *emu_ram() { return c->GetMemory()->GetRAM(); } uint64_t emu_ticks() { return c->GetTotalCycles(); }
void emu_step(int n) { u32 x; int k; while (n--) if (c->RunCycle(x)) { k = 0; c->EndFrame(snd, &k); c->GetMikey()->GetLcdScreen()->SetBuffer(fb); } }
void emu_picture(uint8_t *p) { int k; for (int i = 0; i < 3; i++) c->RunToVBlank(fb, snd, &k); for (int i = 0; i < 160 * 102; i++) memcpy(p + 3 * i, fb + 4 * i, 3); }
void emu_keys(int k) { for (int i = 0; i < 9; i++) if (k >> i & 1) c->KeyPressed((GLYNX_Keys)(1 << i)); else c->KeyReleased((GLYNX_Keys)(1 << i)); }
uint8_t *emu_eeprom(int *n) { *n = c->GetMedia()->GetSaveMemorySize(); return c->GetMedia()->GetSaveMemoryPointer(); }
int emu_pc() { return c->GetM6502()->GetState()->PC.GetValue(); }
