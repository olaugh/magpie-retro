"""edit.py DOLPHIN_COPY: the small changes in the copy of Dolphin's sources. Each text must be there exactly once"""
import sys, os, shutil
R = sys.argv[1] + '/Source/Core/'; H = os.path.dirname(os.path.abspath(__file__))
def edit(f, a, b):
    s = open(R + f).read()
    if b in s: return
    if s.count(a) != 1: sys.exit('edit.py: %s: not there once: %s' % (f, a[:60]))
    open(R + f, 'w').write(s.replace(a, b))
def put(src, dst):
    a = open(H + '/' + src).read()
    if not os.path.exists(R + dst) or open(R + dst).read() != a: open(R + dst, 'w').write(a)
put('cost.h', 'Core/PowerPC/Interpreter/GekkoCost.h'); put('emu.cpp', 'DolphinNoGUI/emu.cpp'); put('play.mm', 'DolphinNoGUI/play.mm')
edit('Core/HW/GCPad.cpp', 'GCPadStatus GetStatus(int pad_num)\n{\n', '}  // namespace Pad\nextern bool (*g_script_pad)(int, GCPadStatus*);\nnamespace Pad\n{\nGCPadStatus GetStatus(int pad_num)\n{\n  if (g_script_pad) { GCPadStatus p; if (g_script_pad(pad_num, &p)) return p; }\n')
edit('Core/HW/ProcessorInterface.cpp', '  mmio->Register(base | PI_INTERRUPT_CAUSE,', '  mmio->Register(base | 0xF0, MMIO::InvalidRead<u32>(), MMIO::ComplexWrite<u32>([](Core::System& system, u32, u32 val) { if (g_text_port) g_text_port(system, val); }));\n  mmio->Register(base | PI_INTERRUPT_CAUSE,')
edit('Core/HW/ProcessorInterface.cpp', 'namespace ProcessorInterface\n{', 'void (*g_text_port)(Core::System&, u32) = nullptr;\nnamespace ProcessorInterface\n{')
edit('Core/PowerPC/Interpreter/Interpreter.cpp', '#include "Core/System.h"\n', '#include "Core/System.h"\n#include "Core/PowerPC/Interpreter/GekkoCost.h"\nbool g_gekko_cost = false;\nstatic GekkoCost s_cost;\nstatic void print_cost() { fprintf(stderr, "instructions %llu, cycles %llu, data misses %llu, of the second cache %llu, code misses %llu, branches %llu, wrong guesses %llu\\n", s_cost.n_ins, s_cost.cur, s_cost.n_dmiss, s_cost.n_l2miss, s_cost.n_imiss, s_cost.n_br, s_cost.n_mis); }\nvoid (*g_cost_print)() = print_cost;\n')
edit('Core/PowerPC/Interpreter/Interpreter.cpp', '  if (m_prev_inst.hex != 0)\n  {\n    if (IsInvalid', '  const u32 cost_pc = m_ppc_state.pc;\n  u32 cost_ea = 0;\n  if (g_gekko_cost) { const auto& q = m_prev_inst; const u32 a = q.RA ? m_ppc_state.gpr[q.RA] : 0; cost_ea = q.OPCD == 31 ? a + m_ppc_state.gpr[q.RB] : q.OPCD >= 56 ? a + ((s32)(q.hex << 20) >> 20) : a + (s32)q.SIMM_16; }\n  if (m_prev_inst.hex != 0)\n  {\n    if (IsInvalid')
edit('Core/PowerPC/Interpreter/Interpreter.cpp', '                                    (opinfo->flags & FL_USE_FPU) != 0, m_ppc_state);\n  return opinfo->num_cycles;', '                                    (opinfo->flags & FL_USE_FPU) != 0, m_ppc_state);\n  if (g_gekko_cost) { m_ppc_state.npc = m_ppc_state.pc; return s_cost.step(m_ppc_state, cost_pc, m_prev_inst, opinfo, cost_ea); }\n  return opinfo->num_cycles;')
# no input devices when the buttons come from the script (or, in the window, from its own events)
edit('InputCommon/ControllerInterface/ControllerInterface.cpp', '#ifdef CIFACE_USE_OSX\n  m_input_backends', '  if (g_script_pad && !g_script_sdl) { m_is_init = true; m_populating_devices_counter = 0; return; }\n#ifdef CIFACE_USE_OSX\n  if (!g_script_pad) m_input_backends')
edit('InputCommon/ControllerInterface/ControllerInterface.cpp', '#include "InputCommon/ControllerInterface/ControllerInterface.h"\n', '#include "InputCommon/ControllerInterface/ControllerInterface.h"\n#include "InputCommon/GCPadStatus.h"\nextern bool (*g_script_pad)(int, GCPadStatus*);\nbool g_script_sdl = false;\n')
edit('InputCommon/CMakeLists.txt', 'add_library(inputcommon\n', 'add_library(inputcommon\n  ScriptPad.cpp\n')
open(R + 'InputCommon/ScriptPad.cpp', 'w').write('#include "InputCommon/GCPadStatus.h"\nbool (*g_script_pad)(int, GCPadStatus*) = nullptr;\n')
edit('UICommon/UICommon.cpp', '  GCAdapter::Init();\n', '  if (!g_script_pad) GCAdapter::Init();\n')
edit('UICommon/UICommon.cpp', 'namespace UICommon\n{\n', '#include "InputCommon/GCPadStatus.h"\nextern bool (*g_script_pad)(int, GCPadStatus*);\nnamespace UICommon\n{\n')
s = open(R + 'DolphinNoGUI/CMakeLists.txt').read()
if 'gcemu' not in s: open(R + 'DolphinNoGUI/CMakeLists.txt', 'a').write('\nadd_executable(gcemu emu.cpp)\ntarget_link_libraries(gcemu PRIVATE core uicommon cpp-optparse ${APPKIT_LIBRARY} ${COREFOUNDATION_LIBRARY} ${IOK_LIBRARY})\n')
# a memory card that takes its time, as flash memory does: assumed, 30 ms to erase a sector and 1.5 ms to write 128 bytes. Dolphin has 0.01 ms for both, too short for the power to go in the middle (tools/savetest.sh)
C = 'Core/HW/EXI/EXI_DeviceMemoryCard.cpp'
edit(C, '        //???\n\n        CmdDoneLater(5000);', '        //???\n\n        CmdDoneLater(14580000);'); edit(C, '| ((m_address + 1) & 0x1FF);\n        }\n\n        CmdDoneLater(5000);', '| ((m_address + 1) & 0x1FF);\n        }\n\n        CmdDoneLater(729000);')
s = open(R + 'DolphinNoGUI/CMakeLists.txt').read()
if 'gcplay' not in s: open(R + 'DolphinNoGUI/CMakeLists.txt', 'a').write('\nadd_executable(gcplay play.mm)\nset_source_files_properties(play.mm PROPERTIES COMPILE_FLAGS -fobjc-arc)\ntarget_link_libraries(gcplay PRIVATE core uicommon cpp-optparse ${APPKIT_LIBRARY} ${COREFOUNDATION_LIBRARY} ${IOK_LIBRARY} "-framework GameController")\n')
