# simc.py COMMON/sim.c OUT.c: sim.c without its own board_stash, and with a place to show the plays
import sys
s=open(sys.argv[1]).read(); a=s.index('#ifndef CONSOLE_GB')
# SIMSHOW(player, play): the plays of a sample on the screen; between two searches, so the video RAM may be written
for p in '0p':
    t='left = carry_out(%s, &q);'%p; assert s.count(t)==1; s=s.replace(t,'SIMSHOW(%s, &q); '%p+t)
s=s.replace('#ifndef FIRST','#ifndef SIMSHOW\n#define SIMSHOW(p, q)\n#else\nvoid sim_show(u8 p, const Play *q);\n#endif\n#ifndef FIRST',1); a=s.index('#ifndef CONSOLE_GB'); open(sys.argv[2],'w').write(s[:a]+s[s.index('#endif',a)+7:])
