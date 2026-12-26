# Patches for Crab

**VAX build of Crab 1.3: no patch.** The 1992 archive compiles, links and runs unchanged on 4.3BSD. Only two settings differ from its own makefiles:

- `make CFLAGS=-O` in `dictionary/`, because the archived makefile has `-DSUN4` (last used for a Sun-4). Without it, `compdict` writes the plain a.out header that a VAX has.
- `limit datasize unlimited` (csh) for the large word list, because 4.3BSD gives a process 6 MB of data by default.

**Sun-4 build: no patch to Crab either**, and both makefiles run unchanged, `-DSUN4` included. What stands in for the parts of SunOS is ours or 4.3BSD's and lives in `engines/crab/sun4/`: see its table in `engines/crab/README.md`.

| Patch | Used for | Reason |
|---|---|---|
| `host-01-compdict-sizeof.patch` | host reference build only | `sizeof (edge)` is the size of a pointer: 4 then, 8 now |
| `thomas-1989/01-initboard-braces.patch` | label D variant | one bug was corrected in 1989; which one is unknown, this is a choice |
| `thomas-1989/02-rack-leave.patch` | label D variant | score plus rack leave (documented); all numbers invented |
| `thomas-1989/03-pass-as-a-candidate.patch` | label D variant | the program could pass to keep EIRST (documented); the form is invented |
| `thomas-1989/04-title.patch` | label D variant | the screen says that it is a reconstruction |

The other host differences are not patches: `toolchains/crab-host/include/` is a header that is included first (32-bit `long`, 4.3BSD's `rand`, the VAX a.out layout).
