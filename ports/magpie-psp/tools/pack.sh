#!/bin/bash
# The folder for a Memory Stick: tools/pack.sh [WHERE]; copy what it makes, PSP/GAME/MAGPIE, to the card's PSP/GAME. 20 MB with both word lists
set -e; cd "$(dirname "$0")/.."; W=${PSPWORK:-/private/tmp/claude-501/psp}; O=${1:-$W/card}/PSP/GAME/MAGPIE; mkdir -p "$O"; rm -f "$W/build/MAGPIE/EBOOT.PBP"; make -s "$W/build/MAGPIE/EBOOT.PBP"; cp "$W/build/MAGPIE/EBOOT.PBP" "$O/"; for l in NWL23 CSW24; do for e in GDG LVS WK; do cp "$W/data/$l.$e" "$O/"; done; done; ls -l "$O"
