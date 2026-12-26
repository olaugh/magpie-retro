# The clock, and what ares' processor takes for things, put into a copy of ares/n64/cpu (argument: the copy)
import sys, re
d = sys.argv[1]; p = d + '/cpu/cpu.cpp'; s = open(p).read()
s = s.replace('namespace ares::Nintendo64 {', 'extern "C" { extern unsigned long long ares_clk, ares_loaduse; }\nnamespace ares::Nintendo64 {', 1)
assert s.count('  countClock = 0;\n') == 1
s = s.replace('  countClock = 0;\n', '  countClock = 0; ares_clk += clocks;\n'); open(p, 'w').write(s)
# with -int -prof: cycles by instruction
s = open(p).read(); a = '  pipeline.begin();\n  instructionPrologue(ipu.pc, *data);\n  decoderEXECUTE(*data);'
assert s.count(a) == 1
s = s.replace(a, '  auto pc_ = ipu.pc; auto t_ = clock0_;\n' + a).replace('  auto access = devirtualize<Read, Word>(ipu.pc);\n  if(!access) return true;\n\n  if(Accuracy', '  auto clock0_ = Thread::clock;\n  auto access = devirtualize<Read, Word>(ipu.pc);\n  if(!access) return true;\n\n  if(Accuracy')
s = s.replace('  instructionEpilogue<0>();\n  pipeline.end();\n', '  instructionEpilogue<0>();\n  pipeline.end();\n  if(ares_prof) { ares_prof[pc_ >> 2 & 0xFFFFF] += Thread::clock - t_; ares_profn[pc_ >> 2 & 0xFFFFF]++; }\n').replace('ares_loaduse; }', 'ares_loaduse, *ares_prof, *ares_profn; }')
open(p, 'w').write(s)
