#!/bin/sh
# test/run.sh script [Hatari's options]: tools/run.sh with this directory's robot. HAT: the Hatari of build.sh
H=$(cd "$(dirname "$0")" && pwd); T=$H/../../../tools-dl/m68k-tools; S=$1; shift; C=${TMPDIR:-/tmp}/hatari68.$$; mkdir -p $C
HOME=$C HATARI_TEST=1 ROBOT=$S SDL_VIDEODRIVER=dummy SDL_VIDEO_DRIVER=dummy SDL_AUDIODRIVER=dummy SDL_AUDIO_DRIVER=dummy nice ${HAT:-/private/tmp/claude-501/m68k/st/test/hatari} --configfile /dev/null --machine st --cpu-exact on --compatible on --tos $T/rom/${ROM:-etos192us.img} --sound off --fast-forward on --frameskips 0 --borders off --statusbar off --drive-led off --zoom 1 --confirm-quit off --log-level error "$@"; R=$?
rm -rf $C; exit $R
