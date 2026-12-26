#!/bin/sh
# engines/monty/run.sh [--empty-modules] DUMPS [monty|mmonty] [SCRIPT]
# Verifies the dumps in the directory DUMPS, installs them for MAME, and starts
# the console without a window. Lines come from SCRIPT or the terminal; see
# automation/monty/monty.py. The transcript goes to game-records/monty.
# With --empty-modules a missing vocabulary module is an empty socket; without
# it all three files of a machine are needed. Settings are kept apart.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
empty=
[ "$1" != --empty-modules ] || { empty=$1; shift; }
[ $# -ge 1 ] || { sed -n '2,7p' "$0"; exit 2; }
machine=${2:-mmonty}
data="$root/disk-images/monty${empty:+/empty-modules}"
mame="$root/emulators/src/mame-monty/mame/monty"
python3 -I "$root/engines/monty/check_roms.py" $empty --machine "$machine" --install "$data/roms" "$1" ||
	{ echo "$machine: not started, no complete set in $1"; exit 1; }
[ -x "$mame" ] || { echo "no emulator yet: run engines/monty/build_mame.sh"; exit 1; }
log="$root/game-records/monty/$machine$empty-$(date +%Y%m%d-%H%M%S).txt"
mkdir -p "$root/game-records/monty"
set -- "$mame" "$machine" "${3:-}"
exec python3 "$root/automation/monty/monty.py" --mame "$1" --roms "$data/roms" --machine "$2" \
	--home "$data/state" --font "$data/$2-font.json" --transcript "$log" ${3:+--script "$3"}
