/* The SDL calls MAME 0.289 makes on a Mac, in MAME's order (src/osd/sdl3:
 * sdlmain.cpp, osdsdl.cpp, window.cpp), without MAME. Prints which video driver
 * SDL takes. With "window" it also makes and raises a window, but only if the
 * driver is "dummy", so this never shows anything on the screen. */
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv)
{
	SDL_SetLogPriority(SDL_LOG_CATEGORY_APPLICATION, SDL_LOG_PRIORITY_VERBOSE);
	SDL_SetHint(SDL_HINT_MAC_PRESS_AND_HOLD, "false");
	setenv("SDL_VIDEODRIVER", "dummy", 1);          /* what -videodriver dummy does */
	const char *h = SDL_GetHint(SDL_HINT_VIDEO_DRIVER);
	printf("driver %s\n", h ? h : "default");
	if (argc < 2) return 0;
	if (!h || strcmp(h, "dummy")) return 1;
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) { puts(SDL_GetError()); return 1; }
	int n = 0;
	SDL_free(SDL_GetDisplays(&n));
	SDL_Window *w = SDL_CreateWindow("test", 640, 512, SDL_WINDOW_RESIZABLE);
	if (!w) { puts(SDL_GetError()); return 1; }
	SDL_ShowWindow(w); SDL_RaiseWindow(w); SDL_PumpEvents();
	printf("displays %d, Mac window %s\n", n, SDL_GetPointerProperty(SDL_GetWindowProperties(w),
	       SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL) ? "yes" : "no");
	SDL_Quit();
	return 0;
}
