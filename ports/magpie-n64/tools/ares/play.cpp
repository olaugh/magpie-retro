// n64play GAME.z64 [-4] [-sav FILE] [-full] [-frames N [-shot FILE.ppm] [-press A+B]]: the console in a window, for the keyboard and a USB pad (SDL3). tools/play.sh starts it. -4: no Expansion Pak. -frames, -shot and -press are for its test
#include "core.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
enum { UP = 1, DOWN = 2, LEFT = 4, RIGHT = 8, A = 16, B = 32, CU = 64, CD_ = 128, CL = 256, CR = 512, L_ = 1024, R_ = 2048, Z_ = 4096, START = 8192 };
static const struct { SDL_Scancode k; unsigned b; } kmap[] = {{SDL_SCANCODE_UP, UP}, {SDL_SCANCODE_DOWN, DOWN}, {SDL_SCANCODE_LEFT, LEFT}, {SDL_SCANCODE_RIGHT, RIGHT}, {SDL_SCANCODE_X, A}, {SDL_SCANCODE_SPACE, A}, {SDL_SCANCODE_Z, B}, {SDL_SCANCODE_BACKSPACE, B},
  {SDL_SCANCODE_I, CU}, {SDL_SCANCODE_K, CD_}, {SDL_SCANCODE_J, CL}, {SDL_SCANCODE_L, CR}, {SDL_SCANCODE_Q, L_}, {SDL_SCANCODE_E, R_}, {SDL_SCANCODE_W, Z_}, {SDL_SCANCODE_RETURN, START}};
static const struct { SDL_GamepadButton g; unsigned b; } gmap[] = {{SDL_GAMEPAD_BUTTON_DPAD_UP, UP}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, DOWN}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, LEFT}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, RIGHT}, {SDL_GAMEPAD_BUTTON_SOUTH, A}, {SDL_GAMEPAD_BUTTON_WEST, B}, {SDL_GAMEPAD_BUTTON_NORTH, CU}, {SDL_GAMEPAD_BUTTON_EAST, CD_},
  {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, L_}, {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, R_}, {SDL_GAMEPAD_BUTTON_START, START}};
int main(int c, char **v) { bool big = true, full = false; long limit = 0; const char *shot = 0; unsigned test = 0; if (c < 2) { fprintf(stderr, "n64play GAME.z64 [-4] [-sav FILE] [-full]\n"); return 1; }
  for (int i = 2; i < c; i++) { std::string o = v[i]; bool more = i + 1 < c; if (o == "-4") big = false; else if (o == "-full") full = true; else if (o == "-sav" && more) savename = v[++i]; else if (o == "-frames" && more) limit = atol(v[++i]); else if (o == "-shot" && more) shot = v[++i]; else if (o == "-press" && more) test = strtoul(v[++i], 0, 0); }
  if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  if (!start(v[1], big, true, true)) return 1; quiet = true;
  SDL_Window *w = 0; SDL_Renderer *r = 0; if (!SDL_CreateWindowAndRenderer("MAGPIE - Nintendo 64", 960, 720, SDL_WINDOW_RESIZABLE | (full ? SDL_WINDOW_FULLSCREEN : 0), &w, &r)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
  SDL_SetRenderLogicalPresentation(r, 640, 480, SDL_LOGICAL_PRESENTATION_LETTERBOX); SDL_Texture *t = 0; unsigned tw = 0, th = 0; SDL_Gamepad *g = 0; unsigned keys = 0; long n = 0, shown = -1, late = 0; bool on = true; std::vector<u8> last; Uint64 due = SDL_GetTicksNS(), began = due; const Uint64 field = 1001000000ull / 60;
  while (on && (!limit || n < limit)) { SDL_Event e;
    while (SDL_PollEvent(&e)) switch (e.type) { case SDL_EVENT_QUIT: on = false; break; case SDL_EVENT_GAMEPAD_ADDED: if (!g) g = SDL_OpenGamepad(e.gdevice.which); break; case SDL_EVENT_GAMEPAD_REMOVED: if (g && SDL_GetGamepadID(g) == e.gdevice.which) { SDL_CloseGamepad(g); g = 0; } break; case SDL_EVENT_WINDOW_FOCUS_LOST: keys = 0; break;
      case SDL_EVENT_KEY_DOWN: case SDL_EVENT_KEY_UP: if (e.key.mod & SDL_KMOD_GUI) break; if (e.key.scancode == SDL_SCANCODE_F && e.key.down && !e.key.repeat) SDL_SetWindowFullscreen(w, full = !full); for (auto &m : kmap) if (m.k == e.key.scancode) { if (e.key.down) keys |= m.b; else keys &= ~m.b; } break; }
    unsigned k = keys; int x = 0, y = 0; if (g) { for (auto &m : gmap) if (SDL_GetGamepadButton(g, m.g)) k |= m.b; x = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTX) * 85 / 32768; y = -SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFTY) * 85 / 32768; int cx = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTX), cy = SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHTY); if (cx > 16000) k |= CR; if (cx < -16000) k |= CL; if (cy > 16000) k |= CD_; if (cy < -16000) k |= CU; if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 12000) k |= Z_; if (SDL_GetGamepadAxis(g, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 12000) k |= R_; }
    if (test && n > limit / 2 && n < limit / 2 + 6) k |= test; pads.keys = k; pads.x = x; pads.y = y; root->run(); n++;
    { std::lock_guard<std::mutex> l(picm); if (pics != shown && pw && ph) { shown = pics; if (!t || tw != pw || th != ph) { if (t) SDL_DestroyTexture(t); t = SDL_CreateTexture(r, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, tw = pw, th = ph); } SDL_UpdateTexture(t, 0, pic.data(), pw * 4); } }
    SDL_SetRenderDrawColor(r, 0, 0, 0, 255); SDL_RenderClear(r); if (t) SDL_RenderTexture(r, t, 0, 0); SDL_RenderPresent(r);
    if (savename && n % 300 == 0) { std::vector<u8> s(32768); for (u32 i = 0; i < s.size(); i++) s[i] = cartridge.ram.read<Byte>(i); if (s != last) { if (!last.empty()) save_out(); last = s; } }
    due += field; Uint64 now = SDL_GetTicksNS(); if (now < due) SDL_DelayNS(due - now); else { late++; if (now - due > 200000000) due = now; } }
  printf("%ld screens in %.1f s, %ld of them late, %ld pictures of %u x %u\n", n, (SDL_GetTicksNS() - began) / 1e9, late, pics, pw, ph);
  if (shot) { std::lock_guard<std::mutex> l(picm); FILE *f = fopen(shot, "wb"); if (f) { fprintf(f, "P6 %u %u 255\n", pw, ph); for (u32 i = 0; i < pw * ph; i++) { fputc(pic[i] >> 16, f); fputc(pic[i] >> 8, f); fputc(pic[i], f); } fclose(f); } }
  save_out(); fflush(stdout); SDL_Quit(); _exit(0); }
