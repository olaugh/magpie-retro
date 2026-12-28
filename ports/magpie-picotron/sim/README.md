# picosim
Runs Picotron Lua natively under a virtual clock. `make`, then `./picosim [-d datadir] [-f fps] file.lua [args]`.

Model, all measured on Picotron 0.2.1b in headless mode (`cal2.lua`, `cal3.lua`):
- each opcode costs 0.5 or 1 unit (`weights.h`, made by `fit.py`); each block allocated or grown costs 2
- a frame is 139,810 units; a frame that overruns takes whole extra frames of wall time
- `time()` moves at most 3 frames per `flip()`, so game clocks must use `stat(86)`
- one frame lasts 1/62 s, as measured headless; use `-f 60` for a 60 Hz window (not yet measured)

Check against recorded real turns: `./check.sh <data folder>`. `sim_wall()` and `sim_units()` exist only here.
Not modelled yet: drawing, input, sound, userdata bulk operations, `store()`, `+=` style syntax, extra cost of string functions and `all()`.
Lua 5.4.8 source is in `lua/` (MIT licence), changed only in `lvm.c` (cost count) and `llex.c` (`\` and `!=`).
