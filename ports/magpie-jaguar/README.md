# MAGPIE for the Atari Jaguar

A crossword game against the computer, with review, simulation and heat maps, as a cartridge image for the Atari Jaguar. The game runs on the 68000;
the search for plays runs on the graphics processor (GPU). It has been run only in an emulator (Virtual Jaguar), never on a real console. DESIGN.md
has the decisions, the measurements and what they are worth.

## Build

    make build/magpie.j64                 # the cartridge, 3 MB (2.67 MB used), NWL23 and CSW24
    make -C emu play drive                # the emulator, in a window and without one

It needs the m68k-elf GCC, Python 3 and, for the window, SDL2. The start code, the assembler for the two fast processors (tools/jasm.py) and all that
talks to the hardware are this project's own. No Atari ROM is used or needed: the emulator starts the program without one. A real console checks a
cartridge's encrypted header, which this image does not have. The image holds the word lists, which are copyrighted: not for publishing.

## Play on the Mac

    ./play.sh                    # full: the whole screen; fast: quicker than a console; pal

| Jaguar | Keyboard |
|---|---|
| pad | arrows |
| A, B, C | X or space, C or backspace, Z or A |
| 0 to 9, *, # | 0 to 9, -, = |
| OPTION, PAUSE | return, P |

F turns the whole screen on and off. The settings are kept in saves/magpie.ee.

## Buttons

| Button | Your turn | Review |
|---|---|---|
| pad | moves the arrow | up, down: a play |
| 1 to 7 | lays that tile of the rack | |
| A | picks a tile, lays it | rate; simulate; more |
| B | takes back; held: all | back |
| C | with tiles laid plays the move, else turns the arrow | heat map |
| 0 | turns the arrow | solve the endgame |
| 8, 9 | mixes the rack; unseen tiles | |
| *, # | the turn before, after | the turn before, after |
| OPTION, PAUSE | menu; stops the clocks | options |

While the computer plays itself: C pause, 0 the next play, * the turn before.

Settings are written to the cartridge's serial memory (EEPROM). Games are not saved: it holds 128 bytes.

## Tests

Checked 25 December 2026 after a fix in `common/sim.h` (endgames in the review got no searches): four robot games, both lists, 0 BAD.

    make build/robot.j64                  # plays whole games by the buttons, reads the board and the texts back
    tools/run.sh robot f 30 poke robot_v SEED poke robot_v+4 GAMES poke robot_v+8 LIST poke robot_v+12 WATCH poke robot_go 1 u robot_done 1 200000
    make build/benchN.j64 build/benchC.j64
    tools/bench.sh N 60 19 0 -dram -pipe -blit

tools/bench.sh LIST POSITIONS WHAT SAMPLES; WHAT adds up: 1 the best play, 2 the ten best, 4 simulations, 16 on the GPU, 32 on the DSP, 64 print the plays,
128 both at once (with 1 and 16). The options are the emulator's models of time. The sum of all plays must be the same for every processor.
