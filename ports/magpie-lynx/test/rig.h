/* what the tests share: the symbols of a build, the machine's memory by name */
#include "../emu/emu.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
extern "C" {
#include "../host/refall.h"
}
static std::map<std::string, int> sy; static uint8_t *ram;
static void rig_open(const char *name) { char f[300]; sprintf(f, "build/%s.sym", name); FILE *h = fopen(f, "r"); if (!h) { perror(f); exit(1); } int a; char s[200]; while (fscanf(h, "%x %199s", &a, s) == 2) sy[s] = a; fclose(h); sprintf(f, "build/%s.lnx", name); emu_open(f); ram = emu_ram(); }
static int at(const char *s) { auto i = sy.find(s); if (i == sy.end()) { fprintf(stderr, "no symbol %s\n", s); exit(1); } return i->second; }
static int b8(int a) { return ram[a & 65535]; } static int s16_(int a) { return (int16_t)(ram[a] | ram[a + 1] << 8); }
static double secs(uint64_t t) { return t / 16e6; }
/* the engine's names by place, for a profile */
struct Prof { std::map<std::string, long> n; std::vector<std::pair<int, std::string>> lo, sw, ui; long all = 0;
  void init() { for (auto &i : sy) { bool p = i.first.rfind("prep_", 0) == 0, s = i.first.rfind("sw_", 0) == 0, u = i.first.rfind("ui_", 0) == 0; if (s) sw.push_back({i.second, i.first}); else if (p) lo.push_back({i.second, i.first.substr(5)}); (void)u; } std::sort(lo.begin(), lo.end()); std::sort(sw.begin(), sw.end()); }
  void hit(bool insweep) { int pc = emu_pc(); auto &v = insweep && (pc >= 0x3400) ? sw : lo; auto i = std::upper_bound(v.begin(), v.end(), std::make_pair(pc, std::string("\x7f"))); if (i != v.begin()) --i; n[i->second]++; all++; }
  void print(int k) { std::vector<std::pair<long, std::string>> v; for (auto &i : n) v.push_back({i.second, i.first}); std::sort(v.rbegin(), v.rend()); for (int i = 0; i < k && i < (int)v.size(); i++) printf(" %4.1f%% %s\n", 100. * v[i].first / all, v[i].second.c_str()); } };
