# STATUS, 26 December 2026, 09:32 (before the Mac's restart)

There is no playable game yet. The search works in the machine; the screens are written but have never been compiled.
The brief is `port-brief.md` (its rules bind: write only here and in /private/tmp/claude-501/lynx, no commits, nothing published, no windows on the owner's screen, no polling of the window server, at most 5 threads, `nice`). `DESIGN.md` is still the trial's; `README.md` and `play.sh` do not exist.

## The task
Turn the trials into a finished playable MAGPIE for the Atari Lynx. Decided by the owner or the coordinator, not to be reopened:
- One 512 KB card a dictionary, full strength static play, complete lists. The owner, later: speed with one dictionary comes first, both on one card does not matter. Spare blocks go to whatever makes the search faster (NWL23 has 58 free, CSW24 none); the two builds may differ in such tables if the plays found stay the same.
- Screen held the normal way: full board, and larger squares while a word is laid, following the cursor. Text never cut. Light and dark.
- Parts loaded from the card. Two blanks: 12 likeliest letters each. The clock can stop a search.
- Rated levels: a weaker substitute, with its calibration told, or left out. Full strength always exists.
- Review grades at once; simulation on demand if it fits (10 samples a play or more, progress, plays shown on the board, stop and go on). If not, say so with numbers.
- EEPROM 93C46: settings and one unfinished game (seed and plays packed); power cuts must do no harm.
- Left-handers if cheap; hints on the screen; no sound. Robot in Handy and Gearlynx, both dictionaries, all clocks, mashing, power cuts, every search and grade again on the Mac. Pictures looked at. `play.sh` for the owner (do not run it with a window yourself).
- Four images: shipped defaults (rack A to Z, small letters for blanks) and the owner's (`-mine`: vowels first, upper case blanks with a red outline, styled plays).
- At the end: README.md, DESIGN.md brought up to date, the report by SubagentHandback.
- Leaves: the coordinator offers smaller tables (magpie-dos/pc5150/DESIGN.md section 3: 8,118 bytes lose 0.2 points a game more; keep the pool shift). For now the 31,464 byte table stays (16 blocks): it fits. Change only if its scan costs much (not measured by itself yet).

## Done and tested
| What | Test | Result |
|---|---|---|
| `tools/mkleaves.py`: leaves a byte each, 256 values | its own print | none more than 1/8 point off, CSW24 and NWL23 |
| `ref/`: reference engine, frozen; its limit of 200 starts raised to 460 | | |
| `src/eng.c`: crossing letters, leaves, bounds, position, search (`host/hw.c` stands for the sweep) | `host/build.sh; build/teng_DICT DICT FROM TO` | last run 400 games each dictionary: 0 BAD |
| the same in the machine: `src/sweep.s`, `src/kern.s`, `src/res.c`, loader, overlays | `build/tsearch_NWL23_h` and `_g`, games 1 to 3 (Gearlynx: game 1) | 0 BAD: 70 searches in Handy, 22 in Gearlynx |

**Not tested in the machine:** CSW24, two blanks, `src/think.c` (turn, endgame, one in the bag, rating, simulation; it compiles, for the Mac and the Lynx, and has never run), the jobs other than F_TEST, the running clock, buttons.

Times in the test (NWL23, 22 searches, Gearlynx; F_TEST works out all crossing letters anew, a real turn will not): no blank 5.95 s mean, 8.9 worst; one blank as 26 letters 17 s mean of only two. The sweep is 3.0 s of it. **The C before and after it takes 3.4 to 4.0 s, too much**: see "speed" below. The states and "begun again" numbers tsearch prints are wrong (that memory is loaded over before they are read).

## Written, never compiled
- `src/ui.h`, `src/view.c` (the picture, all by the processor), `src/app.c` (title, turns, menus, clocks, watching, review, summary, simulation).

app.c still uses things that do not exist:
- `v_flip()` (view.c): turn the picture for left-handers. DISPCTL's flip bit, DISPADR at the end of the picture, SPRSYS bit 3 swaps the pad. `opt.flip`.
- `IRQ_OFF`, `IRQ_ON` (sei, cli), `tapp`, `heldp` (ZP_TAPP, ZP_HELDP) in mg.h, with stand-ins for the Mac.
- `clock_run_as(p)`: book the time on player p (F_THINK has already changed G.turn when it made its play). `pend_`: buttons to be handled later. `LEVELS`: 5, or 1 without rated players.
- After F_PLAY too the turn has changed before the time is booked; the person's time up to the button is booked before it, the job itself is free.
- In `watching()` the hint "PACE < >" is a leftover.
- `src/saves.c`, `src/ee.s` with `sv_open sv_opts sv_new sv_turn sv_again kept`.
- `enum { F_NONE, F_BOARD, ...}` in ui.h and the jobs `F_PLAY...` in mg.h share a prefix but no name.

## Next steps, in order
1. Move the card's blocks in `src/mem.h`: the resident part needs 2 blocks, not 5. BK_SWEEP 2, BK_LO 4, BK_PREP 6, BK_UI 20 (14 blocks, 28 KB, for the screens), BK_LEAVES 34, BK_DICT 50. build.py checks the sizes.
2. Fill the gaps above, compile (`python3 -I tools/build.py NWL23`), get the title and a turn on the screen in Handy (emu_picture to PPM/PNG). Save the first good picture of a real game in `pictures/`.
3. Test think.c: the robot plays whole games by buttons, and the Mac makes each turn, grade and sample again (think.c compiles with -DHOST; hw.c is the card and the sweep. Equal plays may come in another order: compare equities).
4. Speed, with a profile (`PROF=1 build/tsearch_NWL23_h NWL23 2 4`: queries 21%, rack_set 12%, cart_skip 9%, position/search 7% of all): cart_skip unrolled as `skips` in sweep.s, queries() and leaves in assembly or -O2 for the hot functions, crossing letters only where a play changed them (board_play does that already). Then NWL23's 58 free blocks.
5. EEPROM (below), rated levels (below), robot, mashing, power cuts (emu/handy.cpp's emu_eeprom returns nothing yet), CSW24, `-mine`, pictures, play.sh (SDL2 is in /opt/homebrew), README.md, DESIGN.md, report.

## How it is built
- `tools/build.py DICT [-mine] [-test] [-o NAME]` makes build/NAME.lnx and .sym. `-test`: test/uitest.c stands for the screens and does the job written into `ui_mb`. Symbols: resident without prefix, `ui_`, `prep_`, `sw_`.
- Commands: `host/build.sh`; `emu/build.sh`; `python3 -I tools/build.py NWL23 -test -o test_NWL23`; `test/mk.sh tsearch NWL23`; `build/tsearch_NWL23_h NWL23 1 2` (h Handy, g Gearlynx; use `perl -e 'alarm 100; exec @ARGV'`, there is no timeout); `test/tblob.sh NWL23` and `build/tblob_NWL23_h NWL23 1 2` compare the machine's position with the Mac's (it reports square 15 of a line, which nobody reads); `build/ttrace NAME 6` lists the functions a job goes through.
- `trial/` holds the old trials (src, host, build, scripts); build.py takes the free loader's 203 bytes from trial/build/trial_cc.lnx and the .lnx header from trial_CSW24.lnx.
- Memory (`src/mem.h`): zero page 00 compiler, 20 resident, 40 screens, 70 search's C, A0 sweep. 0200 to 33FF resident: code and font 2.9 KB, data to 2C06, stack down from 3280, the screens' variables 3280 to 33FF. 3400 up: the screens; or 3400 low code of the search's C (`LO`, 3,065 of 3,072 bytes: full) or the sweep, 4000 position, 6780 the C's variables, 7000 the C (24.9 KB of 27 KB) or the sweep's tables and pool. DC00 picture, FE00 504 bytes (`HID`).
- `job(f)` in kern.s loads the search's C, runs `prep(f)`, loads the screens again. `run_sweep` loads the sweep over it and it back.
- Traps met: constant tables may be put into zero page by the linker, where nothing sets them: mark them `TAB` (build.py fails if it happens); no initialized variables in the parts; the parts' variables are cleared at each job.
- `position()` keeps the 128 best starts; what was left out is tried in a second pass only if its bound beats the last play (7% of searches), none twice.

## Plans not begun
- **EEPROM protocol** (from cc65's code; its read returns the high byte in the wrong register): CS is the card counter's bit 7, CLK its bit 1 (each access to FCB2 counts one), data is IODAT bit 4; IODIR 0A to read, 1A to write. Reset the counter by SYSCTL1 3 then 2, 128 accesses raise CS, 9 command bits of 4 accesses each with IODAT = bit 4 | 0B; reading: 16 bits, 4 accesses each, then IODAT & 10. EWEN 30, write 40|a, read 80|a, EWDS 0. After a write drop and raise CS and wait for bit 4.
- **Saved game**: 3 words settings with a check, 3 words head (seed, flags), two alternating words groups of 4 (turns with a check, both clocks, bits used), 50 words of plays: 3 bits tiles, 9 bits square and direction, the tiles as numbers of a permutation of the sorted rack, 5 bits a blank; an exchange as 7 bits. About 23 bits a play. Both players' plays are kept, so nothing is searched again. Too long: settings stay, the game is not kept, and the title says so. MAGPIE's turns draw rnd(256) twice in the replay.
- **Rated levels**: `known:` in sweep.s is an empty hook called for every find: a hash of the word with nseed against a chance by level and length; 8 plays wanted, then a random term added to their equity. Calibrate on the Mac in games against `ref/nerf.c` with the .wk tables. If it can not be made honest, leave them out.
- **Hints**: A and B in plates at the lower right, options 1, 2 and pause under the board. **Zoom**: 8 by 8 squares of 12. **Review**: board with a short table, option 2 a full page with the words.

## Open decisions
- Whether a turn simulated is worth it at some 2 to 3 searches a sample (60 samples a turn): measure first, then decide between 2 plies and 1.
- Whether the leaves go to the 8 KB table: measure the scan first.
