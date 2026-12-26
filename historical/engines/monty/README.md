# Monty Plays Scrabble (Ritam)

State on 25 December 2026: READY FOR THE ROMS, NOT DELIVERED. The original firmware has NOT been run here: the ROMs are proprietary, were not fetched, and John supplies them. MAME 0.289 is built with its unmodified Monty driver. Keys, display reading and freezing work on real MAME, proven with a small test program of our own, not with Monty.

## What John does with his dumps

1. Put the dump files in any folder, for example `~/monty-dumps`. File names do not matter; files are recognised by content, and only copied.
2. In a terminal: `cd ~/sources/retro-scrabble`
3. Look first: `python3 engines/monty/check_roms.py ~/monty-dumps`. It says of every file whether it is one of the four known ROMs, and which machine is complete.
4. Start with the opening script: `engines/monty/run.sh ~/monty-dumps mmonty automation/monty/start-game.txt`. It learns the letter shapes and shows the display. The script follows the manual and may need changes, because nobody here has seen the real prompts.
5. Play by typed lines: `engines/monty/run.sh ~/monty-dumps`. The commands are at the top of `automation/monty/monty.py`; Ctrl-D ends it and the game with it: type `SAVE name` first, and `LOAD name` next time. A mistyped line is only reported. For the 1983 machine add `monty` after the folder.

| Dumps in the folder | What happens |
|---|---|
| Master Monty main ROM and modules 1, 2 | `run.sh FOLDER` starts Master Monty, up to 56,000 words. This is the wanted set |
| Monty (1983) main ROM and modules 1, 2 | `run.sh FOLDER monty` starts it, 44,000 words. Without the word `monty` it says that Master Monty is incomplete |
| Both main ROMs and both modules | both work |
| A main ROM, one or both modules missing | not started; the missing files are named. MAME itself refuses too. `run.sh --empty-modules FOLDER [monty]` puts a file full of FF in place of each missing module, an empty socket, and starts with the built-in words, 24,000 or 12,000. How the real firmware takes this is unknown; if it behaves oddly, switch the modules off with Option, M. MAME prints WRONG CHECKSUMS for these files, which is expected |
| Modules but no main ROM | not started |
| A changed, cut or doubled dump | not accepted; the reason is printed. A doubled one can be cut to its first half |

No window opens and there is no sound; the display comes as text. Game transcripts go to `game-records/monty`, ROM copies and learned letters to `disk-images/monty` (never published).

## Author, version, provenance

- Documented: the ICGA table lists "Monty Plays Scrabble", USA, Robert Walls, fifth with 1 point of 24. By pairing: Crab 0-6, Tyler 0-6, Quetzal 0-6, "Scrabble" 1-5. No hardware, version or game scores are given. [Tournament](https://www.game-ai-forum.org/icga-tournaments/tournament.php?id=131), [program](https://www.game-ai-forum.org/icga-tournaments/program.php?id=386)
- Documented: Walls, from Iowa, founded Ritam. [Super Chart Island](https://superchartisland.com/computer-scrabble/) The manual gives the company's address as Fairfield, Iowa. He is named as programmer in the main ROM of the 1987 Master Monty. [Handheld Museum](https://my.handheldmuseum.com/Misc/RitamMasterMontyPlaysScrabbleBlue.htm)
- Documented: after 1987 it was sold only as a handheld. [Scrabble FAQ](https://ftp.lip6.fr/pub/doc/faqs/games/scrabble-faq/general)
- Documented, and the best period source: Appel and Jacobson's 1988 paper (`original/documents/aj.pdf`) says Monty was sold for several microcomputers and as a handheld, and that at its highest level it uses 44,000 words and takes about two minutes a move.
- Inference, medium: the 1989 entry was a handheld.
- Inference, low: it was Master Monty (the newest model). Nothing found says so. Against it: the paper's 44,000 words fit the 1983 Monty with both modules, not Master Monty's 56,000. The paper describes the product, not the Olympiad entry, so this does not settle it.
- Unknown: whether the word modules were fitted, the level, who operated it.
- Reconstruction decision: use `mmonty` with modules 1, 2 and 3 on (56,000 words), level E, and call it "a Ritam Monty of the period", not the tournament machine. The second configuration is `monty` with modules 1 and 2 on, level D: it matches the 1988 paper, and its two minutes a move are a check on the emulation.

## Models

| | Monty (`monty`) | Master Monty (`mmonty`) |
|---|---|---|
| Year | 1983 | 1987 |
| CPU | Z80, 3.58 MHz ceramic resonator | same |
| RAM / main ROM | 2 KB / 16 KB | 2 KB / 32 KB |
| Display | 40x32 LCD, two SED1503F | same |
| Words built in | 12,000 | 24,000 (the added 12,000 are called module 3) |
| With modules 1 and 2, 16,000 words each | 44,000 | 56,000 |
| Levels | A-D | A-E |

There is no operating system. Compiler and source are unknown. Sources: MAME's `monty.cpp` and the manual. The vocabulary is based on the Official Scrabble Players Dictionary according to the manual. The FAQ gives other sizes, 20,000 and about 40,000.

MAME's driver notes say that Master Monty units are hand-modified: chips and wires added to the original board, in the old case or a blue one.

Home computer versions: Ritam's program began in 1980, later came to Apple computers, and a Commodore 64 one by Leisure Genius appeared in 1984 ([Super Chart Island](https://superchartisland.com/computer-scrabble/)). The FAQ names the IBM PC and Apple II, and `original/documents/scrabble.html` the TRS-80. They are different programs and are not used here.

## Labels

None is earned yet. These are planned for when verified ROMs run:

- Engine: B, but only by inference. The ROMs are an authentic Ritam period release. That it is the same engine as the 1989 entry is not proven, because model, modules and level are unknown. A cannot be claimed.
- Dictionary: B, with the same doubt; it is in the same ROMs.
- Hardware: emulated by MAME; the machine is a documented period model.
- Interface: B, the original firmware's keys and display. The control layer is modern and outside the machine.

## What the driver does (MAME 0.289, read; keys, display and sleep also tried with our program)

- `monty`: ROM 0000-3FFF, module 1 at 4000, module 2 at 8000, RAM F800-FFFF.
- `mmonty`: ROM 0000-77FF, RAM 7800-7FFF, module 2 at 8000, module 1 at C000. The last 2 KB of the 32 KB ROM are hidden by the RAM.
- Keys: 30 (26 letters, Enter, Erase, Option, Blank) in a matrix of six ports by five bits, read through I/O address bits 0-5, active low.
- I/O writes: ports 00-03 set the beeper (bit 0) and choose the LCD chip (bit 1); ports 80-FF write the LCD RAM.
- Sleep: the program executes HALT. A key press during HALT pulses RESET, and RAM is kept.
- RAM is not saved when MAME ends, so a game must be kept with a save state.
- MAME needs all three files of a set, modules included (seen: it names the missing ones and stops). A file with other contents only gives a warning. Modules can be switched off in the game with Option, M.

## ROM files

| File | Bytes | Chip | CRC-32 | SHA-1 |
|---|---|---|---|---|
| master_monty_main.bin | 32768 | 27C256 | bb5ef4d4 | ba2c759e429f8740df419f9abb60832eddfba8ab |
| monty_main.bin | 16384 | 27128 | 720b4f55 | 0106eb88d3fbbf25a745b9b6ee785ba13689d095 |
| monty_module1.bin | 16384 | 27128 | 2725d8c3 | 8273b9779c0915f9c7c43ea4fb460f43ce036358 |
| monty_module2.bin | 16384 | 27128 | db672e47 | bb14fe86df06cfa4b19625ba417d1a5bc8eae155 |

Master Monty needs the first and the two modules; Monty the last three. No source with a stated licence was found. The Handheld Museum offers dumps without one, so using them is John's decision.

## Build and run

    engines/monty/build_mame.sh check     # only looks for the tools
    engines/monty/build_mame.sh           # unmodified Monty driver; done
    engines/monty/build_mame.sh test      # our test machine, in a second tree; done
    python3 tests/monty/test_monty.py     # without MAME, under a second
    python3 tests/monty/test_mame.py      # on real MAME, about 15 seconds

The builds are `emulators/src/mame-monty/mame/monty` and `emulators/src/mame-monty/mame-test/mtytest`. Nothing was installed.

No window: `-video none` is not enough on a Mac, because MAME still makes and raises a window. `monty.py` therefore selects SDL's dummy video driver through the environment; MAME's `-videodriver` option comes too late for SDL3. Seen with MAME: its log says "Current Videodriver: dummy", and one look at the Mac's window list while it ran showed no window, no Dock icon and no focus for it. The normal tests never ask for that list. `MONTY_WINDOW_LOOK=1` allows one look; do not put it in a loop, that is what logged John out on 25 December.

## Our test program (not Monty)

`patches/monty/mame-0.289-mtytest.patch` adds a machine `mtytest`, a renamed copy of the hardware in `monty.cpp`: 30 keys, Z80 at 3.58 MHz, 2 KB RAM, the same LCD chips, Master Monty's memory map. Reason: to test the control layer without Ritam's ROMs. It is applied only to the second tree. The program, `patches/monty/testrom/mtytest.s`, and its letters are ours; it is assembled with the sdasz80 in `~/sources/dec24-consoles/tools-dl`.

Proven with it on real MAME:

- all 26 letters, Blank, Erase, Enter, Option and Z with Option arrive by port and bit; letters are learned and read back as text;
- the machine stands still while the host thinks: 3 seconds of waiting, not one frame;
- every changed picture is reported whole, and a flashing cursor is told from a steady display;
- sleep (HALT), waking by a key with RAM kept, save states, snapshots, transcript;
- the same program, under Ritam's file names, also runs on the unmodified `mmonty` driver through the same control layer, with MAME's warning about wrong sums;
- without ROMs the unmodified driver names exactly the missing files; names, sizes and sums in `check_roms.py` equal `monty -listxml`.

Real MAME showed two faults, now corrected: a wrong call in `monty_link.lua` stopped it at the first frame, and after such an error MAME ran on at full speed for ever, ignoring a normal kill. An error now ends MAME, and ending `monty.py` ends it too.

For the real firmware see the whole games below.

## Rules for a referee, from the manual

The manual has the original Monty instructions and a shorter Master Monty section, which says the original ones apply with a few differences. Rules marked (original part) are not repeated for Master Monty and are unconfirmed there.

The [scanned manual](https://archive.org/details/master-monty-manual-01-images) was read as machine-recognized text, so prompt wording must be checked on the machine.

1. "Who sits left of Monty?": type a name, Enter. Enter alone ends the list.
2. "Who goes first?": a name and Enter, or Option for Monty.
3. "Draw your own tiles?": Y. The referee then controls the bag.
4. "Skill level?" (asked after the first rack): A-E (Monty: A-D). Longest word considered: A 6, B 7, C 8, D 9 letters, E no limit. A and B also limit the score. R restricts the initial letters he searches; do not use it.
5. When asked for Monty's tiles, enter the number of tiles shown, then Enter. "-" (Blank key) is a blank.
6. The opponent's play: type the whole main word including letters on the board, Enter, then A (across) or D (down). The word flashes; move it with the arrows (C up, M down, G left, I right), then Enter. The score follows: Y accepts, N challenges.
7. Monty's play: he shows the tiles used; Enter shows the place; the down arrow shows the rest of a long down word; the Blank key shows what blanks stand for; Enter gives the score; Y accepts.
8. Options (Option, then a letter): P pass, X exchange, S scores, L level, M modules, Q sound, H hint, E end of game. T, tiles left: Master Monty only. W, set up a position, and Z with Option to restart: (original part). On Master Monty check with M that modules 1, 2 and 3 are all on; the manual text gives no default for module 3.
9. Do not press Option while he thinks: it makes him play the best move found so far.
10. End: when a player is out and the bag is empty, he asks for the remaining tiles and settles the scores.

Monty may challenge a word he does not know. The referee answers whether it is legal, and Monty loses his next turn if it is. The FAQ reports that he sometimes changes the letter of a played blank, so the referee must compare the board after each turn.

## Known differences from 1989

Not known, because the machine used is not documented.

## Whole games on the original firmware (25 December 2026)

`automation/monty/game.py` is the referee: it holds the bag, types every tile and word, keeps its own board and score, and compares both with Monty's memory (read only) and display at every turn. An unknown screen stops the game. `summary.py FOLDER` totals the games.

48 games against the fast copy of Crab, which was given Monty's own word list instead of its historical one, so this is a test and not a historical result. Highest skill level. The board agreed after every Monty move, and the final scores of referee and Monty agreed in all 48. Every one of Monty's 698 words is in the decoded lists; 313 come only from the modules, so both were in use.

| Model | Games | Won-lost | Mean score | A move: median, longest | Monty's thinking in a game |
|---|---:|---:|---:|---:|---:|
| Master Monty, level E | 24 | 16-8 | 381-370 (+12 +-21) | 226 s, 632 s | 53 min (41 to 71) |
| Monty, level D | 24 | 7-17 | 322-366 (-44 +-15) | 146 s, 284 s | 37 min (33 to 44) |

Times are the machine's own, to the next half second. The 1988 paper's "about two minutes" fits Monty; Master Monty is slower. The records are in `game-records/monty/crab`, the opening pictures in `screenshots/monty/opening-moves.png`.

What the screens showed, beyond the manual:
- The skill level is asked after the first rack, and one letter is enough.
- Each new word is shown with its points and wants a Y ("..." means more), then "TOTAL SCORE". A play that makes one word has no total.
- After a bingo by the opponent Master Monty says YOU'RE A GENIUS. It goes by itself.
- Monty's tiles are listed in the order of the squares, "-" for a blank. The letter O is also the digit 0.
- Keys sent before a prompt has settled are lost.
- When neither side can move, Monty passes for ever. The referee then ends the game with Option E.
- Memory: board at base + 16 x row + column (base 7800 on Master Monty, F800 on Monty); column and row of a word being placed at 7E6B and FE77. The character table is in the ROM (`rom_font.py`).

## Open
- Not seen yet: Monty exchanging tiles, a challenge by either side, Monty changing the letter of a played blank.
- Monty against Toal's program, ACBot, and Crab with its own word list.
