// The Wii without a window, for the tests: a remote, buttons and keys in, pictures and text out. It takes the place of Dolphin's DolphinNoGUI/MainNoGUI.cpp in a copy of its sources (tools/mkemu.sh). GPL-2.0-or-later, as Dolphin.
//   wiiemu PROGRAM.dol [-sd IMAGE] [-user DIR] [-i | -c] [-v sw|metal|null] [-rtc N] [-43] [-int] [-pal] [-kbd] [-norem] [-low] [-pad] script ..
// -i: the interpreter, -c: the same with the model of the processor's time (cost.h). Without: the recompiler, which counts a cycle an instruction. -43: the console's menu says 4:3 (else 16:9); -int: a cable that carries no whole pictures; -norem: no remote is near; -low: the sensor bar is below the television; -pad: a GameCube pad is plugged in. Script:
// f N run N fields (a sixtieth of a second each); s FILE.ppm the picture; q ends (so does the script's end); w TEXT N: run until the program has written a line that begins with TEXT, at most N fields; m NAME ADDRESS BYTES: what is in memory there; t the field's number
// the remote: p X Y points at that place of the picture, in thousandths; g X Y N goes there in N fields; h does not point; r DEGREES how it is turned; l X Y Z the pull of the earth in hundredths while it does not point; k BUTTON N press it for so many, then as many without; d BUTTON, u BUTTON down, up; on N, off N a remote comes, goes; e none|nunchuk|classic; bat PERCENT
// with e: names of what is plugged in, ea eb ex ey el er ezl ezr e+ e- ehome eup .. (Classic), ec ez (Nunchuk); S X Y its stick, -100 to 100, C X Y the other. A GameCube pad's: ga gb gx gy gz gl gr gstart gup .. gcu ..; G X Y its stick
// y USAGE N a key of the keyboard; power, reset: the console's own buttons; cut N: the SD card takes N more bytes and then nothing; sd: how much was written
// The program's text goes to the standard output; a line that begins with @ is for the emulator: the robot's hand (wii/robot.c)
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
#include "Core/Config/SYSCONFSettings.h"
#include "Core/Config/WiimoteSettings.h"
#include "Core/HW/ProcessorInterface.h"
#include "Core/HW/Wiimote.h"
#include "remote.h"
extern long long g_sd_left, g_sd_written;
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
static std::vector<std::string> S; static size_t at; static long left_, until; static std::string waitfor; static bool waiting, over, haspad; static std::atomic<bool> finished; static GCPadStatus pad; static std::string pressed; static long fields, prs; static std::string line;
static float gx0, gy0, gx1, gy1; static long gn, gi;
static bool script_pad(int n, GCPadStatus* p) { if (n || !haspad) { *p = GCPadStatus{}; p->isConnected = false; return true; } *p = pad; p->button &= 0x1F7F; if (pad.button & 0x2000) p->substickY = 228; if (pad.button & 0x4000) p->substickY = 28; if (pad.button & 0x8000) p->substickX = 28; if (pad.button & 0x80) p->substickX = 228; p->button |= PAD_USE_ORIGIN; p->triggerLeft = p->button & PAD_TRIGGER_L ? 255 : 0; p->triggerRight = p->button & PAD_TRIGGER_R ? 255 : 0; if (p->button & PAD_BUTTON_A) p->analogA = 255; return true; }
static void press(const std::string& b, bool on) { static const struct { const char* n; u16 v; } pads[] = {{"left", 1}, {"right", 2}, {"down", 4}, {"up", 8}, {"z", 16}, {"r", 32}, {"l", 64}, {"a", 256}, {"b", 512}, {"x", 1024}, {"y", 2048}, {"start", 4096}, {"cu", 0x2000}, {"cd", 0x4000}, {"cl", 0x8000}, {"cr", 0x80}}, rem[] = {{"left", 0x100}, {"right", 0x200}, {"down", 0x400}, {"up", 0x800}, {"+", 0x1000}, {"2", 1}, {"1", 2}, {"b", 4}, {"a", 8}, {"-", 16}, {"home", 0x80}}, exts[] = {{"right", 0x8000}, {"down", 0x4000}, {"l", 0x2000}, {"-", 0x1000}, {"home", 0x800}, {"+", 0x400}, {"r", 0x200}, {"zl", 0x80}, {"b", 0x40}, {"y", 0x20}, {"a", 0x10}, {"x", 8}, {"zr", 4}, {"left", 2}, {"up", 1}};
  auto put = [&](auto& t, const char* n, auto& to) { for (auto& x : t) if (!strcmp(n, x.n)) { if (on) to |= x.v; else to &= ~x.v; return true; } return false; }; if (put(rem, b.c_str(), hands[0].keys)) return; if (hands[0].ext == 1 && (b == "ec" || b == "ez")) { u16 v = b == "ez" ? 1 : 2; if (on) hands[0].ekeys |= v; else hands[0].ekeys &= ~v; return; } if (b[0] == 'e' && put(exts, b.c_str() + 1, hands[0].ekeys)) return; if (b[0] == 'g' && put(pads, b.c_str() + 1, pad.button)) return; fprintf(stderr, "no button %s\n", b.c_str()); exit(2); }
static void hid(int k, bool on) { if (on) g_script_keys[k >> 6] |= 1ull << (k & 63); else g_script_keys[k >> 6] &= ~(1ull << (k & 63)); }
static void order(const std::string& l) { int a = 0, x = 0, y = 0, r = 0; Hand& h = hands[0]; if (sscanf(l.c_str(), "@R %x %d %d %d", &a, &x, &y, &r) == 4) { h.keys = a; h.sees = x >= 0; if (h.sees) { h.x = x * .0001f; h.y = y * .0001f; } h.roll = r; } else if (sscanf(l.c_str(), "@E %d %x %d %d", &a, &x, &y, &r) == 4) { h.ext = a; h.ekeys = x; h.cx = y * .01f; h.cy = r * .01f; } else if (sscanf(l.c_str(), "@L %d %d %d", &a, &x, &y) == 3) { h.sees = false; h.lx = a * .01f; h.ly = x * .01f; h.lz = y * .01f; } }
static void text(Core::System& s, u32 a) { auto& m = s.GetMemory(); for (;; a++) { char c = m.Read_U8(a & 0x3FFFFFFF); if (!c) break; line += c; if (c == '\n') { if (line[0] == '@') { order(line); line.clear(); continue; } fputs(line.c_str(), stdout); if (waiting && line.compare(0, waitfor.size(), waitfor) == 0) { waiting = false; left_ = 0; } line.clear(); } } }
static int clip(double v) { return v < 0 ? 0 : v > 255 ? 255 : (int)(v + .5); }
// what the television gets, from the picture memory: both halves of an interlaced picture
static void picture(Core::System& s, const char* f) { auto& v = s.GetVideoInterface(); auto& m = s.GetMemory(); u32 pc = s.GetMMU().Read<u16>(0xCC002048), stride = (pc & 255) * 32, w = (pc >> 8 & 127) * 16, acv = s.GetMMU().Read<u16>(0xCC002000) >> 4, top = v.GetXFBAddressTop(), bot = v.GetXFBAddressBottom(); bool inter = !(s.GetMMU().Read<u16>(0xCC002002) & 4) && bot && bot != top; int h = inter ? acv * 2 : acv; { u32 hsw = s.GetMMU().Read<u16>(0xCC002070) & 0x3FF; if (hsw && !(s.GetMMU().Read<u16>(0xCC00204A) & 0x1000)) w = hsw; } FILE* o = fopen(f, "wb"); if (!o) return; fprintf(o, "P6 %d %d 255\n", w, h);
  for (int y = 0; y < h; y++) { u32 a = inter ? (y & 1 ? bot : top) + (y >> 1) * stride : top + y * stride; for (u32 x = 0; x < w; x += 2, a += 4) { u32 q = top ? m.Read_U32(a & 0x1FFFFFF) : 0x10801080; double cb = (int)(q >> 16 & 255) - 128, cr = (int)(q & 255) - 128; for (int k = 0; k < 2; k++) { double Y = 1.164 * ((int)(k ? q >> 8 & 255 : q >> 24) - 16); u8 c[3] = {(u8)clip(Y + 1.596 * cr), (u8)clip(Y - .813 * cr - .391 * cb), (u8)clip(Y + 2.018 * cb)}; fwrite(c, 1, 3, o); } } } fclose(o); }
static void field(Core::System& s) { fields++; if (over) return; if (gn && gi < gn) { gi++; hands[0].x = gx0 + (gx1 - gx0) * gi / gn; hands[0].y = gy0 + (gy1 - gy0) * gi / gn; } if (left_ > 0 && --left_ > 0) return;
  if (waiting) { waiting = false; printf("## not seen: %s\n", waitfor.c_str()); } if (prs == 2) { if (pressed[0] == '#') hid(atoi(pressed.c_str() + 1), false); else press(pressed, false); prs = 1; left_ = until; return; } prs = 0;
  while (at < S.size()) { std::string c = S[at++]; auto arg = [&]() { return at < S.size() ? S[at++] : std::string("0"); };
    if (c == "f") { left_ = atol(arg().c_str()); if (left_ > 0) return; } else if (c == "k") { pressed = arg(); until = left_ = atol(arg().c_str()); press(pressed, true); prs = 2; return; } else if (c == "d") press(arg(), true); else if (c == "u") press(arg(), false); else if (c == "y") { pressed = "#" + arg(); until = left_ = atol(arg().c_str()); hid(atoi(pressed.c_str() + 1), true); prs = 2; return; } else if (c == "yd") hid(atoi(arg().c_str()), true); else if (c == "yu") hid(atoi(arg().c_str()), false);
    else if (c == "p") { gn = 0; hands[0].x = atoi(arg().c_str()) * .001f; hands[0].y = atoi(arg().c_str()) * .001f; hands[0].sees = true; } else if (c == "g") { gx0 = hands[0].x; gy0 = hands[0].y; gx1 = atoi(arg().c_str()) * .001f; gy1 = atoi(arg().c_str()) * .001f; gi = 0; left_ = gn = atol(arg().c_str()); hands[0].sees = true; return; } else if (c == "h") hands[0].sees = false; else if (c == "r") hands[0].roll = atof(arg().c_str()); else if (c == "l") { hands[0].lx = atoi(arg().c_str()) * .01f; hands[0].ly = atoi(arg().c_str()) * .01f; hands[0].lz = atoi(arg().c_str()) * .01f; hands[0].sees = false; }
    else if (c == "e") { std::string e = arg(); hands[0].ext = e == "classic" ? 2 : e == "nunchuk" ? 1 : 0; hands[0].ekeys = 0; } else if (c == "bat") g_script_battery = atoi(arg().c_str()) * .01f; else if (c == "on" || c == "off") { int n = atoi(arg().c_str()); Config::SetBase(Config::GetInfoForWiimoteSource(n), c == "on" ? WiimoteSource::Emulated : WiimoteSource::None); }
    else if (c == "power") s.GetProcessorInterface().PowerButton_Tap(); else if (c == "reset") s.GetProcessorInterface().ResetButton_Tap(); else if (c == "cut") g_sd_left = atoll(arg().c_str()); else if (c == "sd") printf("## sd: %lld bytes written\n", g_sd_written);
    else if (c == "S") { hands[0].sx = atoi(arg().c_str()) * .01f; hands[0].sy = atoi(arg().c_str()) * .01f; } else if (c == "C") { hands[0].cx = atoi(arg().c_str()) * .01f; hands[0].cy = atoi(arg().c_str()) * .01f; } else if (c == "G") { pad.stickX = 128 + atoi(arg().c_str()); pad.stickY = 128 + atoi(arg().c_str()); } else if (c == "s") picture(s, arg().c_str()); else if (c == "w") { waitfor = arg(); left_ = atol(arg().c_str()); waiting = true; return; } else if (c == "m") { std::string n = arg(); u32 a = strtoul(arg().c_str(), 0, 16) & 0x3FFFFFFF, k = atoi(arg().c_str()); printf("%s:", n.c_str()); for (u32 i = 0; i < k; i++) printf(i & 3 ? "%02x" : " %02x", s.GetMemory().Read_U8(a + i)); printf("\n"); } else if (c == "t") printf("## field %ld\n", fields); else if (c == "q") break; else { fprintf(stderr, "what is %s?\n", c.c_str()); break; } }
  over = true; finished = true; while (Core::GetState(s) == Core::State::Running) std::this_thread::sleep_for(std::chrono::milliseconds(1)); }      /* the console stands still from here on: the card keeps what it has now */
int main(int c, char** v) { std::string sd, user, vid = "metal"; bool is43 = false, inter = false, pal = false, norem = false; int i = 2, core = 4; bool cost = false; u32 rtc = 0x3B9ACA00; if (c < 2) return 1; for (; i < c && v[i][0] == '-'; i++) { std::string a = v[i]; if (a == "-sd") sd = v[++i]; else if (a == "-43") is43 = true; else if (a == "-int") inter = true; else if (a == "-pal") pal = true; else if (a == "-low") bar_dots = -70; else if (a == "-kbd") g_script_kbd = true; else if (a == "-norem") norem = true; else if (a == "-pad") haspad = true; else if (a == "-user") user = v[++i]; else if (a == "-i") core = 0; else if (a == "-c") { core = 0; cost = true; } else if (a == "-v") vid = v[++i]; else if (a == "-rtc") rtc = atol(v[++i]); } for (; i < c; i++) S.push_back(v[i]);
  static char tmp[600]; snprintf(tmp, sizeof tmp, "%s/wiiemuXXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp"); bool own = user.empty(); if (own) user = mkdtemp(tmp); setvbuf(stdout, nullptr, _IOLBF, 1 << 16);
  UICommon::SetUserDirectory(user); UICommon::Init(); g_script_pad = script_pad; g_text_port = text; g_gekko_cost = cost; g_script_remote = script_remote; pad.stickX = pad.stickY = pad.substickX = pad.substickY = 128; if (is43) wide_dots = 480;
  using namespace Config; auto set = [](const auto& k, auto x) { SetBase(k, x); };
  set(MAIN_CPU_CORE, (PowerPC::CPUCore)core); set(MAIN_CPU_THREAD, false); set(MAIN_SKIP_IPL, true); set(MAIN_EMULATION_SPEED, 0.f); set(MAIN_AUDIO_BACKEND, std::string("No Audio Output")); set(MAIN_GFX_BACKEND, std::string(vid == "sw" ? "Software Renderer" : vid == "null" ? "Null" : "Metal")); set(MAIN_CUSTOM_RTC_ENABLE, true); set(MAIN_CUSTOM_RTC_VALUE, rtc);
  set(GFX_HACK_SKIP_XFB_COPY_TO_RAM, false); set(GFX_HACK_SKIP_EFB_COPY_TO_RAM, false); set(GFX_HACK_DEFER_EFB_COPIES, false); set(GFX_HACK_EARLY_XFB_OUTPUT, false); set(GFX_SAFE_TEXTURE_CACHE_COLOR_SAMPLES, 0);
  set(MAIN_SLOT_A, ExpansionInterface::EXIDeviceType::None); set(MAIN_WII_SD_CARD, !sd.empty()); set(MAIN_WII_SD_CARD_ENABLE_FOLDER_SYNC, false); set(MAIN_ALLOW_SD_WRITES, true); if (!sd.empty()) set(MAIN_WII_SD_CARD_IMAGE_PATH, std::filesystem::absolute(sd).string()); set(MAIN_WII_KEYBOARD, g_script_kbd); set(SYSCONF_WIDESCREEN, !is43); set(SYSCONF_PROGRESSIVE_SCAN, !inter); set(SYSCONF_PAL60, pal); set(SYSCONF_SENSOR_BAR_POSITION, bar_dots > 0 ? 1u : 0u); set(WIIMOTE_1_SOURCE, norem ? WiimoteSource::None : WiimoteSource::Emulated); set(WIIMOTE_2_SOURCE, WiimoteSource::None); set(WIIMOTE_3_SOURCE, WiimoteSource::None); set(WIIMOTE_4_SOURCE, WiimoteSource::None); set(MAIN_SLOT_B, ExpansionInterface::EXIDeviceType::None);
  WindowSystemInfo w; w.type = WindowSystemType::Headless; UICommon::InitControllers(w); auto& sys = Core::System::GetInstance(); auto hook = sys.GetVideoEvents().vi_end_field_event.Register([&] { field(sys); });
  if (!BootManager::BootCore(sys, BootParameters::GenerateFromFile(std::string(v[1])), w)) { fprintf(stderr, "it does not start\n"); return 1; }
  while (!finished && Core::GetState(sys) != Core::State::Uninitialized) { Core::HostDispatchJobs(sys); std::this_thread::sleep_for(std::chrono::milliseconds(5)); }
  if (g_cost_print && cost) g_cost_print(); Core::Stop(sys); Core::Shutdown(sys); UICommon::ShutdownControllers(); UICommon::Shutdown(); if (own) std::filesystem::remove_all(user); return 0; }
