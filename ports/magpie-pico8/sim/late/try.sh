#!/bin/zsh
# try.sh <pos> <out> <variants K,P,trim,old/...> <clocks>: try.lua in 6 parts at once
for k in {0..5}; do nice ../p8sim ../../p8/build/magpie_nwl.p8 try.lua $1 6 $k $3 $4 > $2_$k.txt & done; wait
