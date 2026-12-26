# Patches to Graham Toal's source

There are none. `original/toal/scrab.c` compiles unchanged for both the ARM2 target and the Mac. Everything the
target needed is outside it: compiler options and a small run-time library in `engines/toal/riscos/src`.

Behaviour that looks wrong was left alone; it is listed in `engines/toal/README.md`.
