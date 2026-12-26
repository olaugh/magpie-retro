# Design

## Who does what

* 68000: the game, the screens, the leaves, the letters that fit across, the list of best plays, the simulation around the searches.
* GPU: the search (gpu/search.gas): the bounds of all starts, their order, the levels of beginnings, the walk through the word graph.
* DSP: the same program is assembled for it and gives the same plays. The game does not use it; see below.
* Object processor and blitter: a 16-bit picture of 320 x 240, drawn behind and copied; tiles and text by the 68000.

The search is that of the 68000 machines (engine/search68.h), with the same lists in the same order, so equal plays come out in the same order. The GPU has 4 KB:

| From $F03000 | |
|---|---|
| 000 | the walk, the levels, the queue of starts (2.2 KB) |
| 8E0 | parameters, the letter box, frames of the tiles laid (7 x 32 bytes) |
| A80 | the line: 16 squares of 16 bytes; letters |
| C00 | the states of the rack, 128 x 8 bytes; before that, the part that finds the starts, which loads itself there for each search |

A play that beats the list goes to the 68000 through the letter box with an interrupt; the answer is the new equity to beat and the last square worth reaching.
In between the 68000 stands in STOP, so it takes no bus time. The walk stays inside the GPU's memory except for the graph, read two arcs at a time.

Rules kept because the chips are known to need them (dl/vj/docs): code only in local memory, no MOVEI or jump and no indexed store in a delay slot, no indexed store of a
register just loaded, long writes only into the processors' memory, only a processor itself clears its GO bit. tools/jasm.py refuses the first kinds.

## Equality

The sum over all plays (equity, score, place, tiles) of 300 positions in each list, best play and ten best, and over 372 and 378 simulation samples:

| | plays | simulations |
|---|---|---|
| NWL23: 68000, GPU | 4170a6ad | 15c2a661 |
| CSW24: 68000, GPU, DSP | 6ee142ad | c60fc5a3 |

No best equity differs from the desktop's frozen engine. Also equal: 60 positions with room for only 12 starts, so that the 68000 has to take over the rest, and 25 with a rated player.

## Speed: estimates

Emulator with its models of memory, processor and blitter time on (-dram -pipe -blit); 60 NWL23 positions from games. Milliseconds, mean:

| | 68000 | GPU | DSP |
|---|---|---|---|
| best play, no blank (32) | 269 | 93 | 114 |
| best play, one blank (25) | 1177 | 281 | 413 |
| best play, two blanks (3) | 1726 | 368 | 600 |
| ten best, no blank | 343 | 141 | 167 |
| ten best, one blank | 1574 | 382 | 549 |
| best plays a second, all 60 | 1.4 | 5.4 | 3.8 |
| simulation samples a second (2 plies, 520) | 1.05 | 3.4 | 2.6 |

Ten samples for each of 11 plays: about 33 seconds with the GPU, 105 with the 68000 alone. That is why simulation is offered, with no limit of time.

GPU and DSP at once: the same search given to both, with the best equity to beat, so that nothing is left to find and the 68000 has no part in it: GPU 123 ms, DSP 199 ms, and the same numbers
when both run together. So at most 1.6 times the GPU alone. That is an upper bound and not a measurement of the console: the emulator lets the two not slow each other at all, while on the console
they share one bus, and the DSP reaches it by 16 bits. In a simulation about half the time is the 68000's, which a second searcher does not shorten, and every table would be needed twice.
For that the game leaves the DSP alone.

What the models count: wait states of cartridge and memory, the GPU's stalls for results and loads, the object processor's share in part.
What they do not: open and closed rows of the DRAM for the GPU, who waits for whom when two want the bus, stores apart from loads. A console may be slower than these numbers. Without the models the GPU
looks twice as fast (47 ms): do not quote those.

Where a sample's time goes now: GPU 40%, leaves about 20%, letters across 10%, the rest small. The next thing to win: the 68000 working out the next rack's leaves while the GPU searches.
An opening rack with two blanks is hardly faster than on the 68000 (up to 4.8 s): every word is handed over, since each is tried in every place.

## The compiler

GCC 16.2 for the 68000 made wrong code twice: with -fivopts, and with -flate-combine-instructions, where an index of a byte, `x & 3`, became a long read three bytes before it, an odd address. Both are
switched off, and tools/gccbug.sh looks for them in every program built. The other 68000 ports may be affected.

## Where things come from

common: magpie-psx/common and dec24-consoles/common. engine: magpie-68k/engine2/src, with the hook for the GPU. shared, screen: magpie-psx. tools/patch.py: magpie-68k/engine2/tools, with edits 7 (from
magpie-psx) and 8. tools/gccbug.sh, the bench's idea, mkrom's linking of the graph: magpie-neogeo. jag/robot.c: magpie-psx/psx. words: magpie-68k/engine2/build; the positions: magpie-neogeo/snap/words.
dl/vj: Virtual Jaguar's libretro core, github.com, commit fe9b5a01, without its files of Atari ROMs.
jag, gpu, emu, tools/jasm.py are new.

## Not done

A real console, and the encrypted header it wants. Sound. Saving a game. Memory track.
