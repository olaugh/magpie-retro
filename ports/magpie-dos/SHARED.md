# What the two DOS versions share

`shared/` is the game around the engine: flow, panel, drawing order, keyboard, mouse, files, switches. C that both DJGPP (32 bits) and Open Watcom (`wcc -0 -ml -za99`) take. It draws through `screen/` and, in the 256-color modes, `dxtiles/`. Both the Pentium version and the IBM PC 5150 version (medium model, `-mm`) are built from it and tested.

| file | what |
|---|---|
| `app.h` | replaces common's `app.h` (same guard, so put `shared/` before `common/` in the include path): options, state, what the target must supply |
| `input.h`, `in_dos.c` | keys from INT 16h, shift keys from the BIOS's byte, mouse from INT 33h (movement counts, own pointer). Ctrl+J, M, I are told from Enter and Tab by scan code |
| `ui.c` | the whole flow: title, menus, options, entry of a move (arrow, box, mouse), MAGPIE's turn, review, simulation. `app()` runs it |
| `watch.h` | a part of `ui.c`: MAGPIE against itself, how long a play stands, pause, step, its menu |
| `panel.c` | the panel, by the mode's line in `screen/layout.c`. A row remembers a sum of what it showed; only changed rows are drawn. A text that does not fit is set closer, never cut (`cut` counts failures; the tests want 0) |
| `by_weight.h` | part of `panel.c`: plays without brackets, `PLAYS STYLED` |
| `show.c` | `show()`: brings the picture up to the state. Call it as often as you like. Board, rack, pointer, dragged tile |
| `files.c` | `MAGPIE.CFG`, `MAGPIE.SAV` (written under another name, then renamed), command line |
| `text.c` | names of plays, numbers |
| `heat.h`, `heat.c` | the heat map's counts, with `HEATMAP` only: a sample's plays are noted and counted when it is whole; `heat_of` gives a map only if turn, plies, plays and number of samples are the simulation's; a simulation that goes on without its map gets one of the samples from there on |
| `sim.c`, `sim.h` | copies of common's with a few macros; without them they compute what common's do |

## What a target supplies

`v_ticks()` (60 a second), `now_ms()`, `newseed()`, `working()`, `load_words(lex)`, `lex_there(lex)`, `lexlist`, `nlex`, `best_of`, `best_keep`, `v_kept`, `lexname`; then `vid_detect`, `in_start`, `mode_try`, `app`. `pentium/main.c` is the example. Do not take the time from DJGPP's `uclock()`: it can jump by a day.

## Macros

| macro | without it | Pentium |
|---|---|---|
| `NBEST`, `MAXPLIES`, `SIMMAX`, `ARMS`, `MAXTOP` | the consoles' | 12, 5, 30000, 16, 48 |
| `COUNT` | `u8`: most searches of an endgame | `u16` |
| `WIDE` | `u32`: products in the simulation's choice | 64 bits |
| `REPLIES` | common's | 10 |
| `BIGMODES`, `BACKBUF` | no 256-color modes; draws straight to the card | both on |
| `ONLYSMALL` | 12000 bytes kept under the pointer and a dragged tile | off. Give it when only CGA to VGA are built: 1200 bytes |
| `HEATMAP` | no heat map, and not a byte of it: the 5150's program is the same with and without these sources. With it the target supplies `heat_room(turn)`, where a map is kept (`pentium/main.c`) | on |
| `NOWEIGHTS` | with it `PLAYS STYLED` is left out, code, fonts and menu line | not given |
| `HOST`, `VSIM`, `ROBOT` | | tests on the Mac: a pretend card, a player in the program |

## Macros of the 5150 (`pc5150/tools/buildgame.sh` sets them all)

| macro | what it does |
|---|---|
| `LAZY` | the main loop waits for an event; `board()` looks only at squares that changed; the panel's history is kept until a turn changes it |
| `LIMITS` | every search of MAGPIE's has a limit in time (`limit_on`, `limit_off`): an eighth of the clock, a quarter with the bag empty, at most `MOVEMOST` and `ENDMOST` seconds. Esc ends the grading, any key a simulation's sample |
| `ONELEVEL` | no level in the menus |
| `FONTLOAD` | `fonts_for(mode)` reads the fonts of one mode from a file |
| `KEPT_AT` | squares kept ready drawn lie where `kept_at(segment)` says, 0 for nowhere |
| `SCRATCH` | the simulation, the endgame and the saved game share one buffer, `scratch32`: never save while a simulation runs |
| `TWOBLANK`, `SIMBLANKS`, `SIMPIECE`, `ENDPLAY`, `ENDREVIEW`, `ENDDEEP` | fewer letters for blanks, fewer endgame searches, samples of a simulation between two looks at the keyboard |
| `SIMSHOW` | the plays of a simulation on the board while a turn is simulated in the review (needs `LAZY`). `sim.c` calls `simshow(n, play)` after each play it makes, n 0 for the one looked at; `show.c` marks the tiles in `view[]` with bit 6 (`SIMSQ`) and draws only what changes, at most once a tick of the clock; `board()` takes them off as soon as `SIM_SHOWN` no longer holds, so every way out of a simulation is covered by the next `show()`. A line of the list chosen meanwhile shows its play on the board first (`simlook`): the samples come back with the first that begins after 5 seconds. SHOW SIM PLAYS in the options is bit 7 of byte 12 of `Opt` (`sharp`), set for OFF: never use it for anything else. Without the macro there is no code at all; common/sim.c has the same calls |
| `FEWBEST` | plays for the review are kept for the person's turns only |

Memory comes from DOS as the last program left it. Set every field: the 5150's first table entry had one that was not, and MAGPIE found no plays on some machines and never in DOSBox, which gives zeros. The test build fills the table with junk (`JUNK`).

## Saving, and leaving

`tosave` is 1 when the game has changed since it was written, 2 when writing failed. Leaving with it not 0 goes through `kept()`, which asks TRY AGAIN or LEAVE ANYWAY. A timed game is written once more on leaving, for the clock. `game_save` writes `MAGPIE.TMP` and renames it; `game_load` takes a whole `MAGPIE.TMP` if there is no `MAGPIE.SAV`. Under DOS 2 an error the handler of INT 24h ignores looks like success, so `files.c` asks `crithit` too.

`judge_other()` (`review_p.c`, `review86.c`) grades MAGPIE's own turn from its simulation; `judge_save()` of the common review does that for the person's turns only. `robot_stays()` lets the test build go back to the title when random keys leave the program.

## Changes made in `screen/` and `tools/` for this

`tools/mkfonts.py`: small letters for blanks, wide W for DW and TW, thin letters for CGA 320x200. `layout.c`: last field `wide`; the 1024x768 rack one pixel lower. `draw.c`: larger arrows drawn by hand for CGA, target outline, `d_loose`, EGA board with dots in place of filled squares. `pixels.c`: `g_block`, back buffer, `vid_touch` hook. `video.c`: back buffer with marked blocks, quieter EGA colors. `test/run.sh` passes in all its modes.

## Lists of plays

`s_play` puts a tab between coordinate and word, and a rank or turn number is followed by `\1`; `row()` in `panel.c` makes columns of them. The rank is as wide as the list needs (one or two figures), all coordinates start in one column and so do all words, after the widest coordinate (a letter and a pair such as D10). Only the word is ever set closer. If it does not fit beside the figures even so, or only without its parentheses, the figures go to a second line (review, simulation, worst turns). A tab in the text on the right makes two columns, winning chances and equity. On the wide screens the equities' column is as wide as the widest of them (`eqwide()`; while a simulation goes on it only grows between two doublings of the samples), and a whole letter's cell lies between the two columns, so `66.8 -14.1` does not read as a subtraction. A word keeps three quarters of a letter and a pixel from its figures (`GAP`); half of that, but only where the text would be cut otherwise. Whoever prints `line` after `s_play` elsewhere must turn the tab into a space.
## Plays without brackets

`opt.styled` (byte 20 of `MAGPIE.CFG`; an older file has 0 there; bytes 17 to 19 are the heat map's), `PLAYS WITH BRACKETS` or `PLAYS STYLED` in OPTIONS. Tiles put down are bold, letters played through regular in the same color, a blank is a red capital, bold or regular likewise. The texts stay what `s_play` makes, `8H VOY(A)gES`; only `row()` draws them otherwise. `head()` tells a play by the tab after its coordinate, so exchanges, passes, a turn's number and all typed input stay as they are. A word that does not fit is first set closer, then its figures go to a second line; if it is too wide even alone it is shown with brackets, whole. That happens in CGA 320x200 only, to plays of about 9 letters and more. Where not even the thin letters leave room for the brackets (11 letters and more), those played through have a line under them instead, and blanks are still red capitals; so no styled line is without marks. With `PLAYS WITH BRACKETS` such a play loses its brackets, as it always did. A blank's red is `T_BLANK` or, in a muted line, `T_BLANKM` in the 256 color modes; with 16 or 4 colors it is `T_BAD`, since the heat map takes the panel's numbers 14 and 15 there. The menu line is there only in modes with the fonts (`HASWEIGHTS`); in CGA 640x200 and Hercules the choice is kept but not used.
`PLAYS=1`, `SWITCH=1` (changes it during the game, by keys or mouse) and `STYLE=7` (plays of every kind, 2 to 15 letters, each read back from the screen) of the test build are in `pentium/styledrobot.h`.

The caret of the move box is code 127 (`CARET`), which `put()` draws as a bar under the line: `_` is row 14.
`STYLE=6` of the test build (`pentium/robot.c`) shows every list with plays of 15 letters in rows 10 to 15, scores of 999 and 1108, clocks of -12:34 and equities of -999.0, and wants `cut` to stay 0; so does the move box with 15 letters, the caret and a score of three figures (four figures would not fit in CGA 320x200).

## NEW GAME, and MAGPIE against itself

`newgame()` in `ui.c` is what NEW GAME in the menus and Ctrl+N do. With turns played it asks NEW GAME? with YES, NEW GAME / REVIEW GAME / CONTINUE GAME, the same words in every mode; else, and after the game, it goes to the title at once, where NEW GAME is selected. The old game can still be gone on with there. REVIEW GAME ends the game (`leave` 3); `early()` knows such a game later by the tiles on both racks.

`watching`: the game on the board is MAGPIE against itself. `you` is then the side to move, and in the review the side looked at, so `review.c` needs no change; `ONE` is the player in the panel's first line, `who_is()` a player's name. Kept in `MAGPIE.CFG` in bytes 21 and 22 of `Opt` (`watch`, `level2`), which were 0; in `MAGPIE.SAV` as `you` = 2. Both files keep their sizes.

MAGPIE thinks first, and the play before it stands for the rest of its time, counted from when it was made: PACE FAST 1.75 s, NORMAL 3.5 s, SLOW 7 s, STEP BY STEP until Space. The clocks run only while it thinks. Space pauses and goes on, Enter or Right makes one play, F10 is the menu, Ctrl+B and Ctrl+F look back.

Tab in the summary shows the other side; the rack under the board is that side's, what it had at the end. While an earlier turn is looked at, the lit name is the side that made it. The Pentium analyzes both sides at once; the 5150 has room for one side's plays (`FEWBEST`), so there Tab analyzes the other side anew. On the Pentium every turn of such a game has a heat map of its own while memory lasts. Its simulations are not written to `MAGPIE.SIM`, which has room for one side; `had[]` counts the turns of the side whose summary was last shown, and Tab begins it anew.

## Rules for texts

No console button names. "EXCHANGE" and "ex ABC", never the other word for it. "SIMMING.", "ITERS", "PLIES". Hints at the bottom right say what keys do and can be clicked.

## Either word list, 25 December 2026
The rated players' tables and hash, and the table for the end of the bag, now follow the list that is loaded (`lexcsw`, `nerf_p.c` and `nerfc_p.c`, TWOLISTS in engine.c).
Before, NWL23's were used for CSW24 as well, so its rated players missed the wrong words and full-strength plays near the end of the bag could differ. Checked against programs built for one
list alone: all plays the same on both lists, best plays and players 2200 and 1000.
