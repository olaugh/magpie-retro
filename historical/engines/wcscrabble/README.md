# Scrabble 1.0 by Wayne Christopher, Berkeley, March 1989
Label C (original source with patches), dictionary D: his own list was never sent out ("most of /usr/dict/words"), so it plays the match lexicon. Interface: a line program of ours in place of his curses screen. His licence allows changed copies as long as his notice stays.
`sh build.sh` makes `work/wc_line` from the files in John's second collection (`Wayne-Christopher-1989.zip`, unpacked in `work/`; Toal's copies, which differ from the original in two broken lines of comments and prototypes and in a removed `strstr`).
**How it plays:** the highest score by its own count, the first found among equals, no leave, never exchanges. It tries every square, direction and length and looks up all choices of letters in a table keyed by their counts.
**Its own bugs, kept, because they change its choice:** a new blank counts in full in crosswords; a blank that is played through is an ordinary letter afterwards; the premium square under a new tile counts in the crossword only if the tile is that word's first letter. In 100 games it misjudged 146 of its 1,250 plays, 121 of them too low.
**Patched:** `validlocation` let the first word miss the centre (illegal for any opponent); one byte written behind an array with words of 15 letters.
**Changed by our front end:** he leaves the game when he finds no play; here that is a pass.

All faults: `BUGS.md`. Two builds: `wc_original` (as released, forfeits illegal plays) and `wc_line` (C4 and C5 mended).
