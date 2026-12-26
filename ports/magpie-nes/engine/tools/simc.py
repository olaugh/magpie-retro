# simc.py COMMON/sim.c OUT.c: sim.c without its own board_stash
import sys
s=open(sys.argv[1]).read(); a=s.index('#ifndef CONSOLE_GB'); open(sys.argv[2],'w').write(s[:a]+s[s.index('#endif',a)+7:])
