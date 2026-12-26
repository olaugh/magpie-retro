# h.sh DICT: the frozen engine and the two-way one for the Mac
set -e; cd /private/tmp/claude-501/twoway68/w; E=/Users/john/sources/dec24-consoles/magpie-68k/twoway68; C=/private/tmp/claude-501/dossnap/common
python3 -I $E/tools/patch.py $C/engine.c engine2.c
for d in $1; do F="-O2 -g -DHOST -DDICT_$d -w $X"
cc ${=F} -DFROZEN -I$C/host -I$C -o frozen_$d $E/test/pos.c $C/engine.c $C/game.c $C/nerf.c $E/test/stub.c
cc ${=F} -I$E/src -I$C -o new_$d $E/test/pos.c engine2.c $C/game.c $C/nerf.c $E/test/stub.c; done
