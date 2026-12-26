#!/bin/zsh
# build/gb.sym: where the Game Boy ROM has its variables, for the robot; $1A000 is $A000 in the cartridge's RAM bank 1. In one step: robots may be running side by side
cd "$(dirname "$0")/.."; { grep "^DEF _" ../magpie-gameboy/play/build/magpie.tmp.noi | sed 's/DEF _//; s/0x//'; echo 'bests 1A000'; } > build/gb.sym.$$; mv build/gb.sym.$$ build/gb.sym
