/* Genesis Plus GX (gxtest/vendor/genplusgx) as a Master System or Game Gear */
#include "shared.h"
#include "emu.h"
t_config config; extern t_bitmap bitmap; const char *emu_name = "Genesis Plus GX"; static uint16_t fb[720 * 576]; static const char *path; static int ggear;
char GG_ROM[256] = "", AR_ROM[256] = "", SK_ROM[256] = "", SK_UPMEM[256] = "", GG_BIOS[256] = "", MD_BIOS[256] = "", CD_BIOS_EU[256] = "", CD_BIOS_US[256] = "", CD_BIOS_JP[256] = "", MS_BIOS_US[256] = "", MS_BIOS_EU[256] = "", MS_BIOS_JP[256] = "";
int load_archive(char *f, unsigned char *b, int max, char *ext) { FILE *q = fopen(f, "rb"); int n; if (!q) return 0; n = fread(b, 1, max, q); fclose(q); if (ext) { memcpy(ext, ggear ? ".GG" : "SMS", 3); ext[3] = 0; } return n; }

int emu_load(const char *rom, int gg, int pal) { path = rom; ggear = gg; memset(&config, 0, sizeof config); config.psg_preamp = 150; config.fm_preamp = 100; config.lp_range = 0x9999; config.no_sprite_limit = 0; config.input[0].port = 0; config.region_detect = pal ? 2 : 1;
  memset(&bitmap, 0, sizeof bitmap); bitmap.width = 720; bitmap.height = 576; bitmap.pitch = 1440; bitmap.data = (uint8 *)fb; if (!load_rom((char *)rom)) return 0; if (pal) vdp_pal = 1; audio_init(44100, 0); input.system[0] = SYSTEM_GAMEPAD; system_init(); memset(sram.sram, 0, 0x8000); system_reset(); return 1; }
void emu_reset(void) { static uint8 k[0x8000]; memcpy(k, sram.sram, 0x8000); system_reset(); memcpy(sram.sram, k, 0x8000); }
void emu_frame(int draw, int pad) { input.pad[0] = (pad & P_U ? INPUT_UP : 0) | (pad & P_D ? INPUT_DOWN : 0) | (pad & P_L ? INPUT_LEFT : 0) | (pad & P_R ? INPUT_RIGHT : 0) | (pad & P_1 ? INPUT_BUTTON1 : 0) | (pad & P_2 ? INPUT_BUTTON2 : 0) | (pad & P_S ? INPUT_START : 0); system_frame_sms(!draw); { static short s[4096]; audio_update(s); } }
int emu_read(unsigned a) { return z80_readmap[a >> 10][a & 0x3FF]; }
void emu_write(unsigned a, int v) { z80_writemap[a >> 10][a & 0x3FF] = v; }
unsigned char *emu_sram(void) { return sram.sram; }
int emu_pic(unsigned char *q, int *h) { int x, y, w = bitmap.viewport.w + 2 * (ggear ? bitmap.viewport.x : 0); *h = bitmap.viewport.h + 2 * (ggear ? bitmap.viewport.y : 0); for (y = 0; y < *h; y++) for (x = 0; x < w; x++) { int p = fb[y * 720 + x]; *q++ = (p >> 11) * 255 / 31; *q++ = (p >> 5 & 63) * 255 / 63; *q++ = (p & 31) * 255 / 31; } return w; }
int emu_pc(void) { return Z80.pc.w.l | Z80.sp.w.l << 16; }
