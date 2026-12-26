// n64 GAME.z64 [-4] [-novk] [-int] [-q] [-sav FILE] [-sym FILE] commands: the console without a window. -4: no Expansion Pak; -novk: nothing the RDP is told to draw is drawn (fast, for games by the robot);
// f N: N screens; k a+cu N: buttons down for N screens, then up for 3; hold a+b / hold -: until told otherwise; stick X Y N; s FILE.ppm: the picture as the video chip sends it (both fields);
// u TEXT N: until the program prints TEXT, at most N screens, else end with an error; -int -prof: cycles by instruction to work/prof.txt; clocks; r SYMBOL N: N words of memory; sav: write the save memory to its file; p TEXT
#include "core.h"
#include <execinfo.h>
#include <signal.h>
static std::map<std::string, unsigned> syms; static void died(int n) { void *b[40]; int k = backtrace(b, 40); fprintf(stderr, "signal %d\n", n); backtrace_symbols_fd(b, k, 2); _exit(9); }
int main(int c, char **v) { signal(SIGSEGV, died); signal(SIGBUS, died); signal(SIGABRT, died); setvbuf(stdout, 0, _IOLBF, 0); bool big = true, vk = true, rec = true; int i = 2; if (c < 2) return 1;
  for (; i < c && v[i][0] == '-'; i++) { std::string o = v[i]; if (o == "-4") big = false; else if (o == "-novk") vk = false; else if (o == "-int") rec = false; else if (o == "-prof") { ares_prof = (unsigned long long *)calloc(1 << 20, 8); ares_profn = (unsigned long long *)calloc(1 << 20, 8); } else if (o == "-q") quiet = true; else if (o == "-sav") savename = v[++i]; else if (o == "-sym") { FILE *f = fopen(v[++i], "r"); char b[200], t; unsigned long long a; while (f && fscanf(f, "%llx %c %199s", &a, &t, b) == 3) syms[b] = (unsigned)a; if (f) fclose(f); } }
  if (!start(v[1], big, vk, rec)) return 1; long frames = 0; size_t from = 0; int rc = 0; auto run = [&](int n) { while (n-- > 0) { root->run(); frames++; } };
  auto keys = [&](const char *s) { unsigned k = 0; std::string t = s; size_t a = 0; while (a < t.size()) { size_t b = t.find('+', a); if (b == std::string::npos) b = t.size(); std::string w = t.substr(a, b - a); for (int j = 0; j < 14; j++) if (w == bnames[j]) k |= 1u << j; a = b + 1; } return k; };
  for (; i < c; i++) { std::string o = v[i]; if (o == "f") run(atoi(v[++i])); else if (o == "k") { pads.keys = keys(v[++i]); run(atoi(v[++i])); pads.keys = 0; run(3); } else if (o == "hold") pads.keys = keys(v[++i]);
    else if (o == "stick") { pads.x = atoi(v[i + 1]); pads.y = atoi(v[i + 2]); run(atoi(v[i + 3])); i += 3; pads.x = pads.y = 0; run(2); }
    else if (o == "u") { const char *t = v[++i]; long n = atol(v[++i]); size_t a; while ((a = console.find(t, from)) == std::string::npos && n-- > 0) run(1); if (a == std::string::npos) { printf("NOT SEEN in time: %s\n", t); rc = 3; break; } from = a + strlen(t); }
    else if (o == "s") { run(3); long q = pics; for (int j = 0; j < 200 && pics < q + 2; j++) { run(1); usleep(2000); } usleep(30000); std::lock_guard<std::mutex> l(picm); FILE *f = fopen(v[++i], "wb"); fprintf(f, "P6 %u %u 255\n", pw, ph); for (u32 k = 0; k < pw * ph; k++) { fputc(pic[k] >> 16, f); fputc(pic[k] >> 8, f); fputc(pic[k], f); } fclose(f); }
    else if (o == "clocks") printf("CLOCKS %llu, %ld screens\n", ares_clk / 2, frames); else if (o == "p") puts(v[++i]); else if (o == "sav") save_out();
    else if (o == "r") { unsigned a = syms.count(v[i + 1]) ? syms[v[i + 1]] : strtoul(v[i + 1], 0, 16); int n = atoi(v[i + 2]); printf("%s:", v[i + 1]); for (int k = 0; k < n; k++) printf(" %08x", (unsigned)cpu.readDebug<Word>((u64)(s64)(s32)(a + k * 4))); printf("\n"); i += 2; }
    else { fprintf(stderr, "what is %s?\n", v[i]); rc = 1; break; } }
  if (ares_prof) { FILE *f = fopen("work/prof.txt", "w"); for (u32 k = 0; k < 1 << 20; k++) if (ares_profn[k]) fprintf(f, "%08x %llu %llu\n", 0x80000000u + k * 4, ares_profn[k], ares_prof[k] / 2); fclose(f); }
  save_out(); printf("end: %ld screens, %.1f s of the console's time, d-cache misses %llu\n", frames, ares_clk / 187.5e6, (unsigned long long)cpu.profile.dcacheMisses); fflush(stdout); _exit(rc); }
