/* A front end for ArcEm without window, sound or SDL: keys come from standard input, pictures go to PNG files.
 * The emulated machine is ArcEm's own; build.sh lists what is patched and why.
 *
 * Standard input, line by line: a plain line is typed on the emulated keyboard, then Return. A line that
 * starts with "@" is a command, done in its turn:
 *   @wait N      let N emulated centiseconds pass
 *   @app         wait until an application at &8000 waits for a line (OS_ReadLine). After ARCEM_LIMIT emulated
 *                seconds without one (default 1200) the screen goes to stuck.png and the emulator ends with status 3
 *   @key NAME    one key: f0..f12, return, escape, break, space
 *   @type TEXT   type without Return
 *   @shot FILE   write the screen as a PNG
 *   @clock       print the emulated time on standard error
 *   @quit        end; so does the end of the input
 * ARCEM_START: a file of such lines that is done first. While an application waits for a line and there is no
 * input, the machine stands still, its clock too. The emulator also ends when the program that started it has gone.
 *
 * Standard output: a copy of what the application at &8000 sends to OS_WriteC and OS_NewLine, and of each
 * line it gets from OS_ReadLine. The calls are only looked at; the RISC OS in the ROM carries them out.
 * ARCEM_TIMES: a file that gets the emulated time from each line typed to the next request for one. */
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>
#include "armdefs.h"
#include "armemu.h"
#include "arch/ArcemConfig.h"
#include "arch/ControlPane.h"
#include "arch/archio.h"
#include "arch/armarc.h"
#include "arch/dbugsys.h"
#include "arch/displaydev.h"
#include "arch/fastmap.h"
#include "arch/filecalls.h"
#include "arch/keyboard.h"
#include "dagstandalone.h"
#include "eventq.h"

uint32_t arc_next = ~0u, arc_lowrom = 4, arc_highrom = 4;

/* ---- the clock: NumCycles is 32 bits wide, so add it up ---- */

static uint64_t ticks, dma_ticks;
static uint32_t last_cycles;
static double dma_share;                /* part of all ticks that the screen's DMA takes */

static void clock_step(ARMul_State *state)
{
  static double owed;
  uint32_t passed = (uint32_t) ARMul_Time - last_cycles, extra;
  owed += passed * dma_share / (1 - dma_share);
  extra = (uint32_t) owed;
  owed -= extra;
  state->NumCycles += extra;
  dma_ticks += extra;
  last_cycles = ARMul_Time;
  ticks += passed + extra;
  arc_lowrom = (const uint32_t[]) { 4, 3, 2, 2 }[(MEMC.ControlReg >> 2) & 3];
  arc_highrom = (const uint32_t[]) { 4, 3, 2, 2 }[(MEMC.ControlReg >> 4) & 3];
}

static uint64_t now(ARMul_State *state) { return ticks + ((uint32_t) ARMul_Time - last_cycles); }

/* ---- screen ---- */

static uint32_t screen[1536][2048];
static int width, height, rate;

#define SDD_HostColour uint32_t
#define SDD_Name(x) headless_##x
#define SDD_RowsAtOnce 1
#define SDD_Row uint32_t *
#define SDD_DisplayDev Headless_DisplayDev
static uint32_t SDD_Name(Host_GetColour)(ARMul_State *state, unsigned int c)
{
  UNUSED_VAR(state);
  return (c & 15) * 0x110000 | ((c >> 4) & 15) * 0x1100 | ((c >> 8) & 15) * 0x11;
}
static bool SDD_Name(Host_ChangeMode)(ARMul_State *state, int w, int h, int hz);
static inline SDD_Row SDD_Name(Host_BeginRow)(ARMul_State *state, int row, int offset) { UNUSED_VAR(state); return &screen[row][offset]; }
static inline void SDD_Name(Host_EndRow)(ARMul_State *state, SDD_Row *row) { UNUSED_VAR(state); UNUSED_VAR(row); }
static inline void SDD_Name(Host_BeginUpdate)(ARMul_State *state, SDD_Row *row, unsigned int n) { UNUSED_VAR(state); UNUSED_VAR(row); UNUSED_VAR(n); }
static inline void SDD_Name(Host_EndUpdate)(ARMul_State *state, SDD_Row *row) { UNUSED_VAR(state); UNUSED_VAR(row); }
static inline void SDD_Name(Host_SkipPixels)(ARMul_State *state, SDD_Row *row, unsigned int n) { UNUSED_VAR(state); *row += n; }
static inline void SDD_Name(Host_WritePixel)(ARMul_State *state, SDD_Row *row, uint32_t p) { UNUSED_VAR(state); *(*row)++ = p; }
static inline void SDD_Name(Host_WritePixels)(ARMul_State *state, SDD_Row *row, uint32_t p, unsigned int n) { UNUSED_VAR(state); while (n--) *(*row)++ = p; }
static void SDD_Name(Host_PollDisplay)(ARMul_State *state);
#include "arch/stddisplaydev.c"

static bool SDD_Name(Host_ChangeMode)(ARMul_State *state, int w, int h, int hz)
{
  if (w > 2048 || h > 1536) return false;
  HD.XScale = HD.YScale = 1;
  HD.Width = width = w;
  HD.Height = height = h;
  rate = hz;
  memset(screen, 0, sizeof screen);
  return true;
}

static void SDD_Name(Host_PollDisplay)(ARMul_State *state)
{
  /* MEMC fetches the screen 16 bytes at a time, one N and three S cycles, and the processor waits */
  double bytes = (double) width * height * (1 << ((VIDC.ControlReg >> 2) & 3)) / 8;
  dma_share = (MEMC.ControlReg >> 8) & 1 ? bytes / 16 * 5 * rate / 8e6 : 0;
  if (dma_share > 0.9) dma_share = 0.9;
}

bool DisplayDev_Init(ARMul_State *state) { return DisplayDev_Set(state, &Headless_DisplayDev); }

static void chunk(FILE *f, const char *type, const uint8_t *data, uint32_t n)
{
  uint32_t crc = crc32(crc32(0, (const uint8_t *) type, 4), data, n);
  uint8_t b[8] = { n >> 24, n >> 16, n >> 8, n, crc >> 24, crc >> 16, crc >> 8, crc };
  fwrite(b, 1, 4, f); fwrite(type, 1, 4, f);
  if (n) fwrite(data, 1, n, f);
  fwrite(b + 4, 1, 4, f);
}

/* each pixel becomes xs by ys pixels, so that the picture has about the shape it has on a monitor */
static void shot(ARMul_State *state, const char *name)
{
  static uint32_t pic[1536][2048];
  int ys = width >= height * 2 ? 2 : 1, xs = 1, w, h, x, y, k, curx, cury, crows;
  uint8_t *raw, *p, *packed, head[13] = { 0 };
  uLongf n;
  FILE *f;
  if (width < 512) xs *= 2, ys *= 2;
  memcpy(pic, screen, sizeof pic);
  DisplayDev_GetCursorPos(state, &curx, &cury);
  crows = (int) VIDC.Vert_CursorEnd - (int) VIDC.Vert_CursorStart;
  for (y = 0; y < crows; y++) for (x = 0; x < 32; x++) {
    uint32_t c = (MEMC.PhysRam[((MEMC.Cinit * 16u + y * 8u) & MEMC.RAMMask) / 4 + x / 16] >> ((x & 15) * 2)) & 3;
    if (c && cury + y >= 0 && cury + y < height && curx + x >= 0 && curx + x < width)
      pic[cury + y][curx + x] = SDD_Name(Host_GetColour)(state, VIDC.CursorPalette[c - 1]);
  }
  w = width * xs; h = height * ys;
  p = raw = malloc((size_t) h * (w * 3 + 1));
  for (y = 0; y < h; y++) {
    *p++ = 0;
    for (x = 0; x < width; x++) for (k = 0; k < xs; k++) {
      uint32_t c = pic[y / ys][x];
      *p++ = c >> 16; *p++ = c >> 8; *p++ = c;
    }
  }
  n = compressBound(p - raw);
  packed = malloc(n);
  compress2(packed, &n, raw, p - raw, 9);
  head[2] = w >> 8; head[3] = w; head[6] = h >> 8; head[7] = h; head[8] = 8; head[9] = 2;
  if ((f = fopen(name, "wb")) == NULL) { perror(name); return; }
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  chunk(f, "IHDR", head, 13); chunk(f, "IDAT", packed, n); chunk(f, "IEND", NULL, 0);
  fclose(f);
  free(raw); free(packed);
}

/* ---- looking at the application's calls ---- */

static bool waiting;                    /* the application is in OS_ReadLine */
static uint32_t line_at;                /* its buffer */
static uint64_t asked, got;             /* when it asked, when it had the line */
static FILE *times;

static int peek(ARMul_State *state, uint32_t a)
{
  FastMapEntry *e = FastMap_GetEntry(state, a);
  if (!FASTMAP_RESULT_DIRECT(FastMap_DecodeRead(e, FASTMAP_MODE_MBO | FASTMAP_MODE_SVC))) return -1;
  return *(uint8_t *) FastMap_Log2Phy(e, a);
}

static void line_done(ARMul_State *state)
{
  int c, i;
  waiting = false;
  got = now(state);
  for (i = 0; i < 256 && (c = peek(state, line_at + i)) >= 32; i++) putchar(c);
  putchar('\n');
  fflush(stdout);
}

void arcem_tap_swi(ARMul_State *state, uint32_t instr)
{
  uint32_t pc = (state->Reg[15] - 8) & R15PCBITS;
  if ((state->Reg[15] & R15MODEBITS) != USER26MODE || pc < 0x8000 || pc >= 0x10000) return;
  if (waiting) line_done(state);
  switch (instr & 0xdffff) {
  case 0x00: if ((state->Reg[0] & 255) != 13) putchar(state->Reg[0] & 255); break;
  case 0x03: putchar('\n'); break;
  case 0x0e:
    waiting = true;
    line_at = state->Reg[0];
    asked = now(state);
    if (times) fprintf(times, "%.3f s\n", (asked - got) / 8e6), fflush(times);
    fflush(stdout);
    break;
  case 0x11: fflush(stdout); break;
  }
}

/* ---- keys ---- */

typedef struct { uint8_t key; bool up; } Stroke;
static Stroke queue[1024];
static int qhead, qtail;

static void stroke(int key, bool up) { queue[qtail].key = key; queue[qtail].up = up; qtail = (qtail + 1) & 1023; }
static void press(int key) { stroke(key, false); stroke(key, true); }

static void character(int c)
{
  static const char plain[] = "`1234567890-=\bqwertyuiop[]\\asdfghjkl;'\rzxcvbnm,./ ";
  static const char shifted[] = "~!\"#$%^&*()_+\bQWERTYUIOP{}|ASDFGHJKL:@\rZXCVBNM<>? ";
  static const uint8_t keys[] = { ARCH_KEY_grave, ARCH_KEY_1, ARCH_KEY_2, ARCH_KEY_3, ARCH_KEY_4, ARCH_KEY_5, ARCH_KEY_6,
    ARCH_KEY_7, ARCH_KEY_8, ARCH_KEY_9, ARCH_KEY_0, ARCH_KEY_minus, ARCH_KEY_equal, ARCH_KEY_backspace, ARCH_KEY_q,
    ARCH_KEY_w, ARCH_KEY_e, ARCH_KEY_r, ARCH_KEY_t, ARCH_KEY_y, ARCH_KEY_u, ARCH_KEY_i, ARCH_KEY_o, ARCH_KEY_p,
    ARCH_KEY_bracket_l, ARCH_KEY_bracket_r, ARCH_KEY_backslash, ARCH_KEY_a, ARCH_KEY_s, ARCH_KEY_d, ARCH_KEY_f,
    ARCH_KEY_g, ARCH_KEY_h, ARCH_KEY_j, ARCH_KEY_k, ARCH_KEY_l, ARCH_KEY_semicolon, ARCH_KEY_apostrophe,
    ARCH_KEY_return, ARCH_KEY_z, ARCH_KEY_x, ARCH_KEY_c, ARCH_KEY_v, ARCH_KEY_b, ARCH_KEY_n, ARCH_KEY_m,
    ARCH_KEY_comma, ARCH_KEY_period, ARCH_KEY_slash, ARCH_KEY_space };
  const char *p;
  if ((p = strchr(plain, c)) != NULL) press(keys[p - plain]);
  else if ((p = strchr(shifted, c)) != NULL) {
    stroke(ARCH_KEY_shift_l, false); press(keys[p - shifted]); stroke(ARCH_KEY_shift_l, true);
  } else fprintf(stderr, "headless: no key for character %d\n", c);
}

static void key(const char *name)
{
  int n;
  if (sscanf(name, "f%d", &n) == 1 && n >= 1 && n <= 12) press(ARCH_KEY_f1 + n - 1);
  else if (!strcmp(name, "return")) press(ARCH_KEY_return);
  else if (!strcmp(name, "escape")) press(ARCH_KEY_escape);
  else if (!strcmp(name, "break")) press(ARCH_KEY_break);
  else if (!strcmp(name, "space")) press(ARCH_KEY_space);
  else fprintf(stderr, "headless: no key %s\n", name);
}

/* ---- the input ---- */

static FILE *start;
static uint64_t wait_until;
static bool wait_app;
static uint64_t app_limit, limit = 1200;

/* a line of input: 1, none yet: 0, no more: -1 */
static int next_line(char *line, int size, bool stand)
{
  static char buf[4096];
  static int have;
  char *nl;
  if (start) {
    if (fgets(line, size, start)) { line[strcspn(line, "\n")] = 0; return 1; }
    fclose(start);
    start = NULL;
  }
  while ((nl = memchr(buf, '\n', have)) == NULL) {
    struct pollfd p = { 0, POLLIN, 0 };
    ssize_t n;
    if (poll(&p, 1, stand ? -1 : 0) <= 0) return 0;
    n = read(0, buf + have, sizeof buf - have);
    if (n <= 0) return -1;
    have += n;
  }
  *nl = 0;
  snprintf(line, size, "%s", buf);
  have -= nl + 1 - buf;
  memmove(buf, nl + 1, have);
  return 1;
}

int Kbd_PollHostKbd(ARMul_State *state)
{
  static uint64_t next_key;
  static unsigned check, polls;
  char line[1024];
  uint64_t t;
  int r;
  clock_step(state);
  t = ticks;
  if (waiting && (state->Reg[15] & R15MODEBITS) == USER26MODE && (state->Reg[15] & R15PCBITS) < 0x10000)
    line_done(state);
  if (t < next_key) return 0;
  if (qhead != qtail) {
    if (KBD.BuffReadPos != KBD.BuffWritePos) return 0;
    keyboard_key_changed(&KBD, queue[qhead].key, queue[qhead].up);
    qhead = (qhead + 1) & 1023;
    next_key = t + 160000;              /* 20 ms from one key movement to the next */
    return 0;
  }
  if (++polls % 4096 == 0 && getppid() == 1) exit(2);
  if (wait_app && !waiting && t > app_limit) {
    shot(state, "stuck.png");
    fprintf(stderr, "headless: no application asked for a line; see stuck.png\n");
    exit(3);
  }
  if (t < wait_until || (wait_app && !waiting)) return 0;
  if (waiting && now(state) - asked < 480000) return 0;         /* 60 ms, so that the screen is complete */
  wait_app = false;
  if (!waiting && ++check % 16) return 0;
  r = next_line(line, sizeof line, waiting);
  if (r < 0) { fflush(stdout); exit(0); }
  if (r == 0) return 0;
  if (line[0] != '@') { for (char *p = line; *p; p++) character(*p); press(ARCH_KEY_return); return 0; }
  if (!strncmp(line, "@wait ", 6)) wait_until = t + atoi(line + 6) * 80000ull;
  else if (!strcmp(line, "@app")) wait_app = true, app_limit = t + limit * 8000000;
  else if (!strncmp(line, "@key ", 5)) key(line + 5);
  else if (!strncmp(line, "@type ", 6)) for (char *p = line + 6; *p; p++) character(*p);
  else if (!strncmp(line, "@shot ", 6)) shot(state, line + 6);
  else if (!strcmp(line, "@clock")) fprintf(stderr, "emulated time %.2f s, of it %.2f s for the screen's DMA\n", ticks / 8e6, dma_ticks / 8e6);
  else if (!strcmp(line, "@quit")) { fflush(stdout); exit(0); }
  else fprintf(stderr, "headless: unknown command %s\n", line);
  return 0;
}

/* ---- the rest of what ArcEm wants from a front end ---- */

bool ControlPane_Init(ARMul_State *state) { UNUSED_VAR(state); return true; }

void ControlPane_Error(bool fatal, const char *fmt, ...)
{
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
  if (fatal) exit(EXIT_FAILURE);
}

void log_msgv(int type, const char *format, va_list ap) { if (type >= LOG_WARN && getenv("ARCEM_LOG")) vfprintf(stderr, format, ap); }
FILE *File_OpenAppData(const char *name, const char *mode) { UNUSED_VAR(name); UNUSED_VAR(mode); return NULL; }
Directory *Directory_OpenAppDir(const char *name) { UNUSED_VAR(name); return NULL; }

int main(int argc, char *argv[])
{
  if (getenv("ARCEM_START") && (start = fopen(getenv("ARCEM_START"), "r")) == NULL) { perror(getenv("ARCEM_START")); return 1; }
  if (getenv("ARCEM_TIMES")) times = fopen(getenv("ARCEM_TIMES"), "w");
  if (getenv("ARCEM_LIMIT")) limit = atoi(getenv("ARCEM_LIMIT"));
  return dagstandalone(argc, argv);
}
