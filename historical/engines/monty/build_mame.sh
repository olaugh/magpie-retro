#!/bin/sh
# engines/monty/build_mame.sh [check|test]
# Build a small MAME with only the unmodified Monty driver, from the source in
# emulators/src/mame-monty/mame. MAME 0.289 uses SDL3 on a Mac and finds the
# Homebrew one through pkg-config, so no SDL option is given. Installs nothing.
#   check  only looks for the needed tools
#   test   builds OUR test machine (not Monty) in a second tree, mame-test: a
#          copy of the first with patches/monty applied. Build the first before.
set -e
root=$(cd "$(dirname "$0")/../.." && pwd)
cd "$root/emulators/src/mame-monty/mame"
for t in make clang++ python3 pkg-config; do
	command -v $t >/dev/null || { echo "missing: $t"; exit 1; }
done
pkg-config --atleast-version=3.4 sdl3 || { echo "missing: SDL3 3.4 or newer for pkg-config"; exit 1; }
[ -f src/mame/handheld/monty.cpp ] || { echo "missing: MAME source"; exit 1; }
echo "SDL3 $(pkg-config --modversion sdl3), MAME $(git describe --tags)"
case "$1" in
check) exit 0 ;;
"") [ -z "$(git status --porcelain)" ] || { echo "the MAME tree has been changed"; exit 1; }
	exec nice -n 10 make SUBTARGET=monty SOURCES=src/mame/handheld/monty.cpp REGENIE=1 -j4 ;;
test) ;;
*) sed -n '2,8p' "$0"; exit 2 ;;
esac
out="$root/emulators/build/monty-test"
"$root/patches/monty/testrom/build.sh" "$out/asm"
mkdir -p "$out/roms/mtytest"
cp "$out/asm/mtytest.bin" "$out/roms/mtytest/"
if [ ! -d ../mame-test ]; then
	[ -x monty ] || { echo "build the unmodified one first"; exit 1; }
	cp -Rcp . ../mame-test.part     # an APFS clone: takes almost no space
	patch -d ../mame-test.part -p1 < "$root/patches/monty/mame-0.289-mtytest.patch"
	rm ../mame-test.part/monty      # so the two programs are not mixed up
	mv ../mame-test.part ../mame-test
fi
cd ../mame-test
exec nice -n 10 make SUBTARGET=mtytest SOURCES=src/mame/handheld/mtytest.cpp REGENIE=1 -j4
