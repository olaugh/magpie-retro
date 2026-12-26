#!/bin/zsh
# oldsave.sh [ROM SYM]: battery RAM that must not be taken for a good game on the Game Boy: a save of before (OLD=ROM SYM made it), bytes of the game changed, both copies damaged
cd "$(dirname "$0")/.."; export BOOT=../tools-dl/sameboy/build/bin/BootROMs; T=$(mktemp -d); L=(build/NWL23.gen.lex build/NWL23.gen.lvs); R=${1:-../magpie-gameboy/play/build/magpie.gb} Y=${2:-build/gb.sym}; [[ -n $2 ]] || tools/gbsym.sh; a() { awk -v n=$1 '$1==n{print $2}' $Y; }
game() { NOBOARD=1 STOP=9 tools/gbx $1 cgb f 700 R $2 $L 1 1 f 30 W $3 | grep stopped | cut -c1-20; }
# the clocks, at 8DB and in frames at 8DF, are saved every second and may be that much behind.
# look FILE WHAT 0|1: whether a game is offered, and if so whether it is one that was really played: that of good, or of the turn before (its turns are the first of good's)
look() { tools/gbx $R cgb L $1 f 900 b $(a mn) W $T/now | tr '\n' ' ' | python3 -I -c "
import sys; m=sys.stdin.read().split()[0]=='06'; g,o=(open(x,'rb').read()[:2754] for x in sys.argv[1:3]); l=lambda x,p: int.from_bytes(x[0x8db+2*p:0x8dd+2*p],'little'); same=g[:0x8db]==o[:0x8db] and g[0x8e1:]==o[0x8e1:] and all(0<=l(g,p)-l(o,p)<=1 for p in (0,1)); fewer=0<g[0xA2]<o[0xA2]
ok=(m==(sys.argv[4]=='1')) and (not m or same or fewer); print('right:' if ok else 'WRONG:', sys.argv[3]+':', 'no game' if not m else 'the same game' if same else 'the game of %d turns'%g[0xA2] if fewer else 'offers a game of %d turns that is not the one played'%g[0xA2])" $T/now $T/good "$2" $3; }
game $R $Y $T/good; look $T/good "as saved" 1
hurt() { python3 -I -c "
import sys; d=bytearray(open(sys.argv[1],'rb').read())
for x in sys.argv[3:]:
    a,n=(int(q,16) for q in x.split('+'))
    for i in range(a,a+n): d[i]=(d[i]*5+77)&255
open(sys.argv[2],'wb').write(d)" $@; }
if [[ -n $OLD ]]; then game ${=OLD} $T/old; look $T/old "a save of the version before" 0; fi
hurt $T/good $T/g1 0+a7; look $T/g1 "the game in play overwritten, its copies whole" 1
hurt $T/good $T/g2 0+a7 4950+20; look $T/g2 "and one copy too" 1
hurt $T/good $T/g3 0+a7 4950+20 7050+20; look $T/g3 "and both" 0
hurt $T/good $T/g4 0+60; look $T/g4 "only the tiles of the game in play overwritten" 1
