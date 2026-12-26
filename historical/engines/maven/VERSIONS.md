# Maven: every build held
No program code or word lists are in this file. Copies, extracted lists and tests are in `work/` (ignored by git). Sources: T7 = `/Volumes/T7/compscrab/software/maven`; AV = `~/sources/jan14-aviary/media/maven/share`; COM = `~/sources/retro-scrabble-private/files/scrabble-engines/scrabble-engines-20261225/commercial`. Nothing there was changed.

## Maven itself
| build | platform | date | SHA-256 (start), size | version text | words |
|---|---|---|---|---|---|
| `maven2` (AV) | Mac, 68k | text says 1995; its word data holds words of the 2003 list, so the file was assembled later | data fork 2619382321bca5b5, 1,070,788 | "Maven 2.0", "Version 2.0 Copyright 1995"; an older string says "Maven 1.1 Copyright 1992 Sheppard Company" | two lists, chosen in a menu, below |
| `maven2.1` (AV) | Mac, 68k | same | data fork the same | same; "2.1" is only a file name | same. All CODE and data resources are identical; only saved preferences and window places differ. **One build, not two** |
| `maven.hqx` (T7 and AV) | archive for the Mac | | ac36d87b2a7d4033, 1,774,833 | | the two copies are identical; not unpacked |
| `MAVEN2.EXE` (T7, win32sowpods) | Win32, Borland C++ OWL; Windows 3.1 with Win32s, or later | linked 1995-10-08 19:03 UTC | 6f0b4528c8df, 966,656 | none | OSW |
| `maventwl.exe` (T7, win32twl) | same | linked 1995-11-17 23:52 UTC | b053e0b3a973, 1,056,768 | none | North American |
| `MAVENDD.EXE` (T7, win32sowpods) | same | header as maventwl | 92dd54627f67, 1,056,768 | none | cut-down OSWI |

**The three Windows files are one program.** `maventwl.exe` and `MAVENDD.EXE` differ only inside the word graph (file range 0x7c43c-0xeb6ee). `MAVEN2.EXE` and `maventwl.exe` have the same code, byte for byte, once shifted addresses are set aside, except 5 bytes at 0x434a35-0x434a5f: the root of the graph and one line number. So `MAVENDD.EXE` is somebody's later patch of `maventwl.exe`. All need `BWCC32.DLL`.

## Word lists
Extracted from the graphs (32-bit nodes; big-endian on the Mac, little-endian on Windows). Compared with the lists in `~/sources/nov02-magpie/data/lexica`. How those files were made is not documented there, so "exactly OSW3" may be circular; TWL98 has a second witness (Quackle 0.92 also holds 167,964 words).

| build, setting | words of 2-15 | against known lists | event |
|---|---|---|---|
| Mac, "North American" | 167,964 | **exactly TWL98** | C1 |
| Mac, "United Kingdom" | 206,595 | the second section alone. Lacks 40,098 words that are in OSWI, among them 11 of 121 twos | none: not a real list |
| Mac, "Both N.A. and U.K." | 246,693 | **OSWI (2003)**, none missing, 2 strings extra | OSWI, but see M1 in BUGS.md |
| maventwl.exe | 152,033 | TWL98 to 8 letters; 1 word missing at 9; 113 missing and 134 false words at 10-12 (BRONCHITES, GRANDSTOOD, NONASPIRINS); **no word of 13-15** | C1 as "nearly TWL98" |
| MAVEN2.EXE | 142,289 | exactly the local OSW3 | C2, OSW3 |
| MAVENDD.EXE | 173,099 | OSWI to 8 letters; 2 missing at 9; of 10 letters about two thirds, of 11-13 a small part, none of 14-15; 17 false words | no list of its own; guest in an OSWI match only |

maventwl.exe can play a false word and lose it to a challenge. Its longer false words are of the same sort as those of Quackle 0.91's graph (also 134 extra and ANTEFIXAE missing); compared word by word on 2026-12-25: the 134 false words are exactly the same in both, all of 10 to 12 letters, so both lists go back to one source.

## Games said to contain Maven (inventory only)
Run on Windows XP, 25 December 2026: the Infogrames (2004 pressing) and Encore (2002) discs install the same game: 184 files identical, the rest being the licence text and files written by play. One engine. The game itself calls its opponent Maven (Novice, Intermediate, Advanced, Expert, Champion 2100, Custom). It needs a sound card and 16-bit colour, else a black screen.

| file (COM) | program, date, SHA-256 (start) | evidence of Maven | list |
|---|---|---|---|
| Hasbro-1996.iso | SCRABBLE.EXE, 6 Nov 1996, 49a1711d270b, 1,984,289; debug names left in | **certain**: source paths `C:\SCRBOR\MAVEN\`, assertions also found in Maven's own Windows program ("checkptr EQ &checkset[j]", "score <= q->threat.score") | WORDLIST.DAW 0a1e255090c6, Maven's graph format: 167,813 words, near TWL98 with 610 missing (many offensive) and 459 extra |
| Hasbro-cereal-2001.iso | SCRABBLE.EXE, 5 Nov 1997, e8d859451ec3, 1,047,152 | **certain**: same assertions, paths `D:\SCRBOR\MAVEN\` | the same WORDLIST.DAW |
| Hasbro-v2-1999.iso | Scrabble v2.0.exe, linked 14 Sep 1999, 8d67e3920a18, 827,392 | files in `\MavenNA\`, "Professor Maven", same graph format; the 1995 assertions are absent, so the engine is a later or rebuilt one | NAList.daw 012faf10d5fd: 167,875 words, near TWL98 with 394 missing and 305 extra |
| Infogrames-Complete.iso, Encore-Complete-2006.iso | ScrabbleComplete.exe, linked 2 Sep 2002, 15f9dfc91402, 839,680: **the same file on both discs** | as v2.0 | the same NAList.daw |
| Hasbro-Mac.7z | disc image, 277 MB | only help text about Maven's suggestions, as in v2.0 | not found: no NAList.daw or WORDLIST.DAW lies open on the disc |
| Hasbro-PlayStation.chd | | the collection's README: the manual credits Maven. Not opened (no CHD tool here) | |
| ScrabbleInstall.exe (Funkitron/Atari) | | the README: an archive page names Maven. Nothing readable in the packed installer | |
| Ubisoft-Runecraft-2001, Mattel-Azursoft-UK-1999, Scrabble.mdf | | no trace in readable text | |

## How the Windows builds play differently from the Mac version
Compared 25 December 2026: `maventwl.exe` against the Mac program. The three Windows builds have the same code and values, so among themselves they differ only in the word list. **read** = read in both programs; **recon** = measured with the C reconstruction of the Mac program, changed to use the Windows values and formula. **Corrected the same day** after the real Windows code was run on a bare PC (`work/winreal`): the first version of this section used a wrong Windows engine in the late game.

| subject | Mac | Windows | known |
|---|---|---|---|
| Value of tiles kept | worked out from stored statistics at every start; small samples are pulled toward 0 | stored values used as they are. 49 of 320 differ: 39 for tiles kept, 10 for places on the board | read |
| Adjustment of a letter for the tiles still unseen | a table per letter, by how many come | a straight formula (0x43814f): value x (93 x copies unseen - tiles unseen x (copies in the set - 1)) / 93, times 5/(2 x tiles unseen). Factor 1/8, 3/18 and 2/10 with 8, 9 and 10 unseen; none for letters of which the set has one. The Mac's tables are in the Windows file, but no play routine was found that reads them | read |
| Simulation, late search inside it (8-16 unseen) | skipped if the Mac, timed on the spot, is too slow for it | the timing is a fixed 4,000 (0x42b938). With no blank left it is always used; with one blank unseen only up to 10 tiles unseen, with one on the rack up to 13; with both blanks unseen never | read |
| Late search in ordinary play | forced | forced | read |
| Late search (8-16 unseen) | opponent's kept tiles valued, ways to hold a reply counted | both are broken: one routine is empty, the other returns a stack address (BUGS.md W6, W7); can stop the program (W8) | read, run |
| Arithmetic of late plays with a Q | cut to 16 bits (BUGS.md M9) | 32 bits | read, run |
| List for the first play of a game | the same word on several squares | each word once | run |
| Endgame tree | 8,192 nodes | 4,000 nodes | read, run |
| Vowel balance, Q and U, small bag, premium squares, 2,263 rack and board patterns, 120 seconds for the endgame | same | same | read |

Some tiles kept, in points, Mac / Windows: E -0.44 / 4.16; Q -8.61 / -11.50; QU 10.67 / 17.02; J 0.63 / -2.74; K 2.11 / -2.00; Y 1.16 / -2.11; B -0.36 / -3.49; V -3.74 / -6.37; X 5.70 / 3.48; Z 5.12 / 2.59; H 2.92 / 0.29; AAA -5.02 / -10.27. Blank 27.91, S 7.94, T -0.40 and U -5.42 are the same.

**Effect.** Native versions of both, equal to the originals on all golden data (`golden/README.md`), no simulation. Both with the Mac's North American words:

| | over 16 unseen | 8-16 unseen | endgame |
|---|---|---|---|
| other first play in the same position | 23.0% of 3,803 | 47.4% of 557 | 0.3% of 749 |

Match, 4,500 games in pairs with the same tile order: Mac Maven won 48.8%, -0.8 +- 0.9 points a game (one standard error). Windows plays more bingos (7,727 against 6,981) and exchanges more (903 against 657), but gains no points by it that could be shown. 16 games ended by fault W8 and count as lost for Windows. As released (`maventwl.exe` with its own list, judged by TWL98, double challenge), 3,600 games: Mac 50.8%, +1.1 +- 1.0 points a game, 6 games lost to W8. So the two are different players of equal strength within the error. The earlier figures here (31.5% in the late game, +0.5 +- 1.2) came from the wrong engine and are withdrawn.
Repeat: `work/sim/differ.sh`; `automation/referee/many.sh maven-mac maven-windows-mac-words TWL98 void 250 9`.

Not compared: the code of blocking and threats in the simulation, rack inference, the levels below full strength, and whether the Windows learning routine (0x445032) runs in normal use. Programs: `work/cmp/tables.py`, `sum.py`, `work/sim/`. (`work/cmp/duel.c` now links the Windows late search into both sides: use it only to make positions.)

## What is needed to run them
- Mac: the project already has a working classic Mac setup for the original (`~/sources/jan14-aviary`). Not started here.
- Windows: no Wine or DOSBox on this Mac. qemu-system-i386, 86Box and UTM are installed. Another agent is building a Windows XP machine without network in `~/sources/retro-scrabble-private/winxp`; its `extras.iso` folder already holds MAVENTWL and MAVENSOW. It was not touched. Needed once it runs: the folder copied to the hard disk (Maven insists that its program file be writable) with BWCC32.DLL, then mouse and keys by the QEMU monitor. Loading `analyze.mvn` stops Maven from moving on its own (user's notes).
