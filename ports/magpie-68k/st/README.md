# MAGPIE for the Atari ST

`disks/`: `NWL23.ST` and `CSW24.ST` (720 KB, start by themselves; or open `MAGPIE.PRG` on the desktop), `EXTRA.ST` (the rated players of CSW24, which need 2 MB).
Each disk has a serial number made of its contents (`tools/exe/mkst.py`): TOS knows by it that another disk is in the drive. If a game cannot be saved at its end or on leaving, it says so and asks.
Old MAGPIE.SAV files are read: what has come since is in bytes that were 0 (`src/store.c`, Head), and the simulations of the other side at the file's end.

* Title: YOU VS MAGPIE or MAGPIE VS MAGPIE, with a level for each side and a pace. Watching: SPACE pauses and goes on, ENTER makes one step, F10 has pace, unseen tiles, options, save, NEW GAME.
  It thinks first, then the last play stands for its time, counted from when it was made; the clocks run only while it thinks. In the summary TAB shows the other side.
* Ctrl+N, or NEW GAME in the menu, asks: YES, NEW GAME / REVIEW GAME / CONTINUE GAME.
* Options: PLAYS WITH BRACKETS (as shipped) or PLAYS STYLED (not on the monochrome monitor); SIM 10, 20, 50, 100 ITERS EACH or WITHOUT END: how long a turn is simulated. ENTER in a turn, CTRL M in the summary: as much again.
* The review's list is sorted by WIN% after every sample; under it the gap to its first play, and the rule over it is the simulation's bar.
* Settings are saved on QUIT without a game too, if they have changed; a game that is on the disk stays there.
* Changing the lexicon keeps the last game: its line comes back with its own lexicon (on a floppy it is saved first, before the other disk is asked for). MAGPIE.SAV holds the game's lexicon and, apart from it, the title's.
* A word file that is not whole gives CANNOT READ, and the words in memory stay. If there are none left, TRY AGAIN or QUIT: there is no title without words.

For a hard disk put `MAGPIE.PRG` in one folder with the files of `hd/` that the Makefile makes: both lexica, and the whole leaves, read when there is memory for them.

    make COMMON=/path/to/common          (a frozen copy, the same that engine2/build was made from) the program, the disks, hd/ (in B, /private/tmp/claude-501/m68k/st unless given)
    test/mk.sh                           the same, and Hatari with this directory's robot, and the referee
    test/games.sh NWL23 1 2              seed 1, two whole games, everything checked; options: test/referee.c
    test/games.sh NWL23 1 1 rules=1 first=2 clk=1    (the clock is needed) each rule of DESKTOP.md;  fuzz=5000: keys and clicks without sense
    test/games.sh NWL23 1 1 watch=1 level2=3         MAGPIE against itself: every play of both sides, pause, step, pace, menu, saving, going on, both reviews
    ... review=9: REVIEW GAME after 9 turns; styled=1; each=1: 20 samples each; stop=8, then resume=1 with the same disk image (-- --disk-a FILE): the saved game
    MON=rgb ... screen=2                 the color monitor; 320x200. ROM=etos192uk.img: 50 Hz. EXACT=1: with the whole leaves

| `src/` | |
|---|---|
| `main.c` | finds the monitor, opens the screen |
| `desk.c` | the game: events, the typing arrow, the move box, dragging, clocks, review. In the place of common/app.c |
| `side.c` | the panel, the message, the hints, the move box |
| `store.c` | words, leaves, MAGPIE.SAV |
| `nerf2.c` | what differs between the lexica in the engine: the rated players, and the 13 numbers `pegadj` |
| `limits.h` | how long MAGPIE may think |
| the rest | copies from tools/mach and tools/draw; the changes are named at the top of each. `sim.o` is made here, not taken from engine2: ten samples for each play first |
