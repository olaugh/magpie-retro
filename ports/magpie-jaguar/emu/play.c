/* play ROM.j64 -sav FILE [-full] [-fast] [-pal]: the game in a window, on the same emulator as drive.c, whose functions it uses. -fast: without the emulator's models of the memory's and the processors' time (the console would be slower). -n N: stop after N pictures */
#define main drive_main
#include "drive.c"
#undef main
#include <SDL.h>
/* the buttons in the order of drive.c's: U D L R A B C Option Pause 0-9 * # */
static const uint8_t key[21][2] = {{SDL_SCANCODE_UP}, {SDL_SCANCODE_DOWN}, {SDL_SCANCODE_LEFT}, {SDL_SCANCODE_RIGHT}, {SDL_SCANCODE_X, SDL_SCANCODE_SPACE}, {SDL_SCANCODE_C, SDL_SCANCODE_BACKSPACE}, {SDL_SCANCODE_Z, SDL_SCANCODE_A}, {SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE}, {SDL_SCANCODE_P},
  {SDL_SCANCODE_0}, {SDL_SCANCODE_1}, {SDL_SCANCODE_2}, {SDL_SCANCODE_3}, {SDL_SCANCODE_4}, {SDL_SCANCODE_5}, {SDL_SCANCODE_6}, {SDL_SCANCODE_7}, {SDL_SCANCODE_8}, {SDL_SCANCODE_9}, {SDL_SCANCODE_MINUS}, {SDL_SCANCODE_EQUALS}};
static const int8_t but[21] = {SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN, SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B, SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_START, SDL_CONTROLLER_BUTTON_BACK,
  SDL_CONTROLLER_BUTTON_Y, -1, -1, -1, -1, -1, -1, -1, -1, -1, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER};
int main(int c, char **v) {
  struct retro_game_info g = {0}; struct retro_system_av_info av; const char *sav = 0; int i, full = 0, fast = 0, run = 1, count = -1; SDL_Event e; SDL_GameController *pad = 0; FILE *f; unsigned tw = 0, th = 0; SDL_Texture *t = 0; char was[128], *mem; double step, next, now;
  opt("virtualjaguar_bios", "disabled"); opt("virtualjaguar_p1_numpad_to_kb", "enabled"); opt("virtualjaguar_pertitle_defaults", "disabled");
  for (i = 2; i < c; i++) { if (!strcmp(v[i], "-full")) full = 1; else if (!strcmp(v[i], "-fast")) fast = 1; else if (!strcmp(v[i], "-pal")) opt("virtualjaguar_pal", "enabled"); else if (!strcmp(v[i], "-sav") && i + 1 < c) sav = v[++i]; else if (!strcmp(v[i], "-n") && i + 1 < c) count = atoi(v[++i]); else { printf("option %s?\n", v[i]); return 1; } }
  if (!fast) { opt("virtualjaguar_dram_timing", "measured"); opt("virtualjaguar_gpu_pipeline_timing", "enabled"); opt("virtualjaguar_blitter_timing", "enabled"); }
  if (c < 2 || !(f = fopen(v[1], "rb"))) { puts("play ROM.j64"); return 1; }
  fseek(f, 0, SEEK_END); g.size = ftell(f); rewind(f); g.data = malloc(g.size); if (fread((void *)g.data, 1, g.size, f) != g.size) return 1; fclose(f); g.path = v[1];
  retro_set_environment(env); retro_set_video_refresh(vid); retro_set_audio_sample(aud); retro_set_audio_sample_batch(audb); retro_set_input_poll(poll_); retro_set_input_state(inp); retro_init(); if (!retro_load_game(&g)) { puts("the core refuses it"); return 1; }
  retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD); mem = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM); if (sav && (f = fopen(sav, "rb"))) { fread(mem, 1, 128, f); fclose(f); } memcpy(was, mem, 128);
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER)) { puts(SDL_GetError()); return 1; }
  SDL_Window *w = SDL_CreateWindow("MAGPIE for the Jaguar", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1056, 720, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0)); SDL_Renderer *r = SDL_CreateRenderer(w, -1, 0);
  retro_get_system_av_info(&av); step = 1000. / av.timing.fps; next = SDL_GetTicks();
  while (run && count--) {
    while (SDL_PollEvent(&e)) { if (e.type == SDL_QUIT) run = 0; if (e.type == SDL_CONTROLLERDEVICEADDED && !pad) pad = SDL_GameControllerOpen(e.cdevice.which); if (e.type == SDL_KEYDOWN && !e.key.repeat && e.key.keysym.sym == SDLK_f) { full = !full; SDL_SetWindowFullscreen(w, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0); } }
    const uint8_t *k = SDL_GetKeyboardState(0); keys = 0;
    for (i = 0; i < 21; i++) if (k[key[i][0]] || (key[i][1] && k[key[i][1]]) || (pad && but[i] >= 0 && SDL_GameControllerGetButton(pad, but[i]))) keys |= 1 << i;
    retro_run(); if (sav && memcmp(was, mem, 128)) { memcpy(was, mem, 128); if ((f = fopen(sav, "wb"))) { fwrite(mem, 1, 128, f); fclose(f); } }
    if (pw && ph) { if (tw != pw || th != ph) { if (t) SDL_DestroyTexture(t); tw = pw; th = ph; t = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, tw, th); SDL_RenderSetLogicalSize(r, pw, ph); SDL_RenderSetIntegerScale(r, 1); }
      SDL_UpdateTexture(t, 0, pic, pw * 4); SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r); SDL_RenderCopy(r, t, 0, 0); SDL_RenderPresent(r); }
    next += step; now = SDL_GetTicks(); if (next > now) SDL_Delay((unsigned)(next - now)); else if (now > next + 200) next = now; }
  SDL_Quit(); _exit(0); }
