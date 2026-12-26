# MAGPIE for the TurboGrafx-16 / PC Engine

A crossword game against the computer, with a review of the game and simulation afterwards. A plain 1 MB HuCard holds the game and one dictionary: a CSW24 card and an NWL23 card. It has run only in emulators, never on a real console. DESIGN.md has the decisions, the measurements and what is missing.

## Build

    make -C game          # build/magpie-CSW24.pce and build/magpie-NWL23.pce
    make -C game mine     # build/magpie-mine-CSW24.pce and -NWL23.pce: vowels first, blanks upper case with a red outline, plays styled

It needs llvm-mos in ~/sources/llvm-mos-dl, ca65 and ld65, a C compiler and Python 3, and the word lists that the trial copied from ../magpie-nes/engine: build/*.nw, build/*.lv8, common/build/*.wk. The cards hold word lists that are copyrighted: not for publishing.

## Play

Open a .pce file in any PC Engine emulator, as a HuCard, with the two-button pad. There is no play.sh of its own yet. The picture is 320 points wide: let the emulator show it 4:3.

## Buttons

| | Your turn, on the board | Your turn, on the rack | Review of a turn | The computer plays itself |
|---|---|---|---|---|
| pad | moves the cursor; down from the last row: to the rack | left, right: choose a tile; down: turns the arrow; up: back to the board | left, right: a turn; up, down: a play | left, right: pace |
| I | goes to the rack for a tile; on a tile just laid: lifts it | lays the tile | rate, simulate, stop, more | pause, go on |
| II | takes the last tile back | the same; with none laid, back to the board | back to the summary | one step |
| SELECT | turns the arrow | mixes the rack | | |
| RUN | menu; with tiles laid PLAY is its first line | the same | options | menu |

A blank asks for its letter. The menu has PLAY, EXCHANGE, PASS, UNSEEN TILES, MIX RACK, TAKE BACK, OPTIONS and NEW GAME, which asks: YES, NEW GAME; REVIEW GAME; CONTINUE GAME. Before the first play it starts at once.

The title sets: you against MAGPIE or MAGPIE against itself, the level (rated 1000, 1400, 1800, 2200, or full power), who starts or DRAW FOR FIRST, and the clock (untimed, 5, 10, 25 minutes).

OPTIONS: colors dark or light, premium labels, points on tiles, rack A to Z or vowels first, blanks lower or upper case, plays with brackets or styled, 1 to 4 plies of a simulation, the simulated plays on the board.

## After the game

Press any button to review. The turns are rated by equity first. The summary then simulates them one after another to 10 iters a play whenever it is left alone, some 13 to 40 minutes for a side's game; any button interrupts, and nothing is lost. SELECT MORE adds as many again. I looks at the turn chosen: I SIMULATE there goes on from where it stood.

## Saving

A HuCard has no memory of its own. MAGPIE saves where the console has backup RAM: a CD unit, a Duo, a TurboBooster Plus, a Backup Booster, some flash cards; many consoles have none, and then all works but nothing is kept.

- Kept: the options and the title's choices, and the last game, after every play. LAST GAME in the title goes on with it, or opens the review if it was over. A new game replaces it with its first play.
- Not kept: grades and simulations, which are made again; the time of a turn that was not finished; what comes after turn 48 (the longest of 700 games had 37). A game saved by the other dictionary's card is not offered.
- It takes 795 bytes of the 2 KB that all games share, 68 for the options alone if there is less room, else the title says NO ROOM TO SAVE. Other games' files are never touched. If the memory was never set up, the title offers SET UP SAVING and asks before it erases anything.
- In emulators: Geargrafx needs its backup RAM setting switched on; Mesen has it unless switched off.

## Tests

    make -C game test       # a robot plays 48 games by the pad and reads the screen back, about a minute and a half
    make -C game mash       # any buttons at all, two minutes
    make -C game saves      # the power cut in games, by the robot; and a game saved and read back in three emulators
    make -C game emus       # a whole game and its review against Mesen's and Geargrafx's cores, five minutes; once before: tools/emus.sh
    make -C game pictures   # pictures/game-*.png, and the gaps in the review's table

`game/test/run.sh N FIRST` plays other games. The robot (`game/test/robot.c`) does every search, simulation and grade again with the same C on the Mac and compares; it reads letters, scores and clocks from video RAM. `build/robot_CSW24 CSW24 1000 1010 -shots PREFIX` keeps a picture of each kind of screen.
