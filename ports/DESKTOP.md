# Keyboard and mouse on the desktop computers (IBM PC 5150, Pentium, Atari ST, Amiga; later Mac)
The user, 24 December 2026, on the first sample boards: "A B C START etc don't make sense on desktop computers. i want these all to use keyboard and mouse". This holds over anything another document or task text says about pads and buttons.

## Rules
* No pad: no A, B, C, X, Y, SELECT or START in any text, hint, message, menu, help page, sample picture or manual. Texts to replace are in `hint.c`, `app.c` ("THEN START", "PRESS ANY BUTTON") and wherever else a search finds them. Do not merely map keys onto pad buttons: the program takes keys, characters and mouse clicks.
* Everything can be done with the keyboard alone (a 5150 often has no mouse) and everything can be done with the mouse alone.
* **Move entry and the rest follow MAGPIEdx.** The user, 24 December 2026: "copy the ux pattern from magpiedx for move entry etc". Its source is the authority where this page is silent; read-only in `/Users/john/sources/dec17-mdx/MAGPIE-points/gui`: `src/entry.rs` (tap_square, tap_rack_tile, drop_tile, type_key, type_letter, retreat_typing, skip_typing_square), `src/state.rs` (read_typed_move, commit), `assets/tile-drag.js`, `src/components/board.rs`, `rack.rs`, `src/shortcuts.rs`, and `USING_MAGPIEDX.md`. The same on every machine.

## Move entry, as in MAGPIEdx
Board:
* Click an open square: the typing arrow appears there, across. Click the same square again: down. Once more: the arrow goes away. Clicking another square moves the arrow and keeps its direction.
* Typing a letter puts down that tile and moves the arrow to the next open square, over tiles already played. If the rack has no such tile, the blank is used as that letter; if there is no blank either, nothing happens. Past the edge the arrow goes away.
* Shift + letter: the blank as that letter if the rack has one, otherwise the tile. `?` asks for the blank's letter.
* Backspace takes back the last tile and puts the arrow there; with none put down it moves the arrow back one open square, over played tiles.
* Space moves the arrow on, leaving the square empty.
* Escape takes all tiles back and puts the arrow away. Down takes the tiles put down back to the rack.
* Enter plays the move put down at once, as in MAGPIEdx's zen mode, since these screens have no Moves list during the game. Ctrl+Enter and Shift+Enter do the same.
Rack and mouse:
* Click a rack tile: it is held (marked); click a square: it goes there; click the tile again: let go. A held blank asks for its letter.
* Drag a tile from rack to square, square to square, square to rack, or to another place in the rack, where a caret shows the gap. A drag begins after about 5 pixels of movement; the target square is outlined; a drop elsewhere, or Escape, changes nothing.
* Click a tile put down: it goes back to the rack.
Move box, under the rack or in the panel, for those who type:
* `8D RETAINS`, `ex ABC`, `pass`, then Enter. It shows the move as it is put down on the board, and what is typed in it appears on the board. Read it as read_typed_move does.
* With no typing arrow on the board, typing goes to the move box. That is how all of a game is played without a mouse.

## Keys, MAGPIEdx's where it has one
Ctrl+J mix the rack, Ctrl+K sort it; Ctrl+Left and Ctrl+Right move a rack tile; Ctrl+N new game; Ctrl+S save; Ctrl+B and Ctrl+F the turn before and after, Ctrl+Home and Ctrl+End the first and last (also Ctrl+Shift+B and Ctrl+Shift+F); Up and Down the play above or below in a list; Ctrl+M simulate, or pause and go on; Ctrl+E the endgame; Ctrl+P pause; Ctrl+, settings; Ctrl+/ the list of keys; Ctrl+Q quit; Escape closes the menu or dialog. The screen beside the board shows only what these machines have: leave out the rest of its shortcuts.

## Additions of ours, which MAGPIEdx does not have (tell the user of them)
* Arrow keys, while no tile is put down, bring up the typing arrow at the center square and move it; Tab turns it. For machines without a mouse.
* F1 the list of keys, F10 the menu, because old keyboards and the PC's BIOS do not give Ctrl+/ and Ctrl+, reliably. EXCHANGE and PASS are also in the menu; exchanging there marks tiles by click or letter.
* On a PC, Ctrl+J, Ctrl+M and Ctrl+I give the same character codes as line feed, Enter and Tab: tell them apart by scan code and the Ctrl state.
* The pointer never leaves marks and is not there without a mouse. DOS: the mouse driver through INT 33h, with a pointer of our own (drivers do not know the Hercules card or SVGA well). ST and Amiga: the system's mouse.
* PLAY, EXCHANGE, MENU and the like at the bottom right can be clicked; so can menu items, moves in the history and plays in the review.

## Hints at the bottom right
Keys as written on the keyboard, few words, never cut, changing with the state, and clickable. For example `ENTER PLAY`, `ESC CLEAR`, `SPACE SKIP`, `F10 MENU`; while exchanging `ENTER DONE`, `ESC CANCEL`.

## Tests
Whole games by the referee with the typing arrow, with the move box alone and with the mouse alone; each rule of move entry above by itself; random keys and clicks for a long run; a search of the program for the old button names.

## Board pictures show a real game
The user, 24 December 2026: "can we switch our board diagram tests to use a real game position?" Every sample picture, screenshot and drawing test shows a position of a real game, never the made-up board with BUTUT, JETON and PLANETS. `samplepos/samplepos.h` has three positions of MAGPIE's `review-candidates.gcg` (turns 16, 23 and 5: a blank in the last play; tiles being placed, one of them a blank; the review of an exchange), with the real racks, scores, bag, moves and MAGPIE's percentages; `samplepos/mkpos.py` replays the game, checks it and writes the file; `samplepos/drawpos.h` draws a position with the screens' own calls. `magpie-dos/test` and `magpie-68k/tools/test` use them already. A test of special cases (every letter, every mark) may still draw what it needs beside the board.
* `magpie-dos/dxtiles` (`dxtest.c`, `compare/compare.py`) still has the made-up board: whoever works there next takes position 0 from `samplepos.h` for the board, the last play, the tiles put down, the arrow and the rack, in both files (compare.py reads the board out of dxtest.c by its text: let it read samplepos.h), and makes the pictures anew.

## Faults of the first sample boards (24 December), to be gone from the program
* Hercules: the 0 of a blank and the points of tiles being placed are cut off.
* CGA 640x200: the arrows look like plus signs; the points of tiles being placed are hard to read.
* CGA 320x200: arrows too small; half the hints missing.
* Both CGA modes: "ex 3" is partly covered by the highlighted row beneath it.
* All: the W of DW and TW is squeezed.
* EGA: loud; quieter tiles and board from its 64 colors.

## SVGA: MAGPIEdx's tiles
The user, 24 December 2026: "if possible the svga mode should use the same tile design as magpiedx, with optional antialiasing". The Pentium version's 256 color modes draw squares, tiles and rack with the module in `magpie-dos/dxtiles` (read `DXTILES.md` there; if it is not there yet, do the other modes first and look again later), not with the bitmap tiles of `magpie-dos/screen`. A menu entry ANTIALIASING, ON at first, and a command line switch; shown in the SVGA modes only. Every other mode keeps the bitmap tiles.
The smoothed letters are tuned by hand too, level by level. Without antialiasing the letters are bitmaps drawn by hand, pixel by pixel ("if we have antialiasing off, i'd like us to really perfect the bitmaps for the tiles"): text art in `magpie-dos/dxtiles`; do not make them anew by rule.
Tile looks: the user, 24 December 2026: "i want modes for different tile styles with upper or lower case blanks just like magpiedx". A TILES page in the options menu, with MAGPIEdx's names and defaults, kept in the settings file:
* TILE STYLE: FLAT, RAISED. BLANKS MARKED: INSET SQUARE, THIN CIRCLE, COLOR ONLY, TINTED DISC, TINTED TILE, with BLANK MARK THICKNESS for the first two. PREMIUM SQUARES: FILLED, PLAIN. These in the 256 color modes; later on the Amiga 1200 and Falcon too.
* BLANK LETTERS: LOWER CASE (e), UPPER CASE (E): in every mode of every desktop version; bitmap tile fonts need small letters for it. In the bitmap modes a blank stays marked by color (or inverted where there are two) with its zero, and starts in upper case; in the 256 color modes it starts as in MAGPIEdx, lower case, framed, no number.

## Panel numbers
The user, 24 December 2026: "I don't really like this number font. Let's get something more readable", and then: "D10 doesn't look like D10. i'm fine cramping that. i like aligning the start coordinates". For the PC versions and for the Atari ST and Amiga too:
* Figures and `% . , : - +` are drawn by hand, for each size of the panel's letters, in `magpie-dos/tools/digits.txt` (text art; `mkfonts.py` reads it). Take them from there; do not make them by rule. The 1 has a flag and no foot, so it is no I; the 0 is a narrow oval, narrower than O; all figures of a size are equally wide, for columns.
* Rows 10 to 15 are a tight pair, about one and a half letters wide, never squeezed into one: the 1 with its flag, a clear gap, a narrow well-formed figure (`f_pair...` in the same file). D10, 11G, 14O must not look like DI0, IIG, I4O. The numbers at the board's edge use them too.
* In every list of plays the coordinates of all lines start in one column, and the words in another, after the widest coordinate. Rank or turn numbers stand right-aligned in a field of their own, only as wide as the list needs. A long word may be set closer or push its figures to a second line; its coordinate never moves, and no word is cut.
* A word keeps at least three quarters of a letter from the figures beside it, and winning chance and equity a whole letter from each other, the minus sign counted with the figures (`66.8 -14.1`, not `66.8-14.1`). The move box's caret is a bar under the line, never a character that stands for a row.

## Pentium version: memory layout for the full-size word map (from magpie-dos/p5sim, modelled, not measured on a Pentium MMX 233)
Read `magpie-dos/p5sim/README.md`. In short: load each WMP in one big allocation, with every entry array aligned to 32 bytes (entries are 32 bytes; the file loaded as one block straddles cache lines and costs about 20% more a lookup); allocate and touch the small hot data (board, racks, leaves, tables) BEFORE the word map, so that it lies in the first 64 MB, the part a 430TX caches; CWSDPMI then gives 4 MB pages by itself, which are lost under EMM386 or with CWSPARAM's flag 8 (a lookup costs 40 to 55% more), so say so in the manual. Each separate random line costs about 50 clocks, the next adjacent one about 30: fewer separate places a lookup is the gain left. Quote times for a 430TX with SDRAM; a 430HX is similar or up to twice as slow.

## Later: 256 colors on the Amiga 1200/4000 (AGA) and the Atari Falcon030
Agreed with the user on 24 December 2026 ("yes, add the amiga 1200 and falcon modes"), to be built ONCE THE BASE ST AND AMIGA 500 VERSIONS WORK, by a later task. Not work for the agents of the base versions, but leave room for it:
* The same program with better graphics, chosen by itself where the machine has them, and in the menu. So: the machine found at the start (AGA by the system's own means; Falcon by its cookies), a layout table with one line for each mode, drawing behind calls that do not assume 4 planes, 16 colors, or a 68000's screen address limits.
* 640x480 with MAGPIEdx's tiles from `magpie-dos/dxtiles`, antialiasing optional and on at first: 8 separate planes on AGA, 8 interleaved words on the Falcon. On an Amiga also a mode for a TV-type monitor (640x256 or 640x200, and interlace).
* The word search stays 68000 code, which must also run right on a 68020 and 68030: no self-modifying code without clearing the instruction cache, no 24-bit tricks with addresses, no timing by counting instructions.
* Memory: 2 MB on a plain Amiga 1200 keeps the compact dictionary; with more, the consoles' full word graph.
* To find out first: whether EmuTOS in Hatari's Falcon, and AROS in FS-UAE's Amiga 1200, give these modes. No Atari or Commodore ROMs.

## Rack order and the letter Q
The user, 24 December 2026, playing the Pentium version: "the Q in the move history doesn't have a long enough tail and the rack tiles should be alphabetized. i prefer vowel first and we should have that in our settings for all systems that allow saving settings"; then "normal alpha should be the shipped default, i just want to pre-set my personal preference for vowel first while testing" and "for things like the Q, i'm fine if a descender goes a pixel below the normal bottom of a bounding box for A-Z".
* A rack with newly drawn tiles is put in order, by the setting (RACK A TO Z, the default as shipped, or VOWELS FIRST). The order the person made by hand stays only until new tiles come. The setting is kept wherever settings are kept.
* Q in the panel's letters is an O with a tail that hangs below the line: never a tail that only thickens the corner. Drawn for the DOS fonts in `/private/tmp/claude-501/numfont/q/q.txt`; the same shapes for the ST and Amiga.

## Margins
The user, 24 December 2026, on SVGA 640x480: "i do think i'd like slightly more margin for content like scores and rack tiles from the edge of the board. maybe 2 pixels is enough?" So about 2 pixels more, in every mode of every desktop version, between the screen's or panel's edge and what lies nearest to it: scores and figures at the right, the rack at the bottom, row numbers at the left. Where a mode has no pixel to spare, as much as there is.

## Plays written with weight and color instead of brackets (designs being made; coded by a later task of its own, not by agents now at work on other things)
The user, 24 December 2026: "Add a mode to my ports (when there are enough colors) to style blanks and playthrough using color and font weight like is done in the tui". For ALL versions, consoles too.
* What MAGPIE's TUI does (`tui/render_common.c` `render_move_styled`, `tui/render_board.c`): in the move list and the analysis a play has no brackets; tiles put down are bold, letters already on the board are regular weight in the same color. On the board a blank is by default an upper case letter in a color of its own (`blank_tile_fg`, red on the light theme). In its lists a new blank is still a bold lower case letter; the user asks for color there too.
* Ours, a setting: PLAYS WITH BRACKETS (as now: `VOY(A)gES`, the default as shipped) or PLAYS STYLED: no brackets; tiles put down bold; letters played through regular weight; a blank in the blank's color, upper case, bold if put down in this play and regular if played through. Shown only in screen modes with enough colors; elsewhere brackets stay, whatever the setting says.
* Player's color, muted lines, the selected line and the marks for the play made must stay readable with it, in light and dark. Never color alone to tell a played-through letter from a placed one, nor two weights that look the same.
* The setting is kept wherever settings are kept. Exchanges, passes, files and tests keep the usual notation.
* The user, 24 December 2026, wants it ON in their own copies on every system that supports it (as with vowels first and upper case blanks); shipped default: brackets. The judged designs, alphabets and the consoles' patch: /private/tmp/claude-501/styled/final; result: the verdicts per screen mode. Game Boy Color: red capital blanks only; 2-color screens and the first Game Boy: brackets.

## Points on tiles
The user, 24 December 2026, on a Master System picture: "these have a problem with the subscript to close to the tile edge". In every version: at least one pixel of the tile's own color between the figure and the tile's right and lower edge, and one between figure and letter. If they do not fit, a narrower letter, not a closer figure.

## Heat map (Pentium version; built in a copy, put in after the panel numbers and margins)
The user, 24 December 2026: "the pentium mmx port should have heatmaps like magpiedx". Rules from MAGPIEdx (`gui/src/heat_map.rs`, `appearance.rs`, `components/board.rs`, `src/ent/heat_map.h`): with a simulated play selected in the review, the board shows how often its samples put a new tile on each square at one turn after the play; PLY 1 is the reply; BINGOS ONLY counts plays of seven tiles; shown at first, as there. Squares under 4% of the hottest stay plain. Colors from olive yellow #aaaa00 to red #ff0000, mixed in Oklab, laid at 75% over the square's own color; labels black or white, whichever reads.
With few colors: dither patterns, never bars (the user, 24 December 2026: "I'd rather use dither patterns"): cool color, then the hot one in its place; with 2 colors more and more lit dots, and the premium squares' patterns left out while a map is shown. See `d_dots` in magpie-dos/screen/draw.c. Consoles and 68k machines that get heat maps do the same.
The small 2 (same day): its neck is one even diagonal (`TWO` in magpie-dos/tools/mkfonts.py).

## Who starts
The user, 24 December 2026: "not draw lots for the start... draw for first". In every version: DRAW FOR FIRST, YOU START, MAGPIE STARTS. Where only ten letters fit (Game Boy): DRAW TILES, YOU START, IT STARTS.

## Title screen and loading
The user, 24 December 2026, in every version: MAGPIE on the title's board stands at 8D (square 0x73), where it would be the right opening play. No "A CROSSWORD GAME" and no line such as "NWL23, WORD MAP" under the menu; only a real warning stands there (`notice`). Consoles too show nothing under the menu: the dictionary of a cartridge cannot be changed. While words are loaded from disk there is a progress bar with the text ("READING 12 OF 128 MB"): `read_at`, `read_of` and barrow() in magpie-dos/shared/panel.c; the ST and Amiga have theirs.

## NEW GAME, and MAGPIE against itself
The user, 24 December 2026: "Why call it END THE GAME? Why not NEW GAME? We should also have a mode to watch the computer play itself". In every version, consoles too:
* The turn's menu says NEW GAME, not END THE GAME. With turns played it opens a dialog NEW GAME? with exactly these three choices, in the user's own words and order (24 December 2026, 21:10; they replace any earlier wording):
    YES, NEW GAME
    REVIEW GAME
    CONTINUE GAME
  REVIEW GAME is what END THE GAME did: the partial game is over and is reviewed. YES, NEW GAME leads to the title's choices with NEW GAME selected. CONTINUE GAME, and Esc or B, go back to the turn as it was, tiles laid and all. Where only ten letters fit (Game Boy): NEW GAME / REVIEW / CONTINUE. With no turn played it starts at once.
* The title has the item YOU VS MAGPIE / MAGPIE VS MAGPIE (narrow: YOU PLAY / WATCH), kept with the settings; shipped: YOU VS MAGPIE. Watching, the item YOU START / DRAW FOR FIRST means nothing and is not shown; where there are rated levels each side has its own (MAGPIE 1: ..., MAGPIE 2: ...), so that levels can be compared.
* Watching: the rack of the side to move is shown, exchanged letters too (nothing is hidden); the names are MAGPIE 1 and MAGPIE 2; the play stands lit for a pace that can be chosen (SLOW, NORMAL, FAST, STEP BY STEP) and never less than one can read on fast machines; pause and go on, one step, menu, NEW GAME, all with hints at the bottom right. Clocks run as in any game. It can be switched off and gone on with where games are saved.
* The review afterwards covers both sides.

## The list of plays in the review: one line for each play
The user, 24 December 2026: "Can the table of plays be compressed to fit in one line per candidate?" and "I want a smaller font for these plays" (looking at CGA 320x200). Done in magpie-dos/shared/panel.c (entry, srow, small, small5), for every mode:
* No numbers before the plays (the user, asked about narrow ones: "I don't even think we need the ranks"); the heading is PLAY WIN% EQ, or PLAY PTS EQ before a simulation. Two lines only if the word does not fit in one.
* Where the panel is about 100 pixels wide: letters five high, four wide (five for M and W), figures three wide, a line every 7 pixels. The all-3-wide letters only for words that do not fit otherwise: N, H and M look alike in them. No bar across the 0: at that size it reads as an 8.
The same for the other versions' lists, wherever a play takes two lines now.
* The list is sorted by win% again at every update while there is a simulation (the user: "sort the list each time it updates"); ties by equity. A play keeps its number underneath: what is selected, the arms and what is saved go by that; only the place where it is shown changes. Arrow keys and buttons follow the list as shown.
* The verdict's line (INACCURACY, MISTAKE ..) has both gaps under the columns WIN% and EQ (the user: "we should show the win% and spread gaps. If spread is positive in our favor, show it in the normal neutral color"): the play made less the first of the list, from the very figures shown. A gap that is a gain, or none, in the normal text color, with a +. Without a simulation: the review's own loss, with a % sign. The grade goes along while the simulation runs.
* A simulation has a progress bar (the user's wish): the rule under "N ITERS, N PLIES" fills up; no room of its own. To the end where that is a matter of a minute or two (Pentium: 30000), else to the next mark: 25, 50, 100 .. In the summary, the rule under YOUR GAME: how much of the round is done over all turns. Pattern: magpie-dos/shared/panel.c (order, gaps, verdict, barpart, simrule, sim_bar).
* Simulation (the user, 24 December 2026: "Minimum of 10 iterations, yes. Keep 2 plies on the slower machines"): every play gets 10 samples before the leaders are looked at (FIRST in common/sim.c and magpie-dos/shared/sim.c, was 3), in all versions, consoles too; 2 plies stay the default. Copies of common/ made before 21:35 need the same line, and test programs built anew with it.
* How long a turn is simulated (the user, 24 December 2026: "We should aim for 15 seconds per turn by default", "make it so sims can be resumed", then for everything slower than the Pentium "We should go until the minimum number of iterations per candidate, not a time limit" and "update the table with every sample taken"):
  - Pentium: 1 minute a turn ("Let the Pentium MMX go for a minute too"); options 5 minutes, without end, 15 seconds, 30 seconds. In the summary 5 seconds at a go, so that every turn has something early.
  - Every slower machine, consoles too: no time limit. A turn stops when each of its plays could have had 10 samples (10 x plays in all; the first 10 each are dealt evenly); options 20, 50, 100, without end. The table is drawn again after every sample, but never more than once a refresh of the screen ("Once per video refresh is plenty"); the Pentium every second refresh.
  - Then the hint says MORE (CTRL+M MORE; the simulation button on a pad) and the same again is added. In the summary every turn of the person's gets that much, the one with the least first; when all have it, it stops, and MORE gives all of them as much again.
  - Whatever stops a simulation (a key, another turn, leaving, the power on machines that save), it goes on later from the same sample and comes out as if it had never stopped. Kept.spare is a check sum of the plays: figures of other plays are not gone on with (common/review.c, looks). On disks: MAGPIE.SIM beside the game (magpie-dos/shared/files.c, sims_save and sims_load).
  - The setting is byte 23 of Opt (simtime). Pattern and test: magpie-dos/shared/ui.c, magpie-dos/pentium/host/resume.c.
  - The plays of a simulation on the board while a turn is simulated (the user asked what it costs, then: "Don't draw plays for the Pentium"): slower machines only, on by default there with an option to turn it off. Only the squares that change; another color than real plays; no waiting for the drawing; the board as it was when it stops; not in the summary. First on the 5150, to measure what it costs.
