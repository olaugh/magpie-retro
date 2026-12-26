# Quackle 0.91-0.98, 1.0, 1.0.1-1.0.4, 1.1.0 (Jason Katz-Brown, John O'Laughlin and later authors)
GPL. `sh build.sh VERSION` (0.97 if none) compiles the untouched core files, without Qt, behind `quackle_line.cpp`; `OUT=quackle_asan-VERSION CXXFLAGS="-O1 -fsanitize=address,undefined"` makes the checked build. The board is `ScrabbleBoard` from Quackle's test directory: the default `EnglishBoard` is another game's, 13 by 17. `BUGS.md` lists the faults of every version, the tests and the matches.
`mkgraph.py` makes Quackle's two word graphs from any list, in the format of 0.96-0.98 (1.0 and later read it too; 0.91-0.95 do not). The `twl98.dawg` sent out with 0.92-1.0.4 holds exactly the 167,964 words of our TWL98; 0.91's does not (Q17); 1.1.0 came without one and is given that of 1.0.4. Leaves are those of TWL06 (Q6).
Players: "Static Player", "Speedy Player" (static, solves the endgame), and simulating ones: "Strong Player" in 0.91 and 0.92, "Bogowin" in 0.93, "Twenty Second Player" in 0.94, then "Twenty Second", "Championship Player" (66 s) and "Five Minute Championship Player".
In `automation/referee/players.py`: `quackle-VERSION` (static), `-speedy`, `-sim`, `-checked` (speedy, checked build: a report loses the game). `QTHREADS` sets 1.1.0's number of threads.

## Quackle inside a commercial game: Scrabble Plus (GameHouse, 2009)
Found 25 December 2026 in the installed program (`SCRABBLE PLUS.exe`, 29 Jun 2009, 1,949,696 bytes).
- Class names in the program: `Quackle::` ComputerPlayer, StaticPlayer, StrongPlayer, EndgamePlayer, Evaluator, ScorePlusLeaveEvaluator, CatchallEvaluator, and `GHPlayer`, which is in none of our Quackle sources (so probably GameHouse's own; use not studied).
- `data/strategy/SBK/` holds syn2 (3,184 bytes, 8f712bc3), vcplace (23,873, f8a80ab5) and worths (256, 392d64a8): size and CRC the same as in our Quackle copies. These files are in every release from 0.91 on, so they do not date it.
- Not in the program: "bogowin", "superleaves", "gaddag", SmartBogowin, Simulator. 0.93 and later load a bogowin table and 0.92 names a ".gaddag" file, so the base is most likely 0.91 or earlier. Inferred from text only: GameHouse may have removed parts.
- Word graphs: SBK.dawg (2,357,240 bytes), SBKBW.dawg (2,353,372). Lists not extracted.
- Eight levels: Novice, Amateur, Average, Advanced, Pro, Expert, Master, Genius. The in-game credits seen (three company screens, one other seen only while fading) and the part of the readme read do not name Quackle.

## Also in GameHouse's earlier Scrabble (RealArcade V3)
`GHScrabble.exe` (1,294,336 bytes) names `QuackleThread`, `/vcplace` and `GH.dawg`; `data/strategy/GH/` holds the same syn2, vcplace and worths (same CRC). No superleaves, bogowin or gaddag. `data/lexica/gh.dawg` is 1,579,304 bytes, so not the graph of Scrabble Plus. Run on Windows XP on 26 December 2026: starts without a trial screen; eight levels (Beginner, Apprentice, Intermediate, Veteran, Smart, Elite, Master, Genius).

`gh.dawg` read on 26 December 2026: 4-byte nodes (3 bytes big-endian: low 19 bits child, high 5 bits a mark; then letter 0-25, +32 word end, +64 last sibling; list starts at node 1). It holds 178,454 words: our TWL06 (178,691) without 239, among them rude words, plus two that are not in it, KOKSAGYZ and UMBELULE. Marks: 13,633 words 24, 47,256 words 8, 117,565 words 0. The 24s look like the commonest words and the 0s like the rarest, so the marks probably serve the weaker levels (inferred, not seen in the code).

Unchecked: the standalone GameHouse installer (ScrabbleInstall.exe, a 60-minute trial): whether it is the same game.

The 2007 disc (Champion Edition, `Scrabble.mdf`) was installed on 26 December 2026 in `C:\Program Files\Hasbro\Scrabble CE`. SecuROM refuses the disc image ("insert the original disc instead of a backup"), so it does not start; copy protection is not worked around. Installed files: GHScrabble.exe (6,000,640 bytes, 17 Apr 2007), GH.dawg (631,516 bytes, 18 Sep 2006, not the RealArcade graph; not decoded), syn2, vcplace and worths of the usual sizes, and `QuackleLicense.txt` (1,451 bytes, 5 Sep 2006): Quackle's own licence, "Copyright (c) 2005-2006 Jason Katz-Brown and John O'Laughlin". So this version does name Quackle.
