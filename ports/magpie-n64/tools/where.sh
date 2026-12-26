#!/bin/bash
# where.sh NAME ADDRESS: the function of build/NAME.elf that holds it, and the instructions round it
cd "$(dirname "$0")/.."; f=$(grep -i ' t ' build/$1.sym | sort | awk -v a=$2 '$1<=a' | tail -1 | cut -d' ' -f3); echo $f; /opt/homebrew/opt/llvm/bin/llvm-objdump -d --no-show-raw-insn --disassemble-symbols=$f build/$1.elf.all | grep -B${3:-6} -A3 " *$2:"
