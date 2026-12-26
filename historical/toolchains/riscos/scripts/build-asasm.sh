#!/bin/sh
# Builds AsAsm 2.01 (GCCSDK) by hand on macOS: no autoconf here, so config.h is written directly.
set -e
D=$(cd "$(dirname "$0")/.." && pwd); T=$D/src/gccsdk/tools; E=$T/elftoolchain/current-trunk; B=$D/build/asasm
mkdir -p $B/gen $B/inc $B/o $D/cross/bin
cat > $B/inc/endian.h <<'H'
#include <machine/endian.h>
#include <libkern/OSByteOrder.h>
#ifndef __BYTE_ORDER
#define __BYTE_ORDER __DARWIN_BYTE_ORDER
#define __LITTLE_ENDIAN __DARWIN_LITTLE_ENDIAN
#define __BIG_ENDIAN __DARWIN_BIG_ENDIAN
#endif
#define htobe32(x) OSSwapHostToBigInt32(x)
#define htole32(x) OSSwapHostToLittleInt32(x)
H
cat > $B/inc/config.h <<'H'
#define LIBELF_ARCH EM_ARM
#define LIBELF_BYTEORDER ELFDATA2LSB
#define LIBELF_CLASS ELFCLASS32
#define HAVE___BYTE_ORDER 1
#define HAVE_HTOBE32 1
#define HAVE_GETPROGNAME 1
#define HAVE_MMAP 1
#define HAVE_FTRUNCATE 1
#define HAVE_STRMODE 1
#define HAVE_UTIMES 1
#define HAVE_UTIME 1
#define HAVE_STRUCT_STAT_ST_MTIMESPEC 1
#define HAVE_STRDUP 1
#define HAVE_STRNDUP 1
#define HAVE_STRCASECMP 1
#define HAVE_STRNCASECMP 1
#define HAVE_STDDEF_H 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRING_H 1
#define HAVE_INTTYPES_H 1
#define HAVE_LIMITS_H 1
#define HAVE_UNISTD_H 1
#define HAVE_FCNTL_H 1
#define HAVE_SYS_PARAM_H 1
#define HAVE_SYS_TIME_H 1
#define HAVE_STRINGS_H 1
#define PACKAGE "asasm"
#define PACKAGE_NAME "asasm"
#define PACKAGE_VERSION "2.01"
#define PACKAGE_STRING "asasm 2.01"
#define PACKAGE_BUGREPORT "http://gccsdk.riscos.info/"
#define VERSION "2.01"
H
cat > $B/inc/ieee754.h <<'H'
/* the two unions of the usual ieee754.h, for a little endian host; written here because macOS has none */
#define IEEE754_FLOAT_BIAS 0x7f
#define IEEE754_DOUBLE_BIAS 0x3ff
union ieee754_float { float f; struct { unsigned mantissa:23, exponent:8, negative:1; } ieee; };
union ieee754_double { double d; struct { unsigned mantissa1:32, mantissa0:20, exponent:11, negative:1; } ieee; };
H
for f in libelf_convert libelf_fsize libelf_msize; do m4 -D SRCDIR=$E/libelf $E/libelf/$f.m4 > $B/gen/$f.c; done
for f in dwarf_pubnames dwarf_pubtypes dwarf_weaks dwarf_funcs dwarf_vars dwarf_types dwarf_pro_pubnames dwarf_pro_weaks dwarf_pro_funcs dwarf_pro_types dwarf_pro_vars; do m4 -D SRCDIR=$E/libdwarf $E/libdwarf/$f.m4 > $B/gen/$f.c; done
I="-I$B/inc -I$E/common -I$E/libelftc -I$E/libelf -I$E/libdwarf"
CF="-O2 -w -DHAVE_CONFIG_H -Wno-error=implicit-function-declaration -Wno-error=int-conversion"
echo $B/gen/*.c $E/libelf/*.c $E/libdwarf/*.c $E/libelftc/elftc_copyfile.c | tr ' ' '\n' | xargs -S 8192 -P4 -I{} sh -c "nice clang $CF $I -c {} -o $B/o/lib_\$(basename {} .c).o"
echo $T/asasm/src/*.c | tr ' ' '\n' | xargs -S 8192 -P4 -I{} sh -c "nice clang -std=gnu99 $CF -D_LARGEFILE_SOURCE -DGCCSDK_REVISION='\"git 212d4567\"' -DASASM_VERSION=2017800 $I -c {} -o $B/o/as_\$(basename {} .c).o"
clang -o $D/cross/bin/asasm $B/o/*.o -lm
