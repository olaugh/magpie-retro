#!/bin/bash
# The game in PPSSPP without a window: tools/shot.sh NAME PRESSES SHOTS [SECONDS]; PRESSES as --press takes them (seconds:mask[:how long],...), SHOTS seconds:name,... into $WORK/run/NAME/*.png
# RESUME=1 keeps the settings and the game of the last run of that name; SAV=file puts one there first. MODEL as tools/bench.sh; CLOCK=222
P=${PSPWORK:-/private/tmp/claude-501/psp}; M="$P/run/$1"; D="$M/PSP/GAME/MAGPIE"; mkdir -p "$D"; [ -n "$RESUME" ] || rm -f "$D"/MAGPIE.*
make -s -C "$(dirname "$0")/.." "$P/build/${PROGRAM:-MAGPIE}/EBOOT.PBP" || exit 1; cp "$P/build/${PROGRAM:-MAGPIE}/EBOOT.PBP" "$D/"; for l in NWL23 CSW24; do for e in GDG LVS WK; do [ "$D/$l.$e" -nt "$P/data/$l.$e" ] || cp "$P/data/$l.$e" "$D/"; done; done
[ -n "$SAV" ] && cp "$SAV" "$D/MAGPIE.SAV"; [ -n "$CFG" ] && cp "$CFG" "$D/MAGPIE.CFG"; [ -n "$CLOCK" ] && echo "$CLOCK" > "$D/CLOCK.TXT"
S=""; for s in ${3//,/ }; do S="$S,${s%%:*}:$M/${s#*:}.png"; done
export PSPMODEL=${MODEL-141:72:0}; [ -n "$PSPMODEL" ] || unset PSPMODEL
"$P/build-ppsspp/PPSSPPHeadless" --memstick="$M" --cpu=${CPU:-interpreter} --graphics=software ${2:+--press "$2"} ${S:+--screenshot-at "${S#,}"} --timeout-emulated=${4:-10} --timeout-wall=${LIMIT:-110} "$D/EBOOT.PBP" > "$M/log.txt" 2>&1; echo "$1: rc $?"; grep -v "^MODEL\|^$" "$M/log.txt" | tail -${LINES_:-8}
