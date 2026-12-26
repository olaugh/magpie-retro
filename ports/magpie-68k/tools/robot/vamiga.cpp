// The robot's hands in vAmiga: an Amiga 500 without a window, one frame after the other on this thread, as fast as it goes.
// varobot [--rom f --ext f] [--chip KB] [--slow KB] [--fast KB] [--ntsc] [--turbo] [--df0 disk.adf] [--save out.adf] script
#include "vaconfig.h"
#include "VAmiga.h"
#include "Emulator.h"
#include "Amiga.h"
#include "Images/ADF/ADFFile.h"
#include "FloppyDisk.h"
#include "Texture.h"
#include "robot.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
using namespace vamiga;
static Emulator *emu; static Amiga *am; static int quitcode = -1; static std::vector<uint8_t> prev, now; static bool ntsc;
static const int W = HPIXELS, H = VPIXELS;      // hires pixels
extern "C" { const int rh_amiga = 1; extern const uint32_t rh_ram[][2] = {{0x400, 0x200000}, {0x200000, 0xA00000}, {0xC00000, 0xD80000}, {0, 0}}; }
extern "C" int rh_read(uint32_t a) { auto s = am->mem.cpuMemSrc[(a >> 16) & 0xFF]; switch (s) { case MemSrc::CHIP: case MemSrc::CHIP_MIRROR: case MemSrc::FAST: case MemSrc::SLOW: case MemSrc::SLOW_MIRROR: case MemSrc::ROM: case MemSrc::ROM_MIRROR: case MemSrc::EXT: return am->mem.spypeek8<Accessor::CPU>(a); default: return -1; } }
extern "C" void rh_write(uint32_t a, uint8_t v) { am->mem.patch(a, v); }
extern "C" void rh_key(int code, int down) { if (down) am->keyboard.press(KeyCode(code)); else am->keyboard.release(KeyCode(code)); }
extern "C" void rh_mouse(int dx, int dy) { am->controlPort1.mouse.setDxDy(dx, dy); }
extern "C" void rh_button(int right, int down) { if (right) am->controlPort1.mouse.setRightButton(down); else am->controlPort1.mouse.setLeftButton(down); }
extern "C" int64_t rh_clock(void) { return am->cpu.getCpuClock(); }
extern "C" double rh_hz(void) { return ntsc ? 7159090 : 7093790; }
extern "C" void rh_quit(int code) { quitcode = code; }
// the visible lines in hires pixels, each line twice, or both fields of an interlaced picture; ROBOT_CROP=x,y,w,h in hires pixels and (single) lines
static void grab(std::vector<uint8_t> &v, int back) { auto &t = am->denise.pixelEngine.getStableBuffer(back); auto *p = reinterpret_cast<const uint32_t *>(t.pixels.ptr); v.resize(W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { uint32_t c = p[y * 2 * HPIXELS + 2 * x]; uint8_t *o = &v[(y * W + x) * 3]; o[0] = c; o[1] = c >> 8; o[2] = c >> 16; } }
extern "C" void rh_shot(const char *path) { int cx = 186, cy = 44, cw = 640, ch = ntsc ? 200 : 256; if (getenv("ROBOT_CROP")) sscanf(getenv("ROBOT_CROP"), "%d,%d,%d,%d", &cx, &cy, &cw, &ch); auto &t = am->denise.pixelEngine.getStableBuffer(); bool lace = t.lof != t.prevlof;      // long and short fields in turn
  int m = lace ? 2 : 1; std::vector<uint8_t> o(cw * ch * m * 3); grab(now, 0); if (lace) grab(prev, -1); const uint8_t *f[2] = {now.data(), now.data()}; if (lace) f[t.lof ? 1 : 0] = prev.data();
  for (int y = 0; y < ch * m; y++) memcpy(&o[y * cw * 3], f[lace ? y & 1 : 0] + ((y / m + cy) * W + cx) * 3, cw * 3); robot_png(path, cw, ch * m, o.data()); }
int main(int argc, char **argv) { std::string rom, ext, df0, save, script; int chip = 512, slow = 512, fast = 0; bool turbo = false; const char *r = getenv("AROS_ROM"), *x = getenv("AROS_EXT"); if (r) rom = r; if (x) ext = x;
  for (int i = 1; i < argc; i++) { std::string a = argv[i]; auto nx = [&]() { return std::string(++i < argc ? argv[i] : ""); }; if (a == "--rom") rom = nx(); else if (a == "--ext") ext = nx(); else if (a == "--df0") df0 = nx(); else if (a == "--save") save = nx(); else if (a == "--chip") chip = atoi(nx().c_str()); else if (a == "--slow") slow = atoi(nx().c_str()); else if (a == "--fast") fast = atoi(nx().c_str()); else if (a == "--ntsc") ntsc = true; else if (a == "--turbo") turbo = true; else script = a; }
  if (script.empty() || robot_load(script.c_str())) return 1;
  try { static Emulator e; emu = &e; am = &e.main; e.initialize(); e.set(ModelPreset::A500);
    e.set(Opt::AMIGA_VIDEO_FORMAT, i64(ntsc ? TV::NTSC : TV::PAL)); if (chip > 512) e.set(Opt::AGNUS_REVISION, i64(AgnusRevision::ECS_1MB)); e.set(Opt::MEM_CHIP_RAM, chip); e.set(Opt::MEM_SLOW_RAM, slow); e.set(Opt::MEM_FAST_RAM, fast); e.set(Opt::MON_PALETTE, i64(Palette::RGB)); if (turbo) e.set(Opt::DC_SPEED, -1);
    e.set(Opt::HOST_TEX_FORMAT, i64(utl::TexelFormat::ABGR)); am->mem.loadRom(std::filesystem::path(rom)); if (!ext.empty()) { am->mem.loadExt(std::filesystem::path(ext)); e.set(Opt::MEM_EXT_START, 0xE0); }
    am->df0.setFlag(DiskFlags::MODIFIED, false); am->powerOn(); am->run(); if (!df0.empty()) am->df0.swapDisk(std::filesystem::path(df0));
    while (quitcode < 0) { for (;;) { if (robot_stepping) robot_step(am->cpu.getPC0()); am->cpu.execute(); if (am->flags) { bool end = am->flags & RL::SYNC_THREAD; am->flags = 0; if (end) break; } }
      robot_frame(); }
    if (!save.empty()) { std::filesystem::remove(save); am->df0.writeToFile(save); }
  } catch (std::exception &e) { fprintf(stderr, "varobot: %s\n", e.what()); return 1; }
  fflush(stdout); _exit(quitcode); }
