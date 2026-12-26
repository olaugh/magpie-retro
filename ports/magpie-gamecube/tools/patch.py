#!/usr/bin/env python3
"""patch.py common/engine.c OUT.c: the engine of this port is common/engine.c with the edits below, made at every build so that the rest follows common/. Each text must stand in the file exactly once, or the build stops. After magpie-68k/twoway68/tools/patch.py"""
import sys
s = open(sys.argv[1]).read()
def cut(a, b, new, what):
    global s
    i = s.find(a); j = s.find(b, i + 1)
    if i < 0 or j < 0 or s.find(a, i + 1) >= 0: sys.exit('patch.py: "%s" is not where it was: %s' % (a, what))
    s = s[:i] + new + s[j:]
cut('/* ---- word graph ---- */', '/* ---- board ---- */', '/* ---- word graph ---- */\n#include "words.h"\n', '1. the access to the word graph')
cut('static void cross(u8 d, u8 i)', 'void board_play(', '', '2. the letters that fit a square: in words.h')
cut('static void record(u8 a, u8 b,', '/* ---- bounds:', '', '3. the search: from here to the bounds, nothing')
i = s.find('#if !defined(SHADOW) || defined(CHECK)'); j = s.find('COLD static void exchanges(void)')
if i < 0 or j < i: sys.exit('patch.py: 3. the bounds are not where they were')
s = s[:i] + s[j:]
cut('#ifdef CHECK\n/* The test build', 'static void search(void) {', '', '4. the test of the consoles')
cut('static void search(void) {', 'void generate(void) FAR {', '#include "search.h"\n', '4. the search')
for a, b, w in (('u8 let[2][256], csc[2][256], bon[256], onboard;', 'u8 let[2][256] __attribute__((aligned(4))), csc[2][256] __attribute__((aligned(4))), bon[256], onboard;', '5. empty lines are found by words'),
                ('#ifdef DICT_CSW24\nstatic const s8 pegadj', 'extern u8 lexcsw; static const s8 pegadj_n[13] = {0, 92, 58, 17, -11, -31, -44, -29, 102, 97, 68, 31, 4}; static const s8 pegadj_c[13] = {0, 75, 46, 2, -27, -47, -62, -49, 108, 106, 82, 39, 7};\n#if 0\nstatic const s8 pegadj', '6. both tables for the end of the bag'),
                ('? pegadj[i] : 0', '? (lexcsw ? pegadj_c : pegadj_n)[i] : 0', '6. and the choice')):
    if s.count(a) != 1: sys.exit('patch.py: "%s" is not where it was: %s' % (a, w))
    s = s.replace(a, b)
open(sys.argv[2], 'w').write('/* made by tools/patch.py from common/engine.c: do not edit */\n' + s)
