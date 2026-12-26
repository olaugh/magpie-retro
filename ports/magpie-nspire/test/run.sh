#!/bin/sh
# run.sh FILE.tns [SCRIPT [FOLDER]]: runs a program in the mock. FOLDER stands for the calculator's documents (default: build/docs); pictures go there too
here=$(cd "$(dirname "$0")" && pwd); docs=${3:-$here/build/docs}; mkdir -p "$docs/magpie"
make -s -C "$here" build/mock.elf || exit 1
/opt/homebrew/bin/qemu-system-arm -M versatilepb -m 128 -icount shift=1,sleep=off -global sp804.freq0=32768 -global sp804.freq1=32768 -display none -monitor none -serial none -kernel "$here/build/mock.elf" \
 -semihosting-config "enable=on,target=native,arg=mock,arg=$1,arg=$docs${2:+,arg=$2}" & pid=$!
( sleep ${LIMIT:-50}; kill $pid ) >/dev/null 2>&1 & w=$!; wait $pid; r=$?; pkill -P $w; exit $r
