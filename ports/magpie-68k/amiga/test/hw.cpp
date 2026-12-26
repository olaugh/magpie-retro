// An Amiga 500 in vAmiga without a window, for the referee: what tools/robot/vamiga.cpp does, but the referee calls it frame by frame
#include "vaconfig.h"
#include "VAmiga.h"
#include "Emulator.h"
#include "Amiga.h"
#include "Images/ADF/ADFFile.h"
#include "FloppyDisk.h"
#include "Texture.h"
#include "robot.h"
#include "hw.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
using namespace vamiga;
static Amiga *am; static std::vector<uint8_t> prev, now; static bool ntsc; static const int W = HPIXELS, H = VPIXELS; long hw_frames; int robot_stepping;
extern "C" { const int rh_amiga = 1; extern const uint32_t rh_ram[][2] = {{0x400, 0x200000}, {0x200000, 0xA00000}, {0xC00000, 0xD80000}, {0, 0}}; }
extern "C" int rh_read(uint32_t a) { auto s = am->mem.cpuMemSrc[(a >> 16) & 0xFF]; switch (s) { case MemSrc::CHIP: case MemSrc::CHIP_MIRROR: case MemSrc::FAST: case MemSrc::SLOW: case MemSrc::SLOW_MIRROR: case MemSrc::ROM: case MemSrc::ROM_MIRROR: case MemSrc::EXT: return am->mem.spypeek8<Accessor::CPU>(a); default: return -1; } }
extern "C" void rh_write(uint32_t a, uint8_t v) { am->mem.patch(a, v); }
extern "C" void rh_key(int code, int down) { if (down) am->keyboard.press(KeyCode(code)); else am->keyboard.release(KeyCode(code)); }
extern "C" void rh_mouse(int dx, int dy) { am->controlPort1.mouse.setDxDy(dx, dy); }
extern "C" void rh_button(int right, int down) { if (right) am->controlPort1.mouse.setRightButton(down); else am->controlPort1.mouse.setLeftButton(down); }
extern "C" int64_t rh_clock(void) { return am->cpu.getCpuClock(); }
static void grab(std::vector<uint8_t> &v, int back) { auto &t = am->denise.pixelEngine.getStableBuffer(back); auto *p = reinterpret_cast<const uint32_t *>(t.pixels.ptr); v.resize(W * H * 3); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { uint32_t c = p[y * 2 * HPIXELS + 2 * x]; uint8_t *o = &v[(y * W + x) * 3]; o[0] = c; o[1] = c >> 8; o[2] = c >> 16; } }
extern "C" void rh_shot(const char *path) { int cx = 186, cy = 44, cw = 640, ch = ntsc ? 200 : 256; auto &t = am->denise.pixelEngine.getStableBuffer(); bool lace = t.lof != t.prevlof; int m = lace ? 2 : 1; std::vector<uint8_t> o(cw * ch * m * 3); grab(now, 0); if (lace) grab(prev, -1); const uint8_t *f[2] = {now.data(), now.data()}; if (lace) f[t.lof ? 1 : 0] = prev.data();
  for (int y = 0; y < ch * m; y++) memcpy(&o[y * cw * 3], f[lace ? y & 1 : 0] + ((y / m + cy) * W + cx) * 3, cw * 3); robot_png(path, cw, ch * m, o.data()); }
extern "C" void hw_frame(void) { for (;;) { am->cpu.execute(); if (am->flags) { bool end = am->flags & RL::SYNC_THREAD; am->flags = 0; if (end) break; } } hw_frames++; }
extern "C" unsigned hw_pc(void) { return am->cpu.getPC0(); }
extern "C" void hw_save(const char *f) { std::filesystem::remove(f); am->df0.writeToFile(f); }
extern "C" void hw_disk(const char *f) { try { am->df0.setFlag(DiskFlags::MODIFIED, false); am->df0.swapDisk(std::filesystem::path(f)); } catch (std::exception &e) { printf("swap: %s\n", e.what()); } }
extern "C" int hw_start(const char *rom, const char *ext, const char *df0, int chip, int slow, int fast, int nts) { ntsc = nts;
  try { static Emulator e; am = &e.main; e.initialize(); e.set(ModelPreset::A500);
    e.set(Opt::AMIGA_VIDEO_FORMAT, i64(ntsc ? TV::NTSC : TV::PAL)); if (chip > 512) e.set(Opt::AGNUS_REVISION, i64(AgnusRevision::ECS_1MB)); e.set(Opt::MEM_CHIP_RAM, chip); e.set(Opt::MEM_SLOW_RAM, slow); e.set(Opt::MEM_FAST_RAM, fast); e.set(Opt::MON_PALETTE, i64(Palette::RGB)); if (getenv("TURBO")) e.set(Opt::DC_SPEED, -1);
    e.set(Opt::HOST_TEX_FORMAT, i64(utl::TexelFormat::ABGR)); am->mem.loadRom(std::filesystem::path(rom)); am->mem.loadExt(std::filesystem::path(ext)); e.set(Opt::MEM_EXT_START, 0xE0);
    if (getenv("DF1")) e.set(Opt::DRIVE_CONNECT, true, { 1 }); am->df0.setFlag(DiskFlags::MODIFIED, false); am->powerOn(); am->run(); am->df0.swapDisk(std::filesystem::path(df0)); if (getenv("DF1")) am->df1.swapDisk(std::filesystem::path(getenv("DF1"))); if (getenv("PROTECT")) am->df0.setFlag(DiskFlags::PROTECTED, true); } catch (std::exception &e) { fprintf(stderr, "hw: %s\n", e.what()); return 0; } return 1; }

extern "C" void hw_prot(int on) { am->df0.setFlag(DiskFlags::PROTECTED, on); }
extern "C" void hw_eject(void) { am->df0.ejectDisk(); }
