#!/bin/sh
# riscos.sh [-s SYSTEM] [-d DISC] [-w] [DIR]: Toal's program on an emulated Archimedes (ARM2 at 8 MHz, 4 MB)
#   -s free     ROO311, the free RISC OS built here (default). A system of 2026, not of 1989
#   -s 2        RISC OS 2.00, supplied by John; see find-rom.sh for the place
#   -s FILE     any other ROM image
#   -d host     !Scrabble in a folder of this Mac, through HostFS (default, except with -s 2)
#   -d floppy   the two 800K discs, in drives 0 and 1, no HostFS (default with -s 2)
#   -d quarter  the one disc with quarter lists, drive 0, no HostFS
#   -w          in a window, with a real mouse and keyboard, and nothing typed for you
# DIR is where this machine keeps its CMOS memory and its own copies of the discs; without it,
# emulators/build/toal/machine is made afresh.
# Without -w there is no window: the program's text goes to standard output and lines of standard input are
# typed on its keyboard (emulators/arcem-headless/headless.c has the commands that begin with "@").
# MEMORY=2M gives another memory size, BOOT=N another wait for the start (centiseconds, 4000),
# CMOS=FILE other settings, START=FILE other keys in place of those that start the program.
set -e
R=$(cd "$(dirname "$0")/../.." && pwd); H=$R/emulators/build/arcem-headless; D=$R/disk-images/toal
SYSTEM=free DISC= WINDOW=
while getopts s:d:w o; do case $o in s) SYSTEM=$OPTARG ;; d) DISC=$OPTARG ;; w) WINDOW=1 ;; *) exit 1 ;; esac; done
shift $((OPTIND - 1))
case $SYSTEM in free|2) ROM=$("$R/automation/toal/find-rom.sh" $SYSTEM) ;; *) ROM=$(cd "$(dirname "$SYSTEM")" && pwd)/$(basename "$SYSTEM") ;; esac
if [ -z "$DISC" ]; then [ "$SYSTEM" = 2 ] && DISC=floppy || DISC=host; fi
if [ -n "$1" ]; then M=$1; else M=$R/emulators/build/toal/machine; rm -rf "$M"; fi
mkdir -p "$M"; M=$(cd "$M" && pwd)
if [ -n "$CMOS" ]; then cp "$CMOS" "$M/hexcmos"; elif [ ! -f "$M/hexcmos" ]; then cp "$R/automation/toal/cmos-mode12.hex" "$M/hexcmos"; fi
mkdir -p "$M/host" "$M/extnrom"
printf '[machine]\nhexcmos=hexcmos\nhostfsdir=host\nextnromdir=extnrom\nmemory=%s\nprocessor=ARM2\n' "${MEMORY:-4M}" > "$M/arcem.cfg"
floppy() { [ -f "$M/$2" ] || cp "$D/$2" "$M/$2"; printf '[fdc%s]\npath=%s\n' "$1" "$2" >> "$M/arcem.cfg"; }
case $DISC in
host) cp "$H"/extnrom/* "$M/extnrom/"; [ -d "$M/host/!Scrabble" ] || cp -R "$D/host/!Scrabble" "$M/host/"; FS=HostFS RUN='!Scrabble.!Run' ;;
floppy) floppy 0 scrabble1.adf; floppy 1 scrabble2.adf; FS=ADFS RUN='ADFS::0.$.!Scrabble.!Run' ;;
quarter) floppy 0 scrabbleq.adf; FS=ADFS RUN='ADFS::0.$.!Scrabble.!Run' ;;
*) echo "unknown disc $DISC" >&2; exit 1 ;;
esac
cd "$M"
if [ -n "$WINDOW" ]; then
  echo "press F12 and type: *$FS  and then: *Run $RUN" >&2
  exec "$R/emulators/build/arcem/ArcEm.app/Contents/MacOS/ArcEm" --config arcem.cfg --rom "$ROM"
fi
# F12 opens a command line under the desktop; at a "*" or a BASIC prompt it does nothing, and the stars let
# the same two lines work there too
printf '@wait %s\n@key f12\n@wait 100\n*%s\n@wait 100\n*Run %s\n@app\n' "${BOOT:-4000}" "$FS" "$RUN" > start.txt
export ARCEM_START="${START:-$M/start.txt}" ARCEM_TIMES="${ARCEM_TIMES:-$M/times.txt}"
exec nice -n 10 "$H/arcem" --config arcem.cfg --rom "$ROM"
