# Scrabble on PDAs, phones and iPods

Thirteen packages, from John's own archive, added 25 December 2026. The files are commercial games: they stay in
`~/sources/retro-scrabble-private/files/mobile-scrabble` (`zips/` as received, both sets checked against their SHA-256 lists,
`unpacked/` for reading) and never go into this repository. `FILES.csv` in each set gives the source and checksum of each package.
Nothing has been run yet. What follows was read from the files.

| package | program for | what can be seen |
|---|---|---|
| Handmark Scrabble 1.0.2, 1.2 (Palm OS) | 68000 Palm | word list `ScrabbleDict.pdb` (247 and 248 KB), a DAWG by the names left in 1.0.2 (`get_dawg`, `get_dawg_root`); 1.2 adds definitions. Players can interrupt its thinking |
| Handmark Scrabble 2003 (Pocket PC) | installer with ARM, SH3 and MIPS programs | not unpacked |
| Scrabble 1.4.2 (Java ME, Mr. Goodliving, 2008) | CLDC 1.1, MIDP 2.0 | names shortened by an obfuscator |
| Scrabble Remix 1.2.0 (Java ME, 2009) | same | a different game |
| EA Scrabble 1.3.55 (webOS, 2010) | ARM Linux | **not stripped: 5,766 symbols**, among them `ScrabblePlayerAI`, `ScrabbleAIDifficulty`, `GetTurnThinkingTimeMs`. The best one to study |
| EA Scrabble (click-wheel iPod, 2008) | ARM, two programs | the archive is signed; programs not examined |
| EA Scrabble Premium 1.0.20, 1.3.83, BV 1.3.1 (iPhone) | ARMv6 | programs are not encrypted |
| EA Scrabble 1.1.74, World 1.1.55, International APAC 1.1.63 (iPad) | ARMv6 | programs are not encrypted; data `gameLib.rlb` up to 13 MB |

No sign of the names Maven or Quackle in any program. That does not show whose engine they use.
