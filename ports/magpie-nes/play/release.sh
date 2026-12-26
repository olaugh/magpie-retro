#!/bin/zsh
# release.sh: a copy of common/ as it is now (others work on it), and from that one copy both the ROMs and the robot that checks them, so that the two cannot be of different ages
cd "$(dirname "$0")"; mkdir -p build/common/build; cp -p ../../common/*.[ch] build/common/ && cp -p ../../common/build/*.h ../../common/build/*.wk build/common/build/ && export COMMON=build/common && python3 -I build.py && test/mk.sh || exit 1
(cd build/common && cat *.[ch] | md5); md5 -r build/magpie_*.nes; diff -rq ../../common build/common | grep differ; true
