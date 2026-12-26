#!/bin/zsh
# builds Mesen's core as a static library, objects here; 2 at a time
S=/Users/john/sources/dec24-consoles/tools-dl/nes-mesen2; O=/private/tmp/claude-501/nes/mesen/o; cd $S
one='f=$1; o='$O'/$(echo $f | tr / _).o; [[ -s $o ]] && exit 0; case $f in *.c) clang -O2 -w -I. -c -o $o $f;; *) clang++ -O2 -w -std=c++17 -I. -ICore -IUtilities -c -o $o $f;; esac || echo FAIL $f'
{ find Core Utilities Lua -name "*.cpp"; find Utilities Lua SevenZip -name "*.c"; } | xargs -P 2 -I{} zsh -c "$one" x {}
echo done; ls $O | wc -l
