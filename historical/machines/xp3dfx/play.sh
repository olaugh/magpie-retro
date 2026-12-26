#!/bin/zsh
# Windows XP on a Pentium II 333 with a 3dfx Voodoo3 3000, for Scrabble 2005 Edition; no network card
d=${0:A:h}; exec open -n -a /Applications/86Box.app --args -P "$d" -L "$d/86box.log" "$d/86box.cfg"
