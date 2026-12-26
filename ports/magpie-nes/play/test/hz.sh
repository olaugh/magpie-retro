#!/bin/zsh
# hz.sh [N]: N starts from a random state, PAL and NTSC: what hz is (32: 50, 3c: 60)
cd "$(dirname "$0")/../build"; a=$(awk '$1=="hz"{print $2}' magpie_CSW24.sym); for p in PAL NTSC; do [[ $p == PAL ]] && export PAL=1 || unset PAL; seq ${1:-30} | xargs -P 1 -I{} ../test/hz1.sh $PWD/magpie_CSW24.nes $PWD/magpie_CSW24.sym $a {} | sort | uniq -c | sed "s/^/$p /"; done
