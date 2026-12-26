#!/bin/zsh
# tools/run.sh PROGRAM [options] [commands]: emu/drive with that program and its symbols, niced, two minutes at most
d=${0:A:h:h}; p=$1; shift
exec nice perl -e 'alarm shift; exec @ARGV' ${T:-120} $d/emu/drive $d/build/$p.j64 -sym $d/build/$p.sym "$@"
