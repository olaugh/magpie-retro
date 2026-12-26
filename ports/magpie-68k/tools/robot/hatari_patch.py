"""puts the robot into a copy of Hatari's source: hatari_patch.py <copy>/src"""
import sys
S=sys.argv[1]
def sub(f,a,b,n=1):
    t=open(S+'/'+f).read()
    if b in t: return
    assert t.count(a)>=n,(f,a); open(S+'/'+f,'w').write(t.replace(a,b))
sub('video.c','	/* Process shortcut keys */\n	ShortCut_ActKey();','	robot_frame();\n	/* Process shortcut keys */\n	ShortCut_ActKey();')
sub('video.c','#include "video.h"','#include "video.h"\n#include "robot.h"')
sub('cpu/newcpu.c','				r->opcode = r->ir;\n\n				count_instr (r->opcode);\n\n#ifdef WINUAE_FOR_HATARI\n				//m68k_dumpstate_file(stderr, NULL, 0xffffffff);','				if (robot_stepping) robot_step(m68k_getpc());\n				r->opcode = r->ir;\n\n				count_instr (r->opcode);\n\n#ifdef WINUAE_FOR_HATARI\n				//m68k_dumpstate_file(stderr, NULL, 0xffffffff);')
sub('cpu/newcpu.c','			while (!exit) {\n				r->opcode = r->ir;\n\n#ifdef WINUAE_FOR_HATARI','			while (!exit) {\n				if (robot_stepping) robot_step(m68k_getpc());\n				r->opcode = r->ir;\n\n#ifdef WINUAE_FOR_HATARI')
sub('cpu/newcpu.c','#include "m68000.h"','#include "m68000.h"\n#include "robot.h"')
sub('main.c','	/* Init emulator system */\n	Main_InitSubsystems();','	if (getenv("ROBOT") && robot_load(getenv("ROBOT"))) Main_ErrorExit("bad robot script", NULL, 1);\n	/* Init emulator system */\n	Main_InitSubsystems();')
sub('main.c','#include "main.h"','#include "main.h"\n#include "robot.h"')
t=open(S+'/CMakeLists.txt').read()
if 'robot.c' not in t:
    i=t.index('acia.c'); open(S+'/CMakeLists.txt','w').write(t[:i]+'robot.c robot_hatari.c '+t[i:])
