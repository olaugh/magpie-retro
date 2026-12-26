// Beetle PSX (Mednafen's PlayStation core) as a library: its libretro interface with the few answers it needs, and the four lines tools/mkemu.sh adds to it (text port, clock, profile)
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdarg>
#include <string>
#include <vector>
#include <map>
#include <unistd.h>
#include "libretro.h"
extern "C" { unsigned long long psx_clock; unsigned long long *psx_prof, *psx_profn; void psx_tty(unsigned c); unsigned short vram_at(unsigned); int field_(void); }
static std::string console, savedir = "."; static bool quiet = false, card = true; static std::vector<unsigned> pic; static unsigned pw, ph, padkeys; static long pics;
void psx_tty(unsigned c) { console += (char)c; if (!quiet || c != 10 || 1) putchar((int)c); }
static void logger(enum retro_log_level l, const char *f, ...) { if (l < RETRO_LOG_ERROR && !getenv("PSXLOG")) return; va_list a; va_start(a, f); fprintf(stderr, "[core] "); vfprintf(stderr, f, a); va_end(a); }
static bool env(unsigned c, void *d) { switch (c) {
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback *)d)->log = logger; return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: *(const char **)d = "/nonexistent"; return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char **)d = savedir.c_str(); return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return *(enum retro_pixel_format *)d == RETRO_PIXEL_FORMAT_XRGB8888;
    case RETRO_ENVIRONMENT_GET_VARIABLE: { struct retro_variable *v = (struct retro_variable *)d; static const char *o[][2] = {{"renderer", "software"}, {"override_bios", "openbios"}, {"skip_bios", getenv("BIOS") ? "disabled" : "enabled"}, {"use_mednafen_memcard0_method", "mednafen"}, {"shared_memory_cards", "disabled"}, {"enable_memcard1", "disabled"}, {"gpu_thread", "disabled"}, {"cpu_freq_scale", "100%(native)"}, {"gpu_overclock", "1x(native)"}, {"cd_fastload", "2x(native)"}, {"cd_access_method", "sync"}, {"dither_mode", "1x(native)"}, {"internal_resolution", "1x(native)"}, {"deinterlacer", "weave"}, {"crop_overscan", "disabled"}, {"analog_toggle", "disabled"}, {"enable_multitap_port1", "disabled"}, {"region", "ntsc-u"}};
      const char *k = v->key; if (!strncmp(k, "beetle_psx_hw_", 14)) k += 14; else if (!strncmp(k, "beetle_psx_", 11)) k += 11; v->value = 0; for (auto &p : o) if (!strcmp(k, p[0])) v->value = p[1]; return v->value != 0; } }
  return false; }
static void video(const void *d, unsigned w, unsigned h, size_t pitch) { if (!d) return; pic.resize(w * h); for (unsigned y = 0; y < h; y++) memcpy(&pic[y * w], (const char *)d + y * pitch, w * 4); pw = w; ph = h; pics++; }
static void sample(int16_t, int16_t) {} static size_t samples(const int16_t *, size_t n) { return n; } static void poll_(void) {}
// bits of padkeys: up 1, down 2, left 4, right 8, cross 16, circle 32, square 64, triangle 128, L1 256, R1 512, L2 1024, R2 2048, start 4096, select 8192
static const int idmap[14] = {RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_X, RETRO_DEVICE_ID_JOYPAD_L, RETRO_DEVICE_ID_JOYPAD_R, RETRO_DEVICE_ID_JOYPAD_L2, RETRO_DEVICE_ID_JOYPAD_R2, RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_SELECT};
static const char *bnames[14] = {"up", "down", "left", "right", "x", "o", "sq", "tri", "l1", "r1", "l2", "r2", "start", "sel"};
static int16_t input(unsigned port, unsigned dev, unsigned, unsigned id) { if (port || (dev & 255) != RETRO_DEVICE_JOYPAD) return 0; if (id == RETRO_DEVICE_ID_JOYPAD_MASK) { int m = 0; for (int i = 0; i < 14; i++) if (padkeys >> i & 1) m |= 1 << idmap[i]; return m; } for (int i = 0; i < 14; i++) if (idmap[i] == (int)id) return padkeys >> i & 1; return 0; }
static bool start_(const char *game) { retro_set_environment(env); retro_set_video_refresh(video); retro_set_audio_sample(sample); retro_set_audio_sample_batch(samples); retro_set_input_poll(poll_); retro_set_input_state(input); retro_init(); struct retro_game_info g = {game, 0, 0, 0}; if (!retro_load_game(&g)) { fprintf(stderr, "%s does not load\n", game); return false; } retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD); return true; }
static unsigned char *ram_(void) { return (unsigned char *)retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); }
