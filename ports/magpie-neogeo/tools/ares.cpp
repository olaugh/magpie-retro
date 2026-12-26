// ares GAME.neo BIOS.bin [-aes|-mvs] [-sym FILE] commands: the second emulator, ares' Neo Geo (ISC) without its windows. Commands as tools/ng: f N, k BUTTONS N, s FILE.rgb (320 x 224 x 3 bytes: tools/rgb2png.py), mark until SYMBOL VALUE FRAMES
#include <ng/ng.hpp>
using namespace ares; using namespace ares::NeoGeo;
#include <cstdio>
#include <cstring>
#include <map>
extern "C" { unsigned long long ares_clk; }
static std::map<std::string, unsigned> syms; static unsigned sym(const char *s) { auto i = syms.find(s); if (i == syms.end()) { printf("no symbol %s\n", s); exit(1); } return i->second; }
static unsigned rw(unsigned a) { return ares::NeoGeo::system.wram[(a & 0xFFFF) >> 1]; } static unsigned rl(unsigned a) { return rw(a) << 16 | rw(a + 2); }
static bool marks; static unsigned amark, ares_, lastm; static unsigned long long mclk;
extern "C" void ares_hook() { if (!marks) return; unsigned m = rw(amark); if (m != lastm) { printf("MARK %u %llu %d\n", m, ares_clk - mclk, (int)rl(ares_)); mclk = ares_clk; lastm = m; } }
static unsigned keys; static std::vector<unsigned> pic(320 * 256); static std::shared_ptr<vfs::directory> pakSystem, pakCart, pakCard; static long frames_; static int dogs;
struct P : ares::Platform {
  auto pak(Node::Object n) -> std::shared_ptr<vfs::directory> override { string s = n->name(); if (s == "Neo Geo Cartridge") return pakCart; if (s == "Memory Card") return pakCard; return pakSystem; }
  auto event(Event e) -> void override { if (e == Event::Frame) frames_++; }
  auto video(Node::Video::Screen, const u32 *d, u32 pitch, u32 w, u32 h) -> void override { for (u32 y = 0; y < h && y < 256; y++) for (u32 x = 0; x < w && x < 320; x++) pic[y * 320 + x] = d[y * (pitch >> 2) + x]; }
  auto input(Node::Input::Input n) -> void override { static const char *nm[] = {"Up", "Down", "Left", "Right", "A", "B", "C", "D", "Start", "Select"}; if (auto b = n->cast<Node::Input::Button>()) { b->setValue(0); for (int i = 0; i < 10; i++) if (n->name() == nm[i]) b->setValue(keys >> i & 1); } }
} plat;
static std::vector<u8> rd(const char *f) { FILE *i = fopen(f, "rb"); if (!i) { perror(f); exit(1); } std::vector<u8> b; int c; static u8 q[1 << 16]; while ((c = fread(q, 1, sizeof q, i)) > 0) b.insert(b.end(), q, q + c); fclose(i); return b; }
static void add(std::shared_ptr<vfs::directory> &p, const char *n, const std::vector<u8> &b, bool swap = false) { std::vector<u8> t = b; if (swap) for (size_t i = 0; i + 1 < t.size(); i += 2) std::swap(t[i], t[i + 1]); p->append(n, std::span<const u8>(t.data(), t.size())); }
int main(int c, char **v) { setvbuf(stdout, 0, _IOLBF, 0); bool mvs = false; int i = 3; auto neo = rd(v[1]), bios = rd(v[2]);
  for (; i < c && v[i][0] == '-'; i++) { if (!strcmp(v[i], "-mvs")) mvs = true; else if (!strcmp(v[i], "-mark")) marks = true; else if (!strcmp(v[i], "-sym")) { FILE *f = fopen(v[++i], "r"); char b[200], t; unsigned a; while (fscanf(f, "%x %c %199s", &a, &t, b) == 3) syms[b] = a; fclose(f); } }
  if (marks) { amark = sym("mark"); ares_ = sym("res"); }
  auto n32 = [&](int o) { return neo[o] | neo[o + 1] << 8 | neo[o + 2] << 16 | (unsigned)neo[o + 3] << 24; }; size_t at = 4096; auto part = [&](size_t n) { std::vector<u8> b(neo.begin() + at, neo.begin() + at + n); at += n; return b; };
  pakSystem = std::make_shared<vfs::directory>(); pakCart = std::make_shared<vfs::directory>(); pakCard = std::make_shared<vfs::directory>(); pakCart->setAttribute("title", "MAGPIE"); pakCart->setAttribute("board", "rom");
  add(pakSystem, "bios.rom", bios, true); add(pakSystem, "static.rom", std::vector<u8>(131072)); add(pakCart, "program.rom", part(n32(4)), true); add(pakCart, "static.rom", part(n32(8))); add(pakCart, "music.rom", part(n32(12))); add(pakCart, "voice-a.rom", part(n32(16))); add(pakCart, "character.rom", part(n32(24)));
  platform = &plat; Node::System root; if (!load(root, mvs ? "[SNK] Neo Geo MVS" : "[SNK] Neo Geo AES")) { puts("load?"); return 1; }
  for (auto &port : root->find<Node::Port>()) { string n = port->name(); if (n == "Cartridge Slot") { port->allocate(); port->connect(); } else if (n == "Controller Port 1") { port->allocate("Arcade Stick"); port->connect(); } }
  root->power(); auto run = [&](int n) { while (n--) root->run(); };
  for (; i < c; i++) { char *o = v[i]; if (!strcmp(o, "f")) run(atoi(v[++i])); else if (!strcmp(o, "k")) { static const char bn[] = "UDLRABCDSE"; keys = 0; for (char *p = v[++i]; *p; p++) keys |= 1 << (strchr(bn, *p) - bn); run(atoi(v[++i])); keys = 0; run(4); }
    else if (!strcmp(o, "s")) { run(2); FILE *f = fopen(v[++i], "wb"); for (int y = 16; y < 240; y++) for (int x = 0; x < 320; x++) { unsigned p = pic[y * 320 + x]; fputc(p >> 16, f); fputc(p >> 8, f); fputc(p, f); } fclose(f); }
    else if (!strcmp(o, "w")) printf("%u\n", rw(sym(v[++i]))); else if (!strcmp(o, "l")) printf("%u\n", rl(sym(v[++i]))); else if (!strcmp(o, "clocks")) printf("%llu clocks, %ld frames\n", ares_clk, frames_);
    else if (!strcmp(o, "u")) { unsigned a = sym(v[++i]); unsigned x = atoi(v[++i]); int m = atoi(v[++i]); while (m-- && (a & 1 ? rw(a - 1) & 255 : rw(a) >> 8) != x) run(1); if (m < 0) puts("until: no"); } }
  fflush(stdout); _exit(0); }
