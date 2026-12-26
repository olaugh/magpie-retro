# MAGPIE on the IBM PC 5150

The whole game for an 8088 at 4.77 MHz, no coprocessor, 640 KB, in real mode: CSW24 and NWL23 complete in memory, one level, full strength. It has run on 86Box's 5150 (Oct 1982 BIOS) and in DOSBox-X, never on a real one, and only under FreeDOS's 8086 kernel, not under PC DOS.

## Files

`tools/mkdist.sh OUT TABLES` makes them all; `dist/` holds the set that was tested.

| | |
|---|---|
| Hard disk | the directory `MAGPIE`: `MAGPIE.EXE` (92 KB), `MAGPIE.FNT` (27 KB), and for each lexicon `NWL23` or `CSW24` a `.LV8` (31 KB) and a `.PDW` (297 or 414 KB). One lexicon is enough |
| Floppies, 360 KB | two for each lexicon: `N1.IMG`, `N2.IMG` or `C1.IMG`, `C2.IMG`. Disk 1 starts the computer by itself. With one drive the game asks for the other disk; with two, disk 2 may be in either |

`MAGPIE.CFG` and `MAGPIE.SAV` appear beside the program. From a hard disk a game is saved whenever you think for a second and a half, and when you leave; from floppies with Ctrl+S and when you leave. If a disk is full or write-protected it says CANNOT WRITE THE FILE, and before it leaves without the game saved it asks: TRY AGAIN or LEAVE ANYWAY, Esc to go back.

## Switches

`/MODE:CGA640|CGA320|HERC|EGA|VGA`, `/LIGHT`, `/DARK`, `/LEX:NWL23|CSW24`, `/NOMOUSE`; `/?` lists them. On a CGA it starts in 640x200, black and white. The mode can be changed under OPTIONS in mid-game. A mouse needs a driver such as `MOUSE.COM` and is never required. F1 shows the keys.

## Memory

The program takes 128 KB with its data and stack, the leaves 31, the words 297 (NWL23) or 414 KB (CSW24), the letters of the screen mode 2 to 8. What is left, 2 KB at least and 64 at most, is a table that makes searches with a blank faster; its size never changes a play. So CSW24 needs about 580 KB free, NWL23 about 465. In `CONFIG.SYS` keep to `FILES=8`, `BUFFERS=4`, `STACKS=0,0`, `LASTDRIVE=C`. Resident programs and network drivers may not fit beside it. If it is too much, the title says TOO LITTLE MEMORY.

**On 256 KB** neither lexicon fits. From the design's figures it would take words of 2 to 8 letters only (NWL23 141 KB, CSW24 185 KB), leaves of up to 3 tiles, a program of 65 KB in overlays, probably no review, and the person's longer words checked on disk. That is not built.

EMS is not used.

## How long things take

Emulated 5150, NWL23 from a hard disk, 12 games. An emulator gives a real machine's times only roughly.

| | CGA 640x200 | CGA 320x200 | Hercules |
|---|---|---|---|
| typing arrow moves | 55 ms (longest 233) | 57 (262) | 62 (251) |
| letter in the move box | 62 (177) | 70 (174) | 62 (188) |
| tile laid | 109 (192) | 116 (245) | 123 (296) |
| mouse pointer | 21 (120) | 25 (109) | 26 (122) |
| another panel, such as a menu | 0.7 s (2.1) | 0.8 (2.4) | 0.8 (2.3) |
| next line or turn in the review | 1.4 s (3.1) | 1.3 (2.6) | 1.6 (3.2) |
| everything drawn anew | 1.1 to 1.2 s | 1.1 to 1.2 | 1.3 to 1.5 |

MAGPIE's answer, from the key that ends the person's turn until its play is on the screen: 3 s in the middle, 5 s or less in 9 of 10, 20 s at most. With little memory left, as with CSW24, a turn with a blank takes up to 16 s.

From the start to the title: hard disk about 6 s; two floppy drives 51 s with NWL23, 59 s with CSW24. The computer's own start comes on top.

## Clocks

Games of 5, 10 or 25 minutes a side, or untimed. Each of MAGPIE's searches may take an eighth of its time left, 15 seconds at most; with the bag empty a quarter, 30 at most. The timer's interrupt then ends it with the best play so far.

In games of 5 minutes MAGPIE had more than 4 minutes left at the end. Started with 30 seconds for the whole game it ended with 10 to 12, with 10 seconds with 4. What the limit does not cover, drawing and choosing, is about a second a turn, so with one or two seconds left it could still lose; no real game comes near that.

## The review, and what it lacks

After a game, or for any turn, it grades the person's plays, shows the 5 best and simulates. Compared with the other versions:

* 5 best plays, not 10 or 12; a simulation compares 6.
* A sample of one play takes about 4 seconds. The first grades come from the search alone; 25 samples for each of the person's turns take some 20 minutes. Any key interrupts.
* While a turn is simulated the board shows each sample: the play looked at, then the replies as they are found, in a look of their own (2 colors: a wide checkered edge; 4: framed, not filled; 16: blue). They take 0.2 seconds of a sample (Hercules 0.3): 3 to 11 percent, the most where samples are short. SHOW SIM PLAYS OFF under OPTIONS leaves the turn's own board standing. A line chosen in the list meanwhile shows its play for 5 seconds or a little more; after the simulation the play marked stands on the board again.
* A blank in a sample stands for its 4 likeliest letters; two blanks on a rack for 12.
* Endgames: up to 24 searches a position; no search with one tile in the bag.
* One level, so none to choose.

## Building and testing

    COMMON=../../common tools/buildgame.sh OUT       MAGPIE.EXE and MAGPIE.FNT; TABLES=dir after the word files changed
    ROBOT=1 tools/buildgame.sh OUT                    ROBOT.EXE, with the test's player in it (src/robot86.c says what its variables mean)
    ROBOT=1 tools/buildgame.sh OUT -DROBOT_SMALL       the same with fewer tests, for CSW24: the whole ROBOT.EXE leaves it no room
    tools/hd5150.sh, tools/fd5150.sh                  run it in 86Box from a hard disk or the floppies
    host/checkgame.sh TABLES OUT                      builds the referee: own rules, own word list, every search, grade and simulation done again
    tools/ram2png.py DIR PREFIX                       pictures of a run
