#!/bin/sh
# compare simulated turns with the recorded real Picotron ones; $1 = folder with the .bin data
mkdir -p out
for b in 0 1 2; do for k in time fast; do [ -f turns/$k$b.lua ] && { /usr/bin/time -p ./picosim -d "$1" turns/$k$b.lua > out/$k$b.txt 2> out/$k$b.t & }; done; done; wait
python3 check.py
