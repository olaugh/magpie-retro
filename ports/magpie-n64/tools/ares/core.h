/* ares' Nintendo 64 without its windows, for the test program (n64.cpp) and the window (play.cpp). It starts in the state the console's own start leaves behind, as libdragon's
   boot/README.md and the n64brew wiki describe it: the cartridge's first 4 KB in the RSP's data memory, the registers that code expects, the PC in it. No file of Nintendo's is read:
   buttons and saves go through ares' own C++ PIF. Memory sizes, the drawing (paraLLEl-RDP on Vulkan) and the clock are ares' */
#include <n64/n64.hpp>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <mutex>
using namespace ares; using namespace ares::Nintendo64;
extern "C" { unsigned long long ares_clk, ares_loaduse, *ares_prof, *ares_profn; }
struct Pads { unsigned keys = 0; int x = 0, y = 0; };
static Pads pads; static unsigned pw, ph; static std::vector<u32> pic(640 * 580); static std::mutex picm; static long pics; static std::string console, line_; static bool quiet;
static std::shared_ptr<vfs::directory> pakSystem, pakCart; static const char *savename;
static const char *const bnames[] = {"up", "down", "left", "right", "a", "b", "cu", "cd", "cl", "cr", "l", "r", "z", "start"};
struct P : ares::Platform {
  auto pak(Node::Object n) -> std::shared_ptr<vfs::directory> override { return n->name() == "Nintendo 64 Cartridge" ? pakCart : pakSystem; }
  auto log(Node::Debugger::Tracer::Tracer, string_view m) -> void override { for (u32 i = 0; i < m.size(); i++) { char c = m[i]; console += c; if (c == '\n') { if (!quiet) { fputs(line_.c_str(), stdout); fputc('\n', stdout); } line_.clear(); } else line_ += c; } }
  auto video(Node::Video::Screen, const u32 *d, u32 pitch, u32 w, u32 h) -> void override { std::lock_guard<std::mutex> l(picm); pw = w; ph = h; if (w * h > pic.size()) return; for (u32 y = 0; y < h; y++) memcpy(&pic[y * w], (const u8 *)d + y * pitch, w * 4); pics++; }
  auto input(Node::Input::Input n) -> void override { static const char *nm[] = {"Up", "Down", "Left", "Right", "A", "B", "C-Up", "C-Down", "C-Left", "C-Right", "L", "R", "Z", "Start"};
    if (n->parent().lock() && 0) return;
    if (auto b = n->cast<Node::Input::Button>()) { b->setValue(0); for (int i = 0; i < 14; i++) if (n->name() == nm[i]) b->setValue(pads.keys >> i & 1); }
    else if (auto a = n->cast<Node::Input::Axis>()) { if (n->name() == "X-Axis") a->setValue(pads.x * 32767 / 85); if (n->name() == "Y-Axis") a->setValue(-pads.y * 32767 / 85); } }
} plat;
static std::vector<u8> rd(const char *f) { FILE *i = fopen(f, "rb"); std::vector<u8> b; if (!i) return b; int c; static u8 q[1 << 16]; while ((c = fread(q, 1, sizeof q, i)) > 0) b.insert(b.end(), q, q + c); fclose(i); return b; }
static Node::System root;
static void save_out() { if (!savename) return; std::vector<u8> t(32768); for (u32 i = 0; i < t.size(); i++) t[i] = cartridge.ram.read<Byte>(i); std::string n = std::string(savename) + ".new"; FILE *f = fopen(n.c_str(), "wb"); if (f) { fwrite(t.data(), 1, t.size(), f); fclose(f); rename(n.c_str(), savename); } }
static void at_boot(const std::vector<u8> &rom) {       /* what the PIF and its two start programs leave behind for a 6102 cartridge */
  pif.state = PIF::Run; pif.io.romLockout = 1; pif.io.resetEnabled = 1; for (u32 i = 0; i < 4096; i++) rsp.dmem.write<Byte>(i, rom[i]);
  auto r = [&](int n, u64 v) { cpu.ipu.r[n].u64 = v; }; r(19, 0); r(20, 1); r(21, 0); r(22, 0x3F); r(23, 0); r(29, 0xFFFFFFFFA4001FF0ull); r(11, 0xFFFFFFFFA4000040ull); r(31, 0xFFFFFFFFA4001550ull);
  auto h = [&](int o) { return rom[o]; }; pi.bsd1.latency = h(3); pi.bsd1.pulseWidth = h(2); pi.bsd1.pageSize = h(1) & 15; pi.bsd1.releaseDuration = h(1) >> 4 & 3;
  cpu.pipeline.setPc(0xFFFFFFFFA4000040ull); }
static bool start(const char *romname, bool big, bool vk, bool recompile) { auto rom = rd(romname); if (rom.size() < 8192) { fprintf(stderr, "no cartridge: %s\n", romname); return false; }
  pakSystem = std::make_shared<vfs::directory>(); pakCart = std::make_shared<vfs::directory>(); pakCart->setAttribute("title", "MAGPIE"); pakCart->setAttribute("region", "NTSC"); pakCart->setAttribute("cic", "CIC-NUS-6102");
  pakCart->append("program.rom", std::span<const u8>(rom.data(), rom.size())); std::vector<u8> sv; if (savename) sv = rd(savename); sv.resize(32768); pakCart->append("save.ram", std::span<const u8>(sv.data(), sv.size()));
  platform = &plat; option("Enable GPU acceleration", vk ? "true" : "false"); option("Quality", "SD"); option("Weave Deinterlacing", "true"); option("Recompiler", recompile ? "true" : "false"); option("Deterministic Entropy", "true"); option("Homebrew Mode", "false"); option("Expansion Pak", big ? "true" : "false");
  if (!load(root, "[Nintendo] Nintendo 64 (NTSC)")) { fprintf(stderr, "load?\n"); return false; }
  for (auto &port : root->find<Node::Port>()) { string n = port->name(); if (n == "Cartridge Slot") { port->allocate(); port->connect(); } else if (n == "Controller Port 1") { port->allocate("Gamepad"); port->connect(); } }
  for (auto &t : root->find<Node::Debugger::Tracer::Notification>()) if (t->name() == "ISViewer") t->setTerminal(true);
  root->power(false); vulkan.load(ares::Nintendo64::system.node); ares::Nintendo64::system._vulkanNeedsLoad = false; if (!rdram.hidden.data) rdram.hidden.data = (u8 *)calloc(1, 8 << 20);      /* the ninth bits: without Vulkan ares has no room for them and writes to 0 */
  at_boot(rom); return true; }
