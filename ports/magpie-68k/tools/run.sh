#!/bin/sh
# run.sh st|amiga script [options for the emulator]: starts a machine without a window and lets the robot follow the script.
# Output (the program's log, the robot's reports) comes on the standard output; pictures and dumps go where the script says, from the current directory.
# ST:    --memsize 1  --monitor mono|rgb  --disk-a x.st | --harddrive DIR --auto 'C:\P.PRG'; ROM=etos256us.img and --country uk for a 256 KB EmuTOS
# Amiga: --df0 x.adf  --chip 512 --slow 512 --fast 0 --ntsc --turbo --save after.adf
H=$(cd "$(dirname "$0")" && pwd); T=$H/../../tools-dl/m68k-tools; M=$1; S=$2; shift 2
if [ $M = st ]; then
  C=${TMPDIR:-/tmp}/hatari68.$$; mkdir -p $C
  HOME=$C HATARI_TEST=1 ROBOT=$S SDL_VIDEODRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy nice $T/hatari-build/src/hatari --configfile /dev/null --machine st --cpu-exact on --compatible on --tos $T/rom/${ROM:-etos192us.img} --sound off --fast-forward on --frameskips 0 --borders off --statusbar off --drive-led off --zoom 1 --confirm-quit off --log-level error "$@"; R=$?
  rm -rf $C; exit $R
else exec env nice $T/varobot --rom ${AROS_ROM:-$T/rom/aros-20260820-rom.bin} --ext ${AROS_EXT:-$T/rom/aros-20260820-ext.bin} "$@" $S; fi
