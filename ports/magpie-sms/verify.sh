#!/bin/zsh
# verify.sh: builds the host's judge for DICT, runs the bench ROM (built by build.sh) in an emulator and judges its plays. EMU=gear for the other emulator
cd "$(dirname "$0")"; D=${DICT:-CSW24}; E=../magpie-68k/engine; O=build/$D; mkdir -p $O; [[ $O/verify -nt tools/verify.c && $O/verify -nt ../common/game.c ]] || { python3 -I $E/tools/patch.py ../common/engine.c $O/engine68.c && cc -O2 -DHOST -w -DLEAVESX -DDICT_$D -I$E/src -I../common -o $O/verify tools/verify.c $O/engine68.c ../common/game.c ../common/nerf.c || exit 1 }
N=${NAME:-bench}; R=$O/$N.${EMU:-gpgx}.rec; build/${EMU:-gpgx} $O/$N.sms ${=PAL} m ${MAX:-200000} $R && $O/verify build/$D.d68 build/$D.lv4 $R
