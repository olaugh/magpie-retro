#!/bin/zsh
# Before a restart: scratch-move.sh away. After it: scratch-move.sh back. /private/tmp may be emptied by macOS; build outputs of several ports live there.
# Only renames (same volume); never overwrites. The running Claude session's own folder is copied (APFS clone), not moved.
setopt null_glob dot_glob; T=/private/tmp/claude-501; K=$HOME/sources/claude-scratch-kept; S=-Users-john-sources-stockfish
case $1 in
away) mkdir -p $K; [[ -e $K/$S ]] || cp -cRp $T/$S $K/; for f in $T/*; do n=${f:t}; [[ $n == $S || -e $K/$n ]] && continue; mv -- $f $K/; done; echo "kept: $(ls -A $K | wc -l) things; still in tmp: $(ls -A $T)";;
back) mkdir -p $T; chmod 700 $T; for f in $K/*; do n=${f:t}; if [[ $n == $S ]]; then cp -cRpn $f $T/; continue; fi; [[ -e $T/$n ]] && { echo "already there, left in $K: $n"; continue; }; mv -- $f $T/; done; echo "in tmp: $(ls -A $T | wc -l); left in $K: $(ls -A $K)";;
*) echo "away or back"; exit 1;; esac
