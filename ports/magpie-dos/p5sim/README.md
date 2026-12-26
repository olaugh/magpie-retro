# p5sim: a Pentium MMX 233 with its memory

A timing model for DOS programs that read a big table at random (MAGPIE's word map, 122 to
171 MiB) on a Pentium MMX 233 with 192 MB. QEMU runs the program; a plugin feeds every
instruction and memory access to one or more memory models at once; `p5model.py` adds the
pipeline. It grew from `dec18-mmxchess/tools/p5sim`, which had flat costs and no TLB.

## Run it

    ./build.sh          # plugin, native check, MEMBENCH.EXE into $WORK/bin
    ./mkdisks.sh        # C: (FreeDOS) and D: (492 MB, empty)
    $WORK/bin/everest   # the model beside two measured machines (3 s)

    ./run_qemu.sh [-d FILE_FOR_D]... NAME RUN.BAT [FILE_FOR_C ...] -- cfg=tx cfg=hx cfg=tx4k=tx:pages=4
    ./report.py $WORK/NAME.txt $WORK/NAME.win [--detail tx]     # MEMBENCH windows
    ./p5model.py PROGRAM.EXE $WORK/NAME.trace --listing FUNC    # any program, first cfg

`WORK` is `/private/tmp/claude-501/dossnap/work/p5sim` unless set. RUN.BAT must send the
output to `C:\OUT.TXT`. The program marks what to time: `xchg %bx,%bx` (66 87 DB) starts,
`xchg %cx,%cx` (66 87 C9) stops; one place each in the program. The caches see nothing
outside the marks, so warm up inside a window of its own. A file of 171 MiB takes about a
minute to read through the plugin.

`cfg=name=preset:key=val:...`; presets `tx`, `tx-lo`, `tx-hi`, `hx`, `hx-lo`, `hx-hi`; keys
are the fields of `Param` in `p5mem.h`. `./sens.sh` moves one constant at a time.

## What it models

- **TLBs**: 64 data and 32 instruction entries, fully associative, 4 KB and 4 MB pages in
  the same entries. Page sizes and the addresses of the page tables are read from the
  guest's own page tables. A walk reads the directory entry and, for 4 KB pages, the table
  entry, through L1 (a hit is used, nothing is filled), L2 and DRAM.
- **L1** 16 KB + 16 KB, 4 ways, 32-byte lines, write-back, no allocation on a write.
- **L2** 512 KB, direct-mapped, write-back, with a cacheable limit by physical address.
- **DRAM**: an open row in each bank (hit, empty, conflict), critical word first, the later
  words of a line as they arrive, refresh, posted writes through 4 buffers, writebacks.
- Branches as before; pairing and latencies in `p5model.py`.

Physical addresses come from `qemu_plugin_get_hwaddr`. QEMU's `pc` machine takes 192 MB and
puts it at 0 to 192 MB with the usual hole below 1 MB, as these boards do. The CPU is
`pentium,+mmx`, which reports PSE, as a real one does (CPUID 008003BF).

## Constants

Bus clocks at 66 MHz (3.5 core clocks at 233) unless said. Latency is load to use, with
the 2 core clocks of an L1 hit in it. *Fitted*: chosen to match the measured machines
below. *Documented*: a register description in Ralf Brown's list, release 61, or an Intel
manual from memory. *Assumed*: neither.

| Constant | 430TX, SDRAM: low / base / high | 430HX, EDO: low / base / high | Basis |
|---|---|---|---|
| L2 hit | 5 / 5 / 6 | 5 / 5 / 5 | fitted: 15 clocks at 200 MHz; no L2 figure for the TX |
| L2 later words | 1 | 1 | pipelined burst, 3-1-1-1 (from memory) |
| DRAM, row open | 8 / 8.4 / 10 | 10 / 11 / 11 | fitted; high of TX: CAS latency 3 and a slower board, assumed |
| other row open, added | 5 / 6.5 / 8 | 4.3 / 5.3 | fitted; documented: RAS to CAS 2 or 3, precharge 3 or 4 |
| no row open, added | 2 / 3.5 / 5 | 1.3 / 2.3 | base less a precharge of 3 |
| later words | 1 | 2 | documented for EDO (x222); SDRAM bursts by nature |
| page walk, core clocks besides its reads | 0 / 2 / 10 | 0 / 2 | fitted |
| dirty L2 victim | 0 / 5 / 12 | 0 / 9 / 18 | assumed; 18 fitted, see "slow state" |
| write, first word | 6 / 6 / 7 | 6 | documented 5 to 7 |
| refresh | each 1040 (15.6 us), 5 / 8 / 12 long | same | interval documented, length assumed |
| L2 limit | 64 MB | 512 MB, or 64 MB: `l2limit=64` | see below |
| row, banks | 4 KB, 4 a DIMM of 64 MB | 16 KB, 1 a pair of SIMMs | assumed |
| data TLB | 64, fully associative | same | Intel SDM table, from memory; the measured machine jumps between 64 and 128 pages |

`hx-hi` is the base with the slow state, not a sum of bad constants.

**The 64 MB limit.** Ralf Brown's list has bit 2 of the 82439HX cache control register:
"cache up to 512M" or "cache only first 64M". The 82439TX has no such bit; a 1998 magazine
test (Popular Computer Weekly, on GitHub) gives the 430TX 64 MB against 128 MB for a VIA
board. Certain enough. **L1 above 64 MB**: very likely
yes (about 90%). The register has a separate bit for L1; and on the measured Asus TX97-X
(256 MB) the latency is the same 20 clocks from 16 KB to 16 MB, so L2 served none of the
buffers, most likely because they lay above 64 MB, yet those that fit L1 cost 2 clocks. (Were
its L2 merely off, that machine would say nothing here.) `l1above=0` shows the other case.

## Page size

CWSDPMI r7 (the version in use) sets CR4.PSE and maps every 4 MB of linear memory that lies
wholly inside one allocation with a 4 MB page, if CPUID reports PSE and 4 MB of aligned
physical memory is free (`paging.c`, `page_is_valid`, `getpte`; `valloc.c`, `valloc4m`). The
page tables of the running program confirm it: 31 such pages for a 130 MB `malloc`, 4 KB
pages for the ends. A DJGPP program need do nothing. It loses them with an EMM386 or JEMM386
that offers VCPI, with CWSPARAM flag 8, or with a CWSDPMI too old to know them. Real pages
come at the first touch, from the bottom of memory up.

## Checked against measured machines

EVEREST latency dumps in the InstLatx64 repository on GitHub, the P55C first of all:

- `GenuineIntel0000543_P55C`: Pentium MMX 200, Gigabyte GA-586DX, 430HX, 128 MB.
- `GenuineIntel000052C_P54C`: Pentium 166, Asus TX97-X, 430TX, SDRAM 2-2-3-4, 256 MB.

`everest.c` repeats their pointer chases in the model (4 KB pages, as under Windows 2000).
Mean error outside the measured range: **6.6%** over 26 cells for the MMX, **8.0%** over 22
for the 430TX. Five or so constants were fitted to these same tables, so this is a check of the
structure, not an independent test. `results/everest.txt` has every cell.

- **The slow state.** The MMX machine has two answers for the same kind of access: 77 or 129
  clocks at random in 4 to 16 MB, 33 or 89 for one line after another. The base matches the
  fast one. Charging every fill for the writeback of a dirty L2 line (18 bus clocks) gives
  130 and 88, so one number explains both. Why the machine did so is not known: it may be
  the board, its second processor or the test. At 16 MB, 1 KB apart and more, it was always slow.
- **The 430TX** is modelled up to 20% too fast where 4 KB walks go to DRAM each time. In
  DOS the page tables are in conventional memory, which L2 caches, and 4 MB pages hardly walk.

No measurement was found of a Pentium MMX 233, of a 430TX with a Pentium MMX, of CWSDPMI's
4 MB pages, or beyond 16 MB. The figures for those are the model's.

## What it leaves out

DMA, PCI and video traffic; the clock edge a request must wait for (inside the fitted
averages); code run outside the marked windows; reordering or idle-time page closing by the
chipset; the TLB's pseudo-LRU (true LRU here); L2 set conflicts beyond the direct map. A
refresh closes the rows, which makes the next access to a bank slightly cheaper, not dearer.

## Error bounds

Judgement, from the checks above: L1 and L2 within 10%. Random DRAM reads with 4 MB pages:
430TX -10% to +25% (`tx-lo`, `tx-hi`); 430HX -10% to +10% in the fast state and twice as
slow in the other. Comparisons on one board (layouts, page sizes) are safer than absolute
times. The wider the range between low and high, the more a decision should wait for a
real machine: `MEMBENCH.EXE` runs on one, but prints labels only; it would need RDTSC.
