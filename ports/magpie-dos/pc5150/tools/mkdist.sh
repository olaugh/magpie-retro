#!/bin/bash
# tools/mkdist.sh OUTDIR TABLES: the game as it is to be used: hd/MAGPIE for a hard disk, and pairs of bootable 360 KB floppies for each word list, N1 N2 and C1 C2. TABLES: where NWL23.pdw .lv8 and CSW24's are (host/check.sh)
. "$(dirname "$0")/env.sh"; o=$1; T=$2; H=$o/hd/MAGPIE; mkdir -p "$H" "$o/build"; "$P5/tools/buildgame.sh" "$o/build" || exit 1; cp "$o/build/MAGPIE.EXE" "$o/build/MAGPIE.FNT" "$H/"; for l in NWL23 CSW24; do cp "$T/$l.pdw" "$H/$l.PDW"; cp "$T/$l.lv8" "$H/$l.LV8"; done
printf 'FILES=8\r\nBUFFERS=4\r\nSTACKS=0,0\r\nLASTDRIVE=C\r\nSHELL=\\MAGPIE.EXE /BOOT\r\n' > "$o/build/CONFIG.SYS"
one() { mformat -C -f 360 -B $BOOTSEC -v MAGPIE1 -i "$1" :: && mcopy -o -i "$1" $KERNEL ::KERNEL.SYS && mcopy -o -i "$1" "$o/build/CONFIG.SYS" "$H/MAGPIE.EXE" "$H/MAGPIE.FNT" "$H/$2.LV8" ::; }
one "$o/N1.IMG" NWL23 || exit 1; mformat -C -f 360 -v MAGPIE2 -i "$o/N2.IMG" :: && mcopy -o -i "$o/N2.IMG" "$H/NWL23.PDW" :: || exit 1
one "$o/C1.IMG" CSW24 || exit 1; head -c 72192 "$H/CSW24.PDW" > "$o/build/CSW24.PD1"; tail -c +72193 "$H/CSW24.PDW" > "$o/build/CSW24.PD2"; mcopy -o -i "$o/C1.IMG" "$o/build/CSW24.PD1" :: || exit 1; mformat -C -f 360 -v MAGPIE2 -i "$o/C2.IMG" :: && mcopy -o -i "$o/C2.IMG" "$o/build/CSW24.PD2" :: || exit 1
for i in N1 N2 C1 C2; do echo "$i: $(mdir -i "$o/$i.IMG" :: | tail -1)"; done
