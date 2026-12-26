# Monty: state of the work

Details: `README.md`. Updated 25 December 2026.

- READY FOR THE ROMS, NOT DELIVERED. Ritam's firmware has never run here. No label is earned yet.
- Works: MAME 0.289 with the unmodified driver; the control layer on real MAME, shown with our own test program; the ROM checker; both test files.
- Next step is John's: put the dumps in a folder and run `engines/monty/run.sh FOLDER mmonty automation/monty/start-game.txt`.
- After that: correct the opening script to the real prompts, teach digits, record a first game, then settle the labels.
- Rule: never ask the Mac's window server or permission system in a loop. `tests/monty/winlist.m` is used once, and only with `MONTY_WINDOW_LOOK=1`.
