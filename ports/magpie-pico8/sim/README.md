# p8sim: PICO-8 in native code, on PICO-8's own clock
`make`, then `./p8sim cart.p8 [driver.lua args]`. It runs the real cartridge file (its code and its data carts), about 40 times faster than PICO-8 on one core.
With a driver file, that Lua runs after the cartridge's code instead of the usual frame loop.

- Lua 5.2.4 from lua.org, changed by `patch.py` (`setup.sh <its src folder>` makes `lua/` again): 16.16 numbers (`fix32.h`), PICO-8's operators and one-line forms, cycle costs.
- Costs were measured on PICO-8 0.2.7 with `cal.lua`, `cal2.py`, `cal3.py`: whole numbers of cycles, 279,620 in a frame at 30 a second.
  Most instructions cost 2; moves, constants, + - and bit operations 1; ^ 18. List functions 2 for each item moved, `unpack` 4 an item, `split` 2 a letter, `stat` 32,
  `coresume` 38, `all` 19 to start less 2 for each of the first 16 items.
- A frame that runs over takes whole extra frames. `rnd` and `srand` give PICO-8's own numbers, so games replay exactly.
- Checked on 5 whole computer games (`gen.sh`, seeds 101-103 NWL23, 201-202 CSW24): same moves and scores, thinking time within 0.1 s of 69-164 s.

Only here: `sim_time()` seconds on the clock, `sim_cost()` frames of work so far, `sim_read(file)`, `sim_free(f, ...)` runs f without charging it, `sim_exit()`.
Not the same: nothing is drawn, no input, `sqrt` cost.

Memory: `stat(0)` adds up what is kept, in PICO-8's sizes (`mem.py`); within 3 KB of real PICO-8 in whole games, never lower by more than 1.
`MEM=100000 ./p8sim ...` looks every so many instructions, also in the middle of a frame, and prints the highest (`WHERE=1`: and where). `full.lua <seed>`: a whole game with drawing, then a review of every move. `peak.py`: the same at the fullest spot, also for real PICO-8.
`mid/`, `late/`: tests of thinking longer, against full MAGPIE's verdict (`judge.py`). In a driver, a one-line `if(...)` takes the whole rest of its line, as in PICO-8. Run `late/fix.py <folder>` after judging: a position MAGPIE gives no table for misaligns the rest of its four.
