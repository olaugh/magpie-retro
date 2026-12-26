/* drive ROM.j64 [options] [commands]: a Jaguar without a window, around Virtual Jaguar's libretro core (libvj.a). No boot ROM: the core sets the machine up and enters the cartridge itself.
   options: -sym FILE (nm's); -dram, -pipe, -blit: the core's models of the memory's, the processors' and the blitter's time, off if not given; -pal; -prof where the 68000 is at the end of each picture; -o NAME VALUE any other option of the core
   commands: f N pictures; k BUTTONS N hold U D L R A B C O(ption) P(ause) 0-9 * # for N pictures, then 4 without; s FILE.png; b w l ADDR|symbol print; dump ADDR|symbol N FILE; u SYMBOL VALUE MAX until the long has it;
             poke SYMBOL LONG; ee FILE / EE FILE save, load the serial memory. What the program writes with out() appears as it comes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <zlib.h>
#include <unistd.h>
#include "libretro.h"
extern uint8_t jagMemSpace[];
extern unsigned m68k_get_reg(void *, int); static int prof; static unsigned hits[8001];
static int keys, pal; static long nfr; static const char *ov[64][2]; static int nov; static uint32_t pic[1024 * 600]; static unsigned pw, ph;
static const char bn[] = "UDLRABCOP0123456789*#";
static void vid(const void *d, unsigned w, unsigned h, size_t p) { if (!d) return; pw = w; ph = h; for (unsigned y = 0; y < h; y++) memcpy(pic + y * w, (const char *)d + y * p, w * 4); }
static void aud(int16_t a, int16_t b) { } static size_t audb(const int16_t *d, size_t n) { return n; } static void poll_(void) { }
static int16_t inp(unsigned port, unsigned dev, unsigned ix, unsigned id) { static const int jp[9] = {RETRO_DEVICE_ID_JOYPAD_UP, RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT, RETRO_DEVICE_ID_JOYPAD_RIGHT, RETRO_DEVICE_ID_JOYPAD_A, RETRO_DEVICE_ID_JOYPAD_B, RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_SELECT}; if (port) return 0; 
  if (dev == RETRO_DEVICE_JOYPAD) { for (int i = 0; i < 9; i++) if ((int)id == jp[i]) return keys >> i & 1; return 0; }
  if (dev == RETRO_DEVICE_KEYBOARD) { if (id >= RETROK_0 && id <= RETROK_9) return keys >> (9 + id - RETROK_0) & 1; if (id == RETROK_MINUS) return keys >> 19 & 1; if (id == RETROK_EQUALS) return keys >> 20 & 1; } return 0; }
static void lg(enum retro_log_level l, const char *f, ...) { va_list a; if (l < RETRO_LOG_WARN && !getenv("VJLOG")) return; va_start(a, f); vfprintf(stderr, f, a); va_end(a); }
static bool env(unsigned c, void *d) { switch (c) { case RETRO_ENVIRONMENT_GET_VARIABLE: { struct retro_variable *v = d; v->value = 0; for (int i = 0; i < nov; i++) if (!strcmp(v->key, ov[i][0])) { v->value = ov[i][1]; return true; } return false; }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: return true; case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback *)d)->log = lg; return true; case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool *)d = false; return true; case RETRO_ENVIRONMENT_GET_AUDIO_VIDEO_ENABLE: *(int *)d = 1; return true; } return false; }
static void opt(const char *a, const char *b) { ov[nov][0] = a; ov[nov++][1] = b; }
static char nm[8000][40]; static unsigned na[8000]; static int nn; static unsigned find(const char *s) { for (int i = 0; i < nn; i++) if (!strcmp(nm[i], s)) return na[i]; return 0; }
static unsigned sym(const char *s0) { char s[80]; unsigned off = 0; char *e; snprintf(s, 80, "%s", s0); if (strchr(s, '+')) { off = strtoul(strchr(s, '+') + 1, 0, 0); *strchr(s, '+') = 0; } unsigned v = find(s); if (v) return v + off; v = strtoul(s, &e, 16); if (*e) { printf("no symbol %s\n", s); exit(1); } return v + off; }
static unsigned rb(unsigned a) { return jagMemSpace[a & 0xFFFFFF]; } static unsigned rw(unsigned a) { return rb(a) << 8 | rb(a + 1); } static unsigned rl(unsigned a) { return rw(a) << 16 | rw(a + 2); }
static void pcat(unsigned pc) { int b = -1; for (int i = 0; i < nn; i++) if (na[i] <= pc && (b < 0 || na[i] >= na[b])) b = i; if (b >= 0) hits[b]++; }
static void report(void) { int n = 0; for (int i = 0; i < nn; i++) n += hits[i]; for (int k = 0; k < 40; k++) { int b = 0; for (int i = 0; i < nn; i++) if (hits[i] > hits[b]) b = i; if (!hits[b]) break; printf("%5.1f%% %s\n", 100. * hits[b] / n, nm[b]); hits[b] = 0; } }
static unsigned oring, oin, oat, trap; static void frames(int n) { while (n--) { retro_run(); nfr++; if (prof) pcat(m68k_get_reg(0, 16)); if (oring) { unsigned e = rl(oin); if (e < oat) oat = 0; while (oat < e) { putchar(rb(oring + (oat & 4095))); oat++; } } if (trap && rl(trap)) { printf("\nTRAPPED at frame %ld: %08x %08x %08x %08x\n", nfr, rl(trap), rl(trap + 4), rl(trap + 8), rl(trap + 12)); exit(3); } } }
static void be(uint8_t *b, unsigned v) { b[0] = v >> 24; b[1] = v >> 16; b[2] = v >> 8; b[3] = v; }
static void chunk(FILE *o, const char *t, const uint8_t *d, unsigned n) { uint8_t b[4]; be(b, n); fwrite(b, 1, 4, o); fwrite(t, 1, 4, o); fwrite(d, 1, n, o); unsigned c = crc32(crc32(0, (const uint8_t *)t, 4), d, n); be(b, c); fwrite(b, 1, 4, o); }
static void png(const char *f) { uLongf n = 4000000; uint8_t *raw = malloc((pw * 3 + 1) * ph + 1), *z = malloc(n), *p = raw, h[13]; for (unsigned y = 0; y < ph; y++) { *p++ = 0; for (unsigned x = 0; x < pw; x++) { uint32_t c = pic[y * pw + x]; *p++ = c >> 16; *p++ = c >> 8; *p++ = c; } }
  compress(z, &n, raw, p - raw); FILE *o = fopen(f, "wb"); if (!o) { perror(f); exit(1); } fwrite("\x89PNG\r\n\x1a\n", 1, 8, o); be(h, pw); be(h + 4, ph); memcpy(h + 8, "\x08\x02\0\0\0", 5); chunk(o, "IHDR", h, 13); chunk(o, "IDAT", z, n); chunk(o, "IEND", 0, 0); fclose(o); free(raw); free(z); }
int main(int c, char **v) { int i = 2; struct retro_game_info g = {0}; setvbuf(stdout, 0, _IOLBF, 0); opt("virtualjaguar_bios", "disabled"); opt("virtualjaguar_p1_numpad_to_kb", "enabled"); opt("virtualjaguar_pertitle_defaults", "disabled");
  for (; i < c && v[i][0] == '-'; i++) { char *o = v[i] + 1; if (!strcmp(o, "pal")) opt("virtualjaguar_pal", "enabled"); else if (!strcmp(o, "dram")) opt("virtualjaguar_dram_timing", "measured"); else if (!strcmp(o, "pipe")) opt("virtualjaguar_gpu_pipeline_timing", "enabled"); else if (!strcmp(o, "prof")) prof = 1; else if (!strcmp(o, "blit")) opt("virtualjaguar_blitter_timing", "enabled"); else if (!strcmp(o, "o")) { opt(v[i + 1], v[i + 2]); i += 2; }
    else if (!strcmp(o, "sym")) { FILE *f = fopen(v[++i], "r"); char b[200], t; unsigned a; if (!f) { perror(v[i]); return 1; } while (nn < 8000 && fscanf(f, "%x %c %199s", &a, &t, b) == 3) { na[nn] = a; snprintf(nm[nn++], 40, "%s", b); } fclose(f); } else { printf("option %s?\n", o); return 1; } }
  { FILE *f = fopen(v[1], "rb"); if (!f) { perror(v[1]); return 1; } fseek(f, 0, SEEK_END); g.size = ftell(f); rewind(f); g.data = malloc(g.size); if (fread((void *)g.data, 1, g.size, f) != g.size) return 1; fclose(f); g.path = v[1]; }
  retro_set_environment(env); retro_set_video_refresh(vid); retro_set_audio_sample(aud); retro_set_audio_sample_batch(audb); retro_set_input_poll(poll_); retro_set_input_state(inp); retro_init(); if (!retro_load_game(&g)) { puts("the core refuses it"); return 1; }
  retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD); oring = find("oring"); oin = find("oin"); trap = find("trapped");
  for (; i < c; i++) { char *o = v[i];
    if (!strcmp(o, "f")) frames(atoi(v[++i]));
    else if (!strcmp(o, "k")) { for (char *p = v[++i]; *p; p++) if (strchr(bn, *p)) keys |= 1 << (strchr(bn, *p) - bn); else if (*p != '-') { printf("button %c?\n", *p); return 1; } frames(atoi(v[++i])); keys = 0; frames(4); }
    else if (!strcmp(o, "s")) png(v[++i]); else if (!strcmp(o, "b")) printf("%s %x\n", v[i + 1], rb(sym(v[i + 1]))), i++; else if (!strcmp(o, "w")) printf("%s %x\n", v[i + 1], rw(sym(v[i + 1]))), i++; else if (!strcmp(o, "l")) printf("%s %x\n", v[i + 1], rl(sym(v[i + 1]))), i++;
    else if (!strcmp(o, "gpu")) { extern unsigned gpu_pc, GPUReadLong(unsigned, unsigned); extern unsigned gpu_reg_bank_0[], gpu_reg_bank_1[]; int k; printf("gpu pc %x ctrl %x\n", gpu_pc, GPUReadLong(0xF02114, 0)); for (k = 0; k < 64; k++) printf("%s%d:%x%s", k < 32 ? "r" : "a", k & 31, k < 32 ? gpu_reg_bank_0[k] : gpu_reg_bank_1[k - 32], k % 8 == 7 ? "\n" : " "); for (k = 0; k < 0x1000; k += 4) if (k >= 0x8E0 && k < 0xC00) printf("%s%x%s", k % 32 ? "" : k == 0xA80 ? "SQ\n" : k == 0xB80 ? "LT\n" : "", GPUReadLong(0xF03000 + k, 0), k % 32 == 28 ? "\n" : " "); }
    else if (!strcmp(o, "dump")) { unsigned a = sym(v[i + 1]), n = strtoul(v[i + 2], 0, 0); FILE *f = fopen(v[i + 3], "wb"); fwrite(jagMemSpace + a, 1, n, f); fclose(f); i += 3; }
    else if (!strcmp(o, "poke")) { unsigned a = sym(v[i + 1]), x = strtoul(v[i + 2], 0, 0); be(jagMemSpace + a, x); i += 2; }
    else if (!strcmp(o, "u")) { unsigned a = sym(v[i + 1]), x = strtoul(v[i + 2], 0, 0); long m = atol(v[i + 3]), t = nfr; while (rl(a) != x && nfr - t < m) frames(1); if (rl(a) != x) { printf("TIMEOUT: %s is %x after %ld pictures\n", v[i + 1], rl(a), nfr - t); return 2; } printf("%s after %ld pictures\n", v[i + 1], nfr - t); i += 3; }
    else if (!strcmp(o, "ee")) { FILE *f = fopen(v[++i], "wb"); fwrite(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), 1, 128, f); fclose(f); } else if (!strcmp(o, "EE")) { FILE *f = fopen(v[++i], "rb"); if (f) { if (fread(retro_get_memory_data(RETRO_MEMORY_SAVE_RAM), 1, 128, f)) ; fclose(f); } }
    else { printf("command %s?\n", o); return 1; } }
  if (prof) report(); fflush(0); _exit(0); }
