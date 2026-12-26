/* play ROM.neo -sav DIR [-mvs] [-full] [-n N]: the game in a window, on the same emulator as ng.c, whose functions it uses. play.sh starts it. DIR gets the memory card (card.bin) and an arcade board's battery RAM (nvram.bin),
   written while it runs and at the end. -n N: stop after N pictures (for a test without a window: SDL_VIDEODRIVER=dummy); SHOT=FILE.png then the last one */
#define main ng_main
#include "ng.c"
#undef main
#include <unistd.h>
#include <SDL.h>
/* ng's keys: U D L R A B C D Start Select ... 12 a coin */
static const struct { uint8_t bit, k1, k2; int8_t pad; } key[] = {{0, SDL_SCANCODE_UP, 0, SDL_CONTROLLER_BUTTON_DPAD_UP}, {1, SDL_SCANCODE_DOWN, 0, SDL_CONTROLLER_BUTTON_DPAD_DOWN}, {2, SDL_SCANCODE_LEFT, 0, SDL_CONTROLLER_BUTTON_DPAD_LEFT}, {3, SDL_SCANCODE_RIGHT, 0, SDL_CONTROLLER_BUTTON_DPAD_RIGHT},
  {4, SDL_SCANCODE_X, SDL_SCANCODE_SPACE, SDL_CONTROLLER_BUTTON_A}, {5, SDL_SCANCODE_C, SDL_SCANCODE_BACKSPACE, SDL_CONTROLLER_BUTTON_B}, {6, SDL_SCANCODE_Z, SDL_SCANCODE_A, SDL_CONTROLLER_BUTTON_X}, {7, SDL_SCANCODE_V, SDL_SCANCODE_D, SDL_CONTROLLER_BUTTON_Y},
  {8, SDL_SCANCODE_RETURN, 0, SDL_CONTROLLER_BUTTON_START}, {9, SDL_SCANCODE_TAB, 0, SDL_CONTROLLER_BUTTON_BACK}, {12, SDL_SCANCODE_5, 0, -1}};
static char dir[900]; static void file(const char *name, void *m, unsigned n, int wr) { char f[1000]; FILE *h; snprintf(f, sizeof f, "%s/%s", dir, name); if ((h = fopen(f, wr ? "wb" : "rb"))) { if (wr ? fwrite(m, 1, n, h) != n : fread(m, 1, n, h) != n) perror(f); fclose(h); } }
int main(int c, char **v) { int i, mvs = 0, full = 0, run = 1, count = -1; SDL_Event e; SDL_GameController *pad = 0; static uint8_t was[2048]; static char nvf[1000]; double next;
  for (i = 2; i < c; i++) if (!strcmp(v[i], "-mvs")) mvs = 1; else if (!strcmp(v[i], "-full")) full = 1; else if (!strcmp(v[i], "-sav") && i + 1 < c) snprintf(dir, sizeof dir, "%s", v[++i]); else if (!strcmp(v[i], "-n") && i + 1 < c) count = atoi(v[++i]);
  if (c < 2) { puts("play ROM.neo"); return 1; }
  if (boot(v[1], 0, mvs)) return 1; quiet_ = 1; snprintf(nvf, sizeof nvf, "%s/nvram.bin", dir);
  if (*dir) { file("card.bin", ngsys.memcard, 2048, 0); if (mvs) geo_savedata_load(GEO_SAVEDATA_NVRAM, nvf); } memcpy(was, ngsys.memcard, 2048);
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) { puts(SDL_GetError()); return 1; }
  SDL_Window *w = SDL_CreateWindow(mvs ? "MAGPIE for the Neo Geo (arcade)" : "MAGPIE for the Neo Geo", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 960, 672, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)); SDL_Renderer *r = SDL_CreateRenderer(w, -1, 0);
  if (!r) { puts(SDL_GetError()); return 1; } SDL_RenderSetLogicalSize(r, W, 224); SDL_RenderSetIntegerScale(r, 1); SDL_Texture *t = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, W, 224); next = SDL_GetTicks();
  while (run && count--) {
    while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) run = 0; if (e.type == SDL_CONTROLLERDEVICEADDED && !pad) pad = SDL_GameControllerOpen(e.cdevice.which); if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_f) { full = !full; SDL_SetWindowFullscreen(w, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); } if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE && full) { full = 0; SDL_SetWindowFullscreen(w, 0); } }
    const uint8_t *k = SDL_GetKeyboardState(0); keys = 0; for (i = 0; i < (int)(sizeof key / sizeof *key); i++) if (k[key[i].k1] || (key[i].k2 && k[key[i].k2]) || (pad && key[i].pad >= 0 && SDL_GameControllerGetButton(pad, key[i].pad))) keys |= 1 << key[i].bit;
    frame(1);
    if (*dir && nfr % 30 == 0) { if (memcmp(was, ngsys.memcard, 2048)) { memcpy(was, ngsys.memcard, 2048); file("card.bin", was, 2048, 1); } if (mvs && nfr % 600 == 0) geo_savedata_save(GEO_SAVEDATA_NVRAM, nvf); }
    SDL_UpdateTexture(t, 0, vb + 24 * W, W * 4); SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r); SDL_RenderCopy(r, t, 0, 0); SDL_RenderPresent(r);
    next += 1000 / 59.1856; { unsigned now = SDL_GetTicks(); if (next > now) SDL_Delay((unsigned)(next - now)); else if (now > next + 200) next = now; } }
  if (*dir) { file("card.bin", ngsys.memcard, 2048, 1); if (mvs) geo_savedata_save(GEO_SAVEDATA_NVRAM, nvf); } if (count < 0 && getenv("SHOT")) png(getenv("SHOT")); SDL_Quit(); _exit(0); }
