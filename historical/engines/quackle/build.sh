#!/bin/sh
# build.sh [VERSION]: work/quackle_line-VERSION from the untouched core files of that release, 0.91-1.1.0.
# Checked for memory and arithmetic: OUT=quackle_asan-0.97 CXXFLAGS="-O1 -fsanitize=address,undefined" sh build.sh 0.97
# 0.91-0.93 have no trademarkedboards.cpp (the real board); they get the one of 0.94.  Letters are chars, as in the Windows builds to 0.94 and all builds later.
# 1.0.1's files are those of 1.0 (only a data file is new).  The versions from 1.0 on need a newer C++.
cd "$(dirname "$0")"; V=${1:-0.97}; D=work/quackle-$V; case $V in 0.*) Q=${V#0.}; S=c++98;; *) Q=$(echo ${V}.0 | tr -d . | cut -c1-3); S=gnu++14;; esac; T=$(dirname $(find $D work/quackle-0.94 -name trademarkedboards.cpp | head -1))
sed "s#test/trademarkedboards.h#../$T/trademarkedboards.h#" quackle_line.cpp > work/ql-$V.cpp
c++ -std=$S -O2 -g -w -DQV=$Q -DQUACKLE_USE_WCHAR_FOR_USER_VISIBLE=0 $CXXFLAGS -include cassert -include cstring -include cstdlib -include climits -include cmath -include sstream -include fstream -pthread -I$D -I. -o work/${OUT:-quackle_line-$V} work/ql-$V.cpp $T/trademarkedboards.cpp $(ls $D/*.cpp | grep -v 'quackletest\|makedawg\|makeminidawg\|makegaddag\|loaddawg\|loadgaddag\|gaddagize')
