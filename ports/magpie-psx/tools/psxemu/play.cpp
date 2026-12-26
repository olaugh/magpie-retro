// psxplay GAME.cue [-sav DIR] [-full] [-frames N [-shot FILE.ppm] [-press A+B]]: the console in a window, for the keyboard and a USB pad (SDL3). play.sh starts it. -frames, -shot and -press are for its test
#include "core.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, CROSS = 16, CIRCLE = 32, SQUARE = 64, TRI = 128, L1 = 256, R1 = 512, L2 = 1024, R2 = 2048, START = 4096, SEL = 8192 };
static const struct { SDL_Scancode k; unsigned b; } kmap[] = {{SDL_SCANCODE_UP, UP}, {SDL_SCANCODE_DOWN, DOWN}, {SDL_SCANCODE_LEFT, LEFT}, {SDL_SCANCODE_RIGHT, RIGHT}, {SDL_SCANCODE_X, CROSS}, {SDL_SCANCODE_SPACE, CROSS}, {SDL_SCANCODE_C, CIRCLE}, {SDL_SCANCODE_BACKSPACE, CIRCLE}, {SDL_SCANCODE_Z, SQUARE}, {SDL_SCANCODE_A, SQUARE},
  {SDL_SCANCODE_S, TRI}, {SDL_SCANCODE_Q, L1}, {SDL_SCANCODE_1, L2}, {SDL_SCANCODE_E, R1}, {SDL_SCANCODE_3, R2}, {SDL_SCANCODE_RETURN, START}, {SDL_SCANCODE_TAB, SEL}};
static const struct { SDL_GamepadButton g; unsigned b; } gmap[] = {{SDL_GAMEPAD_BUTTON_DPAD_UP, UP}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, DOWN}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, LEFT}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, RIGHT}, {SDL_GAMEPAD_BUTTON_SOUTH, CROSS}, {SDL_GAMEPAD_BUTTON_EAST, CIRCLE}, {SDL_GAMEPAD_BUTTON_WEST, SQUARE}, {SDL_GAMEPAD_BUTTON_NORTH, TRI},
  {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, L1}, {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, R1}, {SDL_GAMEPAD_BUTTON_START, START}, {SDL_GAMEPAD_BUTTON_BACK, SEL}};
int main(int c, char **v) { bool full = false; long limit = 0; const char *shot = 0; unsigned test = 0; if (c < 2) { fprintf(stderr, "psxplay GAME.cue [-sav DIR] [-full]\n"); return 1; }
  for (int i = 2; i < c; i++) { std::string o = v[i]; bool more = i + 1 < c; if (o == "-full") full = true; else if (o == "-sav" && more) savedir = v[++i]; else if (o == "-frames" && more) limit = atol(v[++i]); else if (o == "-shot" && more) shot = v[++i]; else if (o == "-press" && more) test = strtoul(v[++i], 0, 0); }
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  quiet = true; if (!start_(v[1])) return 1;
  SDL_Window *w = 0; SDL_Renderer *r = 0; if (!SDL_CreateWindowAndRenderer("MAGPIE - PlayStation", 960, 720, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN : 0), &w, &r)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderLogicalPresentation(r, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX); SDL_Texture *t = 0; unsigned tw = 0, th = 0; SDL_Gamepad *g = 0; unsigned keys = 0; long n = 0, shown = -1, late = 0; bool on = true; Uint64 due = SDL_GetTicksNS(), began = due; const Uint64 field = 1000000000ull * 263 * 3413 / 53693175;
  while (on && (!limit || n < limit)) { SDL_Event e;
    while (SDL_PollEvent(&e)) switch (e.type) { case SDL_EVENT_QUIT: on = false; break; case SDL_EVENT_GAMEPAD_ADDED: if (!g) g = SDL_OpenGamepad(e.gdevice.which); break; case SDL_EVENT_GAMEPAD_REMOVED: if (g && SDL_GetGamepadID(g) == e.gdevice.which) { SDL_CloseGamepad(g); g = 0; } break; case SDL_EVENT_WINDOW_FOCUS_LOST: keys = 0; break;
      case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: if (e.key.mod & SDL_KMOD_GUI) break; if (e.key.scancode == SDL_SCANCODE_F && e.key.down && !e.key.repeat) SDL_SetWindowFullscreen(w, full = !full); for (auto &m : kmap) if (m.k == e.key.scancode) { if (e.key.down) keys |= m.b; else keys &= ~m.b; } break; }
    unsigned k = keys; if (g) { for (auto &m : gmap) if (SDL_GetGamepadButton(g, m.g)) k |= m.b; int x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX), y = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY); if (x > 16000) k |= RIGHT; if (x < -16000) k |= LEFT; if (y > 16000) k |= DOWN; if (y < -16000) k |= UP; if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 12000) k |= L2; if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000) k |= R2; }
    if (test && n > limit / 2 && n < limit / 2 + 6) k |= test; padkeys = k; retro_run(); n++;
    /* a picture of 480 lines comes in two halves: it is shown when both are there, 30 times a second */
    if (pics != shown && pw && ph && !(ph == 480 && field_())) { shown = pics; if (!t || tw != pw || th != ph) { if (t) SDL_DestroyTexture(t); t = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, tw = pw, th = ph); if (ph < 300) SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST); } SDL_UpdateTexture(t, 0, pic.data(), pw * 4); }
    /* the core gives 700 dots a line; the picture's 640 begin at the 30th */
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r); if (t) { SDL_FRect a = {tw == 700 ? 30.f : 0.f, 0, tw == 700 ? 640.f : (float)tw, (float)th}; SDL_RenderTexture(r, t, &a, 0); } SDL_RenderPresent(r);
    due += field; Uint64 now = SDL_GetTicksNS(); if (now < due) SDL_DelayNS(due - now); else { late++; if (now - due > 200000000) due = now; } }
  printf("%ld screens in %.1f s, %ld of them late, %ld pictures of %u x %u\n", n, (SDL_GetTicksNS() - began) / 1e9, late, pics, pw, ph);
  if (shot) { FILE *f = fopen(shot, "wb"); if (f) { fprintf(f, "P6 %u %u 255\n", pw, ph); for (unsigned i = 0; i < pw * ph; i++) { fputc(pic[i] >> 16, f); fputc(pic[i] >> 8, f); fputc(pic[i], f); } fclose(f); } }
  retro_unload_game(); retro_deinit(); fflush(stdout); SDL_Quit(); return 0; }
