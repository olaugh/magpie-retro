// The Wii Remote of the tests and of the window: where it points, how it is held, its buttons and what is plugged into it, made into what Dolphin's emulated remote measures. GPL-2.0-or-later, as Dolphin
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include "Common/Matrix.h"
#include "Core/HW/WiimoteEmu/Camera.h"
#include "Core/HW/WiimoteEmu/DesiredWiimoteState.h"
#include "Core/HW/WiimoteEmu/Dynamics.h"
#include "Core/HW/WiimoteEmu/WiimoteEmu.h"
extern void (*g_script_remote)(int, WiimoteEmu::DesiredWiimoteState*); extern float g_script_battery; extern std::atomic<unsigned long long> g_script_keys[4]; extern bool g_script_kbd;
struct Hand { bool sees = false; float x = .5f, y = .5f, roll = 0, lx = 0, ly = 0, lz = 1; u16 keys = 0; int ext = 0; u16 ekeys = 0; float sx = 0, sy = 0, cx = 0, cy = 0; };     // x, y: the place on the picture, 0 to 1; roll: degrees, clockwise; l: the pull of the earth when it does not point; ext: 0 none, 1 Nunchuk, 2 Classic
static std::array<Hand, 4> hands; static float bar_dots = 70;      // the sensor bar above the picture; -70 below it
static float wide_dots = 600;     // the program's own scale (in_wii.c, KX): so many of the camera's dots for the width of the picture
static u8 stick_(float v, int mid, int range) { return u8(std::lround(mid + v * range)); }
static void script_remote(int n, WiimoteEmu::DesiredWiimoteState* s) { if (n > 3) return; const Hand h = hands[n]; using namespace Common; s->buttons.hex = u16(h.keys << 8 | h.keys >> 8);      // here as in a report, the first byte above; Dolphin keeps them the other way round
   s->motion_plus = std::nullopt; Vec3 pull{h.lx, h.ly, h.lz}; const float half = std::tan(WiimoteEmu::CameraLogic::CAMERA_FOV_X / 2);
  if (h.sees) { // the bar is above the picture. Dolphin's own reckoning of a remote two meters away that is turned by these angles
    const float yaw = std::atan((h.x - .5f) * wide_dots / 512 * half), pitch = std::atan(((h.y - .5f) * 340 + bar_dots) / 512 * half), roll = h.roll * float(MathUtil::TAU) / 360; const Matrix33 turn = Matrix33::RotateY(roll) * Matrix33::RotateX(-pitch) * Matrix33::RotateZ(yaw);
    s->camera_points = WiimoteEmu::CameraLogic::GetCameraPoints(Matrix44::FromMatrix33(turn) * Matrix44::Translate(Vec3{0, -2, 0}), Vec2(WiimoteEmu::CameraLogic::CAMERA_FOV_X, WiimoteEmu::CameraLogic::CAMERA_FOV_Y)); pull = turn * Vec3{0, 0, 1}; if (getenv("TRACE_IR")) fprintf(stderr, "%d,%d %d,%d\n", s->camera_points[0].position.x, s->camera_points[0].position.y, s->camera_points[1].position.x, s->camera_points[1].position.y); }
  else s->camera_points = WiimoteEmu::DesiredWiimoteState::DEFAULT_CAMERA;
  s->acceleration = WiimoteEmu::ConvertAccelData(pull * float(MathUtil::GRAVITY_ACCELERATION), WiimoteEmu::Wiimote::ACCEL_ZERO_G << 2, WiimoteEmu::Wiimote::ACCEL_ONE_G << 2);
  if (h.ext == 2) { WiimoteEmu::Classic::DataFormat d{}; d.SetLeftStick({stick_(h.sx, 32, 25), stick_(h.sy, 32, 25)}); d.SetRightStick({stick_(h.cx, 16, 12), stick_(h.cy, 16, 12)}); d.SetLeftTrigger(h.ekeys & 0x2000 ? 31 : 0); d.SetRightTrigger(h.ekeys & 0x200 ? 31 : 0); d.SetButtons(u16(h.ekeys << 8 | h.ekeys >> 8)); s->extension.data = d; }
  else if (h.ext == 1) { WiimoteEmu::Nunchuk::DataFormat d{}; d.jx = stick_(h.sx, 128, 95); d.jy = stick_(h.sy, 128, 95); d.SetAccel({512, 512, 612}); d.SetButtons(u8(h.ekeys)); s->extension.data = d; }
  else s->extension.data = std::monostate{}; }
