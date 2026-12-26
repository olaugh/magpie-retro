// The GameCube without a window, for the tests: buttons in, pictures and text out. It takes the place of Dolphin's DolphinNoGUI/MainNoGUI.cpp in a copy of its sources (tools/mkemu.sh). GPL-2.0-or-later, as Dolphin.
//   emu GAME [-sav DIR] [-user DIR] [-i | -c] [-v sw|metal|null] [-rtc N] script ..
// -i: the interpreter, -c: the same with the model of the processor's time (cost.h). Without: the recompiler, which counts a cycle an instruction. Script: f N run N fields (a sixtieth of a second each); k BUTTON N press it for so many, then as many without; d BUTTON, u BUTTON down, up;
// S X Y the stick, -100 to 100, C X Y the other; s FILE.ppm the picture; q ends (so does the script's end); m NAME ADDRESS BYTES: what is in memory there; w TEXT N: run until the program has written a line that begins with TEXT, at most N fields. The program's text goes to the standard output
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>
#include <unistd.h>
#include "Common/Config/Config.h"
#include "Common/Event.h"
#include "Core/Boot/Boot.h"
#include "Core/BootManager.h"
#include "Core/Config/GraphicsSettings.h"
#include "Core/Config/MainSettings.h"
#include "Core/Core.h"
#include "Common/WindowSystemInfo.h"
#include "Core/HW/EXI/EXI.h"
#include "Core/HW/EXI/EXI_Device.h"
#include "Core/HW/Memmap.h"
#include "Core/HW/VideoInterface.h"
#include "Core/Host.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/System.h"
#include "InputCommon/GCPadStatus.h"
#include "UICommon/UICommon.h"
#include "VideoCommon/VideoEvents.h"
std::vector<std::string> Host_GetPreferredLocales() { return {}; }
void Host_PPCSymbolsChanged() {}
void Host_PPCBreakpointsChanged() {}
bool Host_UIBlocksControllerState() { return false; }
void Host_Message(HostMessageID) {}
void Host_UpdateTitle(const std::string&) {}
void Host_UpdateDisasmDialog() {}
void Host_JitCacheInvalidation() {}
void Host_JitProfileDataWiped() {}
void Host_RequestRenderWindowSize(int, int) {}
bool Host_RendererHasFocus() { return true; }
bool Host_RendererHasFullFocus() { return true; }
bool Host_RendererIsFullscreen() { return false; }
bool Host_TASInputHasFocus() { return false; }
void Host_YieldToUI() {}
void Host_TitleChanged() {}
void Host_UpdateDiscordClientID(const std::string&) {}
bool Host_UpdateDiscordPresenceRaw(const std::string&, const std::string&, const std::string&, const std::string&, const std::string&, const std::string&, const int64_t, const int64_t, const int, const int) { return false; }
std::unique_ptr<GBAHostInterface> Host_CreateGBAHost(std::weak_ptr<HW::GBA::Core>) { return nullptr; }
extern bool (*g_script_pad)(int, GCPadStatus*); extern void (*g_text_port)(Core::System&, u32); extern bool g_gekko_cost; extern void (*g_cost_print)();
static std::vector<std::string> S; static size_t at; static long left_, until; static std::string waitfor; static bool waiting, over; static std::atomic<bool> finished; static GCPadStatus pad; static u16 pressed; static long fields, prs; static std::string line;
static bool script_pad(int n, GCPadStatus* p) { *p = pad; p->button &= 0x1F7F; if (pad.button & 0x2000) p->substickY = 228; if (pad.button & 0x4000) p->substickY = 28; if (pad.button & 0x8000) p->substickX = 28; if (pad.button & 0x80) p->substickX = 228; if (n) { *p = GCPadStatus{}; p->isConnected = false; return true; } p->button |= PAD_USE_ORIGIN; p->triggerLeft = p->button & PAD_TRIGGER_L ? 255 : 0; p->triggerRight = p->button & PAD_TRIGGER_R ? 255 : 0; if (p->button & PAD_BUTTON_A) p->analogA = 255; return true; }
static void text(Core::System& s, u32 a) { auto& m = s.GetMemory(); for (;; a++) { char c = m.Read_U8(a & 0x3FFFFFFF); if (!c) break; line += c; if (c == '\n') { fputs(line.c_str(), stdout); if (waiting && line.compare(0, waitfor.size(), waitfor) == 0) { waiting = false; left_ = 0; } line.clear(); } } }
static u16 button(const std::string& b) { static const struct { const char* n; u16 v; } t[] = {{"left", 1}, {"right", 2}, {"down", 4}, {"up", 8}, {"z", 16}, {"r", 32}, {"l", 64}, {"a", 256}, {"b", 512}, {"x", 1024}, {"y", 2048}, {"start", 4096}, {"cu", 0x2000}, {"cd", 0x4000}, {"cl", 0x8000}, {"cr", 0x80}}; for (auto& x : t) if (b == x.n) return x.v; fprintf(stderr, "no button %s\n", b.c_str()); exit(2); }
static int clip(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)(v + .5); }
// what the television gets, from the picture memory: both halves of an interlaced picture
static void picture(Core::System& s, const char* f) { auto& v = s.GetVideoInterface(); auto& m = s.GetMemory(); u32 pc = s.GetMMU().Read<u16>(0xCC002048), stride = (pc & 255) * 32, w = (pc >> 8 & 127) * 16, acv = s.GetMMU().Read<u16>(0xCC002000) >> 4, top = v.GetXFBAddressTop(), bot = v.GetXFBAddressBottom(); bool inter = !(s.GetMMU().Read<u16>(0xCC002002) & 4) && bot && bot != top; int h = inter ? acv * 2 : acv; FILE* o = fopen(f, "wb"); if (!o) return; fprintf(o, "P6 %d %d 255\n", w, h);
  for (int y = 0; y < h; y++) { u32 a = inter ? (y & 1 ? bot : top) + (y >> 1) * stride : top + y * stride; for (u32 x = 0; x < w; x += 2, a += 4) { u32 q = top ? m.Read_U32(a & 0x1FFFFFF) : 0x10801080; double cb = (int)(q >> 16 & 255) - 128, cr = (int)(q & 255) - 128; for (int k = 0; k < 2; k++) { double Y = 1.164 * ((int)(k ? q >> 8 & 255 : q >> 24) - 16); u8 c[3] = {(u8)clip(Y + 1.596 * cr), (u8)clip(Y - .813 * cr - .391 * cb), (u8)clip(Y + 2.018 * cb)}; fwrite(c, 1, 3, o); } } } fclose(o); }
static void field(Core::System& s) { fields++; if (over) return; if (left_ > 0 && --left_ > 0) return;
  if (waiting) { waiting = false; printf("## not seen: %s\n", waitfor.c_str()); } if (prs == 2) { pad.button &= ~pressed; prs = 1; left_ = until; return; } prs = 0;
  while (at < S.size()) { std::string c = S[at++]; auto arg = [&]() { return at < S.size() ? S[at++] : std::string("0"); };
    if (c == "f") { left_ = atol(arg().c_str()); if (left_ > 0) return; } else if (c == "k") { pressed = button(arg()); until = left_ = atol(arg().c_str()); pad.button |= pressed; prs = 2; return; } else if (c == "d") pad.button |= button(arg()); else if (c == "u") pad.button &= ~button(arg());
    else if (c == "S") { pad.stickX = 128 + atoi(arg().c_str()); pad.stickY = 128 + atoi(arg().c_str()); } else if (c == "C") { pad.substickX = 128 + atoi(arg().c_str()); pad.substickY = 128 + atoi(arg().c_str()); } else if (c == "s") picture(s, arg().c_str()); else if (c == "w") { waitfor = arg(); left_ = atol(arg().c_str()); waiting = true; return; } else if (c == "m") { std::string n = arg(); u32 a = strtoul(arg().c_str(), 0, 16) & 0x1FFFFFF, k = atoi(arg().c_str()); printf("%s:", n.c_str()); for (u32 i = 0; i < k; i++) printf(i & 3 ? "%02x" : " %02x", s.GetMemory().Read_U8(a + i)); printf("\n"); } else if (c == "t") printf("## field %ld\n", fields); else if (c == "q") break; else { fprintf(stderr, "what is %s?\n", c.c_str()); break; } }
  over = true; finished = true; while (Core::GetState(s) == Core::State::Running) std::this_thread::sleep_for(std::chrono::milliseconds(1)); }      /* the console stands still from here on: the card keeps what it has now */
int main(int c, char** v) { std::string sav, user, vid = "metal"; int i = 2, core = 4; bool cost = false; u32 rtc = 0x3B9ACA00; if (c < 2) return 1; for (; i < c && v[i][0] == '-'; i++) { std::string a = v[i]; if (a == "-sav") sav = v[++i]; else if (a == "-user") user = v[++i]; else if (a == "-i") core = 0; else if (a == "-c") { core = 0; cost = true; } else if (a == "-v") vid = v[++i]; else if (a == "-rtc") rtc = atol(v[++i]); } for (; i < c; i++) S.push_back(v[i]);
  static char tmp[600]; snprintf(tmp, sizeof tmp, "%s/gcemuXXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"); bool own = user.empty(); if (own) user = mkdtemp(tmp); setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
  UICommon::SetUserDirectory(user); UICommon::Init(); g_script_pad = script_pad; g_text_port = text; g_gekko_cost = cost;
  using namespace Config; auto set = [](const auto& k, auto x) { SetBase(k, x); };
  set(MAIN_CPU_CORE, (PowerPC::CPUCore)core); set(MAIN_CPU_THREAD, false); set(MAIN_SKIP_IPL, true); set(MAIN_EMULATION_SPEED, 0.f); set(MAIN_AUDIO_BACKEND, std::string("No Audio Output")); set(MAIN_GFX_BACKEND, std::string(vid == "sw" ? "Software Renderer" : vid == "null" ? "Null" : "Metal")); set(MAIN_CUSTOM_RTC_ENABLE, true); set(MAIN_CUSTOM_RTC_VALUE, rtc);
  set(GFX_HACK_SKIP_XFB_COPY_TO_RAM, false); set(GFX_HACK_SKIP_EFB_COPY_TO_RAM, false); set(GFX_HACK_DEFER_EFB_COPIES, false); set(GFX_HACK_EARLY_XFB_OUTPUT, false); set(GFX_SAFE_TEXTURE_CACHE_COLOR_SAMPLES, 0);
  if (sav.empty()) { set(MAIN_SLOT_A, ExpansionInterface::EXIDeviceType::None); } else { set(MAIN_SLOT_A, ExpansionInterface::EXIDeviceType::MemoryCard); set(MAIN_MEMCARD_A_PATH, std::filesystem::absolute(sav).string()); } set(MAIN_SLOT_B, ExpansionInterface::EXIDeviceType::None);
  WindowSystemInfo w; w.type = WindowSystemType::Headless; UICommon::InitControllers(w); auto& sys = Core::System::GetInstance(); auto hook = sys.GetVideoEvents().vi_end_field_event.Register([&] { field(sys); });
  if (!BootManager::BootCore(sys, BootParameters::GenerateFromFile(std::string(v[1])), w)) { fprintf(stderr, "it does not start\n"); return 1; }
  while (!finished && Core::GetState(sys) != Core::State::Uninitialized) { Core::HostDispatchJobs(sys); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  if (g_cost_print && cost) g_cost_print(); Core::Stop(sys); Core::Shutdown(sys); UICommon::ShutdownControllers(); UICommon::Shutdown(); if (own) std::filesystem::remove_all(user); return 0; }
