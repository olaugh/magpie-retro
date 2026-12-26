// The GameCube in a window of the Mac, for playing: it takes the place of Dolphin's DolphinNoGUI. GPL-2.0-or-later, as Dolphin. ../../play.sh
//   gcplay GAME [-sav CARD.raw] [-full] [-test SECONDS]    -test: the window is made but never shown, and the program ends by itself
// The keys come from the program's own window events, a USB pad's from the GameController framework: nothing asks the system for other programs' keys or windows
#import <AppKit/AppKit.h>
#import <GameController/GameController.h>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>
#include <thread>
#include <vector>
#include "Common/Config/Config.h"
#include "Common/WindowSystemInfo.h"
#include "Core/Boot/Boot.h"
#include "Core/BootManager.h"
#include "Core/Config/GraphicsSettings.h"
#include "Core/Config/MainSettings.h"
#include "Core/Core.h"
#include "Core/HW/EXI/EXI.h"
#include "Core/HW/EXI/EXI_Device.h"
#include "Core/HW/Memmap.h"
#include "Core/Host.h"
#include "Core/PowerPC/PowerPC.h"
#include "Core/System.h"
#include "InputCommon/GCPadStatus.h"
#include "UICommon/UICommon.h"
#include "VideoCommon/Present.h"
#include "VideoCommon/VideoConfig.h"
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
extern bool (*g_script_pad)(int, GCPadStatus*); extern void (*g_text_port)(Core::System&, u32);
static std::atomic<u32> keys; static std::atomic<bool> gone; static std::atomic<long> fields;
enum : u32 { LEFT = 1, RIGHT = 2, DOWN = 4, UP = 8, Z = 16, R = 32, L = 64, A = 256, B = 512, X = 1024, Y = 2048, START = 4096, CU = 1 << 16, CD = 1 << 17, CL = 1 << 18, CR = 1 << 19 };
static u32 keyof(unsigned short c) { switch (c) { case 123: return LEFT; case 124: return RIGHT; case 125: return DOWN; case 126: return UP; case 7: case 49: return A; case 8: case 51: return B; case 1: return Y; case 0: case 6: return X; case 12: return L; case 14: return R; case 13: case 48: return Z; case 36: case 76: return START; case 34: return CU; case 40: return CD; case 38: return CL; case 37: return CR; } return 0; }
static u8 stick(float v) { int q = (int)(128 + v * 100); return q < 0 ? 0 : q > 255 ? 255 : q; }
static bool thepad(int n, GCPadStatus* p) { *p = GCPadStatus{}; if (n) { p->isConnected = false; return true; } u32 k = keys; float x = 0, y = 0, cx = 0, cy = 0; p->stickX = p->stickY = p->substickX = p->substickY = 128;
  @autoreleasepool { GCExtendedGamepad* g = GCController.current.extendedGamepad; if (g) { auto on = [&](GCControllerButtonInput* b, u32 m) { if (b.isPressed) k |= m; }; on(g.buttonA, A); on(g.buttonB, B); on(g.buttonX, X); on(g.buttonY, Y); on(g.leftShoulder, Z); on(g.rightShoulder, Z); on(g.leftTrigger, L); on(g.rightTrigger, R); on(g.buttonMenu, START); on(g.dpad.left, LEFT); on(g.dpad.right, RIGHT); on(g.dpad.up, UP); on(g.dpad.down, DOWN); x = g.leftThumbstick.xAxis.value; y = g.leftThumbstick.yAxis.value; cx = g.rightThumbstick.xAxis.value; cy = g.rightThumbstick.yAxis.value; } }
  if (k & CL) cx = -1; if (k & CR) cx = 1; if (k & CU) cy = 1; if (k & CD) cy = -1; p->stickX = stick(x); p->stickY = stick(y); p->substickX = stick(cx); p->substickY = stick(cy); p->button = (k & 0x1F7F) | PAD_USE_ORIGIN; p->triggerLeft = k & L ? 255 : 0; p->triggerRight = k & R ? 255 : 0; if (k & A) p->analogA = 255; if (k & B) p->analogB = 255; return true; }
static void text(Core::System& s, u32 a) { auto& m = s.GetMemory(); for (;; a++) { char c = m.Read_U8(a & 0x3FFFFFFF); if (!c) break; putchar(c); } }
@interface Win : NSObject <NSWindowDelegate, NSApplicationDelegate> @end
@implementation Win
- (void)windowWillClose:(NSNotification*)n { gone = true; }
- (void)windowDidResignKey:(NSNotification*)n { keys = 0; }
- (void)windowDidResize:(NSNotification*)n { if (g_presenter) g_presenter->ResizeSurface(); }
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)a { gone = true; return NSTerminateCancel; }
@end
int main(int c, char** v) { @autoreleasepool { std::string sav; bool full = false; int test = 0; if (c < 2) return 1; for (int i = 2; i < c; i++) { std::string a = v[i]; if (a == "-sav" && i + 1 < c) sav = v[++i]; else if (a == "-full") full = true; else if (a == "-test" && i + 1 < c) test = atoi(v[++i]); }
  [NSApplication sharedApplication]; Win* d = [Win new]; NSApp.delegate = d; NSApp.activationPolicy = test ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular; [NSApp finishLaunching];
  NSMenu* bar = [NSMenu new]; NSMenuItem* it = [bar addItemWithTitle:@"" action:nil keyEquivalent:@""]; NSMenu* m = [NSMenu new]; [m addItemWithTitle:@"Quit MAGPIE" action:@selector(terminate:) keyEquivalent:@"q"]; it.submenu = m; NSApp.mainMenu = bar;
  NSRect r = NSMakeRect(0, 0, 640, 480); if (!test) { NSSize s = NSScreen.mainScreen.visibleFrame.size; float k = NSScreen.mainScreen.backingScaleFactor; int n = (int)MIN(s.width * k / 640, (s.height - 30) * k / 480); if (n < 1) n = 1; r = NSMakeRect(0, 0, 640 * n / k, 480 * n / k); }      /* so many whole dots of the screen for each of the picture's as there is room for */
  NSWindow* w = [[NSWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO]; w.releasedWhenClosed = NO; w.delegate = d; w.title = @"MAGPIE (GameCube)"; w.collectionBehavior = NSWindowCollectionBehaviorFullScreenPrimary; w.backgroundColor = NSColor.blackColor;
  std::string home = std::filesystem::absolute(sav.empty() ? std::string("build/user") : sav + ".user").string(); std::filesystem::create_directories(home); UICommon::SetUserDirectory(home); UICommon::Init(); g_script_pad = thepad; g_text_port = text; setvbuf(stdout, nullptr, _IOLBF, 1 << 12);
  using namespace Config; auto set = [](const auto& k, auto x) { SetBase(k, x); }; set(MAIN_CPU_CORE, PowerPC::DefaultCPUCore()); set(MAIN_CPU_THREAD, false); set(MAIN_SKIP_IPL, true); set(MAIN_EMULATION_SPEED, 1.f); set(MAIN_AUDIO_BACKEND, std::string("No Audio Output")); set(MAIN_GFX_BACKEND, std::string("Metal")); set(MAIN_OSD_MESSAGES, false);
  set(GFX_SAFE_TEXTURE_CACHE_COLOR_SAMPLES, 0); set(GFX_VSYNC, true); set(GFX_ASPECT_RATIO, AspectMode::ForceStandard); set(GFX_ENHANCE_OUTPUT_RESAMPLING, OutputResamplingMode::SharpBilinear); set(GFX_EFB_SCALE, 1); set(GFX_HACK_SKIP_EFB_COPY_TO_RAM, false);
  set(MAIN_SLOT_B, ExpansionInterface::EXIDeviceType::None); if (sav.empty()) set(MAIN_SLOT_A, ExpansionInterface::EXIDeviceType::None); else { set(MAIN_SLOT_A, ExpansionInterface::EXIDeviceType::MemoryCard); set(MAIN_MEMCARD_A_PATH, std::filesystem::absolute(sav).string()); }
  WindowSystemInfo wsi; wsi.type = WindowSystemType::MacOS; wsi.render_window = wsi.render_surface = (__bridge void*)w.contentView; wsi.render_surface_scale = w.backingScaleFactor; UICommon::InitControllers(wsi);
  auto& sys = Core::System::GetInstance(); auto hook = sys.GetVideoEvents().vi_end_field_event.Register([] { fields++; }); if (!BootManager::BootCore(sys, BootParameters::GenerateFromFile(std::string(v[1])), wsi)) { fprintf(stderr, "it does not start\n"); return 1; }
  if (!test) { [w center]; [w makeKeyAndOrderFront:nil]; [NSApp activateIgnoringOtherApps:YES]; if (full) [w toggleFullScreen:nil]; } NSDate* end = [NSDate dateWithTimeIntervalSinceNow:test ? test : 1e9];
  while (!gone && Core::GetState(sys) != Core::State::Uninitialized) { @autoreleasepool { Core::HostDispatchJobs(sys); if (test && end.timeIntervalSinceNow < 0) break; NSEvent* e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:.1] inMode:NSDefaultRunLoopMode dequeue:YES]; if (!e) continue;
      if ((e.type == NSEventTypeKeyDown || e.type == NSEventTypeKeyUp) && !(e.modifierFlags & NSEventModifierFlagCommand)) { if (e.keyCode == 3 && e.type == NSEventTypeKeyDown && !e.isARepeat) [w toggleFullScreen:nil]; else if (u32 k = keyof(e.keyCode)) { if (e.type == NSEventTypeKeyDown) keys |= k; else keys &= ~k; } } else [NSApp sendEvent:e]; } }
  printf("fields: %ld\n", (long)fields); Core::Stop(sys); Core::Shutdown(sys); UICommon::ShutdownControllers(); UICommon::Shutdown(); [w orderOut:nil]; return 0; } }
