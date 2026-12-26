# small.py COMMON/engine.c OUT.c: the desktop engine as it is, with its own word graph and search, and only the NES's leaves in it: the judge
import sys; s=open(sys.argv[1]).read()
def sub(a,b):
    global s; assert s.count(a)==1,a; s=s.replace(a,b)
sub("#if !defined(LEAVES) || defined(CHECKL)","#include \"leaves_n.h\"\n#if 0"); sub("u8 l, m, i, c, at, z = n < 4 ? n : 4;","u8 l, m, i, c, at, z = n < 3 ? n : 3;")
open(sys.argv[2],"w").write(s)
