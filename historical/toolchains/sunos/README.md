# SunOS 4 / SPARC toolchain

For ACBot (SunOS 4.1.3 on a SPARCstation) and any other engine that wants SunOS 4, such as Crab.
Two routes: a **free** one that works today, and the **real SunOS**, which needs media that John must supply.
Written 2026-12-25. "Tried" means tried here; everything else is what the linked source reports.

## 1. The free route (tried, works)

| Part | What it is | Label |
|---|---|---|
| Compiler | GCC 2.7.2 (November 1995), GNU as and ld 2.16.1, target `sparc-sun-sunos4.1.3` | period compiler, later assembler and linker |
| Library | libc, curses, termcap of NetBSD 1.0 (1994, BSD licence) with our own layer of SunOS system calls (`libc/`) | reconstruction; **not Sun's library** |
| Output | static SunOS 4 `a.out`, big-endian, 32 bits, demand paged | real SunOS file format |
| `sunrun` | our interpreter for one SPARC program; passes its system calls to macOS; connects to this Mac only | modern approximation |
| Machine | QEMU 11 `SS-5` + OpenBIOS + NetBSD 10.2 kernel with its SunOS emulation; `/sbin/init` is ours and also a SunOS program | modern approximation of a SPARCstation 5; the operating system is **not SunOS** |

    toolchains/sunos/build-free.sh fetch       # archives from GitHub
    toolchains/sunos/build-free.sh tools       # compiler, library, sunrun
    toolchains/sunos/build-free.sh netbsd      # only for the emulated machine; about 590 MB, long
    engines/acbot/sunos/build.sh               # an example of a program built with it
    emulators/build/sunos/sunrun PROGRAM ARGS  # run it

`build-free.sh` was put together from the commands that were used one by one; it has not been run from nothing as a whole.

Machine: make a directory that becomes `/`, with the programs and `etc/jobs` (format: top of `guest/init.c`), then

    toolchains/sunos/guest/build.sh root DIR IMAGE
    qemu-system-sparc -machine SS-5 -m 128 -nographic -monitor none -nic none -no-reboot \
      -kernel emulators/build/sunos/netbsd-MUSEUM -drive if=none,id=r,file=IMAGE,format=raw -device scsi-hd,scsi-id=3,drive=r

Traps: cc1 can crash while printing a warning (use `-w`); NetBSD 1.0's curses misplaces clear-to-end-of-line, so use
`engines/acbot/sunos/termcap`; GNU ld may order variables differently from Sun's ld, which matters to programs that overrun arrays.

## 2. Real SunOS (not tried: no media)

| Combination | Result | Source |
|---|---|---|
| SunOS 4.1.4, QEMU 10.2.1 `SS-5`, OpenBIOS, **no Sun PROM** | installs, runs, native `cc` works (author's report) | [sunos-qemu-port](https://github.com/lozknowles/sunos-qemu-port) |
| SunOS 4.1.4, QEMU 1.4.0, SS-5 PROM 2.15 | works | [Wikibooks](https://en.wikibooks.org/wiki/QEMU/SunOS_4.1.4) |
| SunOS 4.1.4, QEMU 6.0 up to the fix of 2022 | broken | [QEMU issue 1127](https://gitlab.com/qemu-project/qemu/-/issues/1127) |
| SunOS 4.1.3, QEMU SS-5 | panics, machine unknown to it; SS-20 got further and failed | classiccmp list, 2018 |
| SunOS 4.1.1, TME, Sun-3 (68020, not SPARC) | works, needs a Sun PROM | [Run-Sun3-SunOS-4.1.1](https://github.com/phabrics/Run-Sun3-SunOS-4.1.1) |

So the exact version Cherry names, 4.1.3, has no confirmed recipe. 4.1.4 is the nearest that has one, and by our
inference the better choice: same a.out format and libraries of the same family. The SPARCstation 5 came after 4.1.3.

**What John would have to supply:** one CD image, *Solaris 1.1.2 (SunOS 4.1.4) for SPARC*, Sun part 704-4662-10,
329,297,920 bytes, SHA-256 `559c8455918029ffdaaf9890caf9f791c3a3604d2f2158793751b770593c0a3c` in the port above.
It is Sun's (now Oracle's) proprietary software. No PROM is needed with this recipe. Nothing here downloads it.

**Installing** (steps from that port, for this Mac's QEMU 11; `sunos.sh` has never met the real CD):

1. `toolchains/sunos/sunos.sh install MEDIA.iso` checks the hash, makes a 2 GB disk, starts OpenBIOS.
2. At `ok`: `boot cdrom:d`. Choose to format; label the disk as SUN2.1G; let it load the miniroot into partition b.
3. Boot the miniroot from `disk3:b` with `-sw`; run `suninstall`, Quick, Full_install.
4. `sunos.sh pack` makes a second disk: Cherry's unmodified sources, word list, test games, GCC 2.7.2's source.
5. `sunos.sh run`; as root: `cd /home; tar xf /dev/rsd1a`. SCSI unit numbers can differ; look at the boot messages.
6. In `/home/acbot`: his Makefile wants `gcc`. SunOS's own `cc` first builds GCC 2.7.2 (that copy carries small changes
   for ARM Macs; the FSF's own archive would be the purer choice). Then `make`, and `critique -batch < ../games/sparc-seed1.log2`.
7. Compare with `game-records/acbot/sparc-seed1.critique.txt`. That would test Sun's library and Sun's linker, the two things the free route lacks.
