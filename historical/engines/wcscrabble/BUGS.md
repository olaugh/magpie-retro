# Faults of Wayne Christopher's Scrabble 1.0
| # | fault | effect | in matches |
|---|---|---|---|
| C1 | a new blank counts in full in crosswords | wrong choice | kept |
| C2 | a blank played through is an ordinary letter afterwards | wrong choice | kept |
| C3 | the premium square under a new tile counts in a crossword only if the tile is its first letter | plays valued too low | kept |
| C4 | `validlocation` ignores the direction: the first word can miss the centre | illegal play: 15 forfeits in 200 games | kept in `wc_original`, mended in `wc_line` |
| C5 | one byte written behind `lbuf` with 15-letter words | on the Mac the compiler's own guard stops the program (75 of 80 games); with the guard off, no crash in 200 games. We cannot tell for his machine, but the byte normally falls into padding | guard off in `wc_original`; mended in `wc_line` |
| C6 | leaves the game when it finds no play | - | a pass, by our front end |

`PATCHES=no OUT=wc_original CFLAGS=-fno-stack-protector sh build.sh` builds it as he sent it out. Against Crab (TWL98, double, 200 games, same tiles): as released 83.5 wins, repaired 93.5.
