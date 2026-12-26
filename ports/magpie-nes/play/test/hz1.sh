#!/bin/zsh
# hz.sh ROM SYM ADDR I: one start in random state; what hz is
mkdir -p /private/tmp/claude-501/nes/play-home/hz$4; export NXHOME=/private/tmp/claude-501/nes/play-home/hz$4 HARD=1
perl -e 'alarm 60; exec @ARGV' /private/tmp/claude-501/nes/check/m/mr_CSW24 $1 $2 script 60 "=$3" | grep '^='
