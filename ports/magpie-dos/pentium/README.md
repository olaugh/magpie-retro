# MAGPIE for the Pentium MMX

For a Pentium MMX 233 under DOS, 32 bits, 192 MB of RAM for the full word map. Any mode from CGA to 1024x768 in 256 colors.

## Files in one directory

`MAGPIE.EXE`, `CWSDPMI.EXE`, `INTER.TXT` (license of the letters on the tiles), and for each lexicon `NWL23` or `CSW24`: `.LEX`, `.LVS`, `.WK` (4 to 5 MB) and `.WMP`, MAGPIE's own word map unchanged (122 or 171 MB). `make COMMON=... dist` fills `dist/`; `make COMMON=... data DEST=dir` copies the words. `MAGPIE.CFG` and `MAGPIE.SAV` appear beside them. A game is saved as `MAGPIE.TMP` first; if the power fails before that is renamed, the next start takes it from there.

| | NWL23 | CSW24 |
|---|---|---|
| free RAM needed for the word map | 127 MB | about 176 MB |
| left of 192 MB after loading | 61 MB | 13 MB |
| loading, 1997 disk of 5400 rpm (86Box) | 20 s | 26 s |

Without the `.WMP`, with too little RAM, with a damaged file, after Esc while it loads, or with `/NOMAP`, the game searches the word graph instead and the title says why. It needs about 8 MB then.

## Switches

`/MODE:CGA320|CGA640|HERC|EGA|VGA|S640|S800|S1024`, `/LIGHT`, `/DARK`, `/LEX:NWL23|CSW24`, `/SHARP` and `/SMOOTH` (antialiasing of the 256-color tiles), `/BANKED` (no linear frame buffer), `/NOMAP`, `/NOMOUSE`. `PLAYS STYLED` in OPTIONS shows plays by weight and color in place of brackets (not in CGA 640x200 and Hercules: too few colors). The mode also changes in OPTIONS, in mid-game; it goes back by itself unless kept within 15 seconds.

## Heat map

In the review of a game, Ctrl+M simulates a turn. The board then shows where tiles fall after the play that is marked, as MAGPIEdx does. Under the count of ITERS stands which turn it is (PLY 1 is the reply) and how many of the samples put a tile on the hottest square; while the marked play has under 100 samples, their number stands there too. Ctrl+H, or a click there, opens a menu: HEAT MAP ON or OFF, PLY, ALL PLAYS or BINGOS ONLY (plays of seven tiles). The menu also says why there is no map, if there is none: the turn has not been rated or not simulated, its samples were taken without a map (then Ctrl+M counts from there on), or memory is short. The choices are kept in `MAGPIE.CFG`; older files are read as before.

* 640x480, 800x600 and 1024x768 in 256 colors: the square takes the color, in 11 steps from yellow-green to red, MAGPIEdx's own colors to the precision of the VGA's 6 bits. A square that gets under 4% of the hottest one's tiles stays plain.
* VGA, EGA and CGA 320x200: dots of two of the screen's own colors over the square (`d_dots` in `screen/draw.c`, ordered dithering, 11 steps): first more and more amber (cyan on a CGA), then red in its place, up to all red. A premium square keeps its label with a thin line of its own color round it.
* CGA 640x200 and Hercules: more and more lit dots. There, and in CGA 320x200, premium squares lose their patterns while a map is shown, which would look like heat, and keep their labels.

Each of the person's turns keeps its map until it is simulated anew; MAGPIE's turns share one. A map is 77 KB, taken when first wanted. With less than 1 MB free there is none and the panel says NO HEAT MAP. Counting costs 1.9% of the simulation's speed in the model (2 plies, 384 samples).

## MAGPIE against itself

YOU VS MAGPIE in the title changes to MAGPIE VS MAGPIE. Each side has its level, and the pace is SLOW, NORMAL, FAST or STEP BY STEP. Space pauses, Enter plays one move, F10 is the menu. In the review Tab changes the side.

## Memory managers

The best is none: without HIMEM.SYS, CWSDPMI finds all of the memory by itself. Where a HIMEM.SYS is loaded, only what it gives out counts, and the one of MS-DOS 6.22 knows of 64 MB. Then the word map does not fit, the title says `MAP: 127 MB, HIMEM: 63`, and the game searches the word graph: the same plays, but by the table below 3 times slower without a blank and 20 to 60 times with one or two. Take the `DEVICE=...HIMEM.SYS` line out of `CONFIG.SYS`, or use a newer one (HIMEMX, that of Windows 98). `FREE:` in place of `HIMEM:` means the machine itself has too little.

CWSDPMI gives the word map 4 MB pages by itself. Under EMM386 or JEMM386, or with CWSPARAM's flag 8, it cannot, and by the timing model each lookup then costs 40 to 55% more. Start without them.

## Speed, NWL23, milliseconds

| | word map, 86Box | word map, model | word graph, 86Box | word graph, model |
|---|---|---|---|---|
| search, no blank | 1.16 (worst 2.4) | 1.35 | 3.84 (11) | 4.8 |
| one blank | 1.47 (3.8) | 1.64 | 31 (120) | 44 |
| two blanks | 1.59 (4.3) | 2.09 | 99 (359) | |
| simulation, one sample of one play, 2 plies | 4.3 | 4.7 | 12 | 26 |
| endgame, for each search | 0.08 | 0.09 | 0.13 | |

86Box has no data cache misses. The model (`../p5sim`) has them: 430TX board, SDRAM, L2 for the first 64 MB; a 430HX is similar or up to twice as slow where memory is waited for. The two time different sets of positions for one and two blanks and for simulations, so compare them only roughly. Nothing has run on a real machine.

## Tests

`host/wtest.sh` compares the two searches on the Mac. `host/game.sh` and `host/dosgame.sh` play whole games through keys and mouse events (Mac with sanitizers; DOSBox-X), and `host/check.c` goes over every turn, review and simulation. `host/heatcheck.c` counts the heat maps again from the same samples by looking at the board before and after each play, also with samples interrupted at random; `heatrobot.h` compares the picture with the counts. `robot.c` says what the variables mean; `STYLE=4` presses random keys and buttons, `EVENTS` of them, and starts again whenever that leaves the program.
