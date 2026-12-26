# Scrabble for Sega Genesis
# Standalone build (no SGDK dependency)
# Builds ROMs for multiple lexicons (NWL23, CSW24) with shadow/no-shadow variants

# Toolchain (Homebrew m68k-elf)
CC = m68k-elf-gcc
AS = m68k-elf-as
LD = m68k-elf-ld
OBJCOPY = m68k-elf-objcopy
NM = m68k-elf-nm

# Directories
SRC_DIR = src
INC_DIR = inc
RES_DIR = res
BUILD_DIR = build
OUT_DIR = out

# Magpie data path
MAGPIE_DATA = data/lexica

# Source files
C_SOURCES = $(wildcard $(SRC_DIR)/*.c)
S_SOURCES = $(wildcard $(SRC_DIR)/*.s)

# Compiler flags
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); tools/gccbug.pl looks at every program linked
# (compilers before GCC 14 have neither the fault nor the option)
LATE := $(shell $(CC) -fno-late-combine-instructions -E -x c /dev/null >/dev/null 2>&1 && echo -fno-late-combine-instructions)
CFLAGS = -m68000 -Wall -O2 $(LATE) -fno-builtin -fshort-enums
CFLAGS += -I$(INC_DIR)
CFLAGS += -nostdlib -ffreestanding -fomit-frame-pointer

# Assembler flags
ASFLAGS = -m68000

# Linker flags
LDFLAGS = -T linker.ld -nostdlib
LIBGCC = $(shell $(CC) -print-libgcc-file-name)

# All build variants
VARIANTS = nwl23-shadow nwl23-noshadow csw24-shadow csw24-noshadow

# Debug flags for validation builds (set via make DEBUG_FLAGS="-DMULT_SMALL_DEBUG=1")
DEBUG_FLAGS ?=

.PHONY: all clean dirs $(VARIANTS) klv16

# Build all variants
all: $(VARIANTS)
	@echo ""
	@echo "=== Build complete ==="
	@ls -la $(OUT_DIR)/*.bin

# Create directories
dirs:
	@mkdir -p $(BUILD_DIR) $(OUT_DIR)

#
# NWL23 with shadow (default)
#
nwl23-shadow: dirs $(OUT_DIR)/scrabble-nwl23-shadow.bin
	@echo "NWL23 shadow ROM: $(OUT_DIR)/scrabble-nwl23-shadow.bin"

$(BUILD_DIR)/nwl23-shadow:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-shadow/kwg_data.c: | $(BUILD_DIR)/nwl23-shadow
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-shadow/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-shadow
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-shadow/kwg_data.o: $(BUILD_DIR)/nwl23-shadow/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow/klv_data.o: $(BUILD_DIR)/nwl23-shadow/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

NWL23_SHADOW_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-shadow/%.o,$(C_SOURCES))
NWL23_SHADOW_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=1

$(BUILD_DIR)/nwl23-shadow/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-shadow
	$(CC) $(NWL23_SHADOW_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-shadow
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-shadow/scrabble.elf: $(BUILD_DIR)/nwl23-shadow/boot.o $(NWL23_SHADOW_C_OBJECTS) $(BUILD_DIR)/nwl23-shadow/kwg_data.o $(BUILD_DIR)/nwl23-shadow/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-shadow.bin: $(BUILD_DIR)/nwl23-shadow/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# NWL23 without shadow
#
nwl23-noshadow: dirs $(OUT_DIR)/scrabble-nwl23-noshadow.bin
	@echo "NWL23 no-shadow ROM: $(OUT_DIR)/scrabble-nwl23-noshadow.bin"

$(BUILD_DIR)/nwl23-noshadow:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-noshadow/kwg_data.c: | $(BUILD_DIR)/nwl23-noshadow
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-noshadow/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-noshadow
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-noshadow/kwg_data.o: $(BUILD_DIR)/nwl23-noshadow/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-noshadow/klv_data.o: $(BUILD_DIR)/nwl23-noshadow/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

NWL23_NOSHADOW_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-noshadow/%.o,$(C_SOURCES))
NWL23_NOSHADOW_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=0

$(BUILD_DIR)/nwl23-noshadow/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-noshadow
	$(CC) $(NWL23_NOSHADOW_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-noshadow/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-noshadow
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-noshadow/scrabble.elf: $(BUILD_DIR)/nwl23-noshadow/boot.o $(NWL23_NOSHADOW_C_OBJECTS) $(BUILD_DIR)/nwl23-noshadow/kwg_data.o $(BUILD_DIR)/nwl23-noshadow/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-noshadow.bin: $(BUILD_DIR)/nwl23-noshadow/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# CSW24 with shadow
#
csw24-shadow: dirs $(OUT_DIR)/scrabble-csw24-shadow.bin
	@echo "CSW24 shadow ROM: $(OUT_DIR)/scrabble-csw24-shadow.bin"

$(BUILD_DIR)/csw24-shadow:
	@mkdir -p $@

$(BUILD_DIR)/csw24-shadow/kwg_data.c: | $(BUILD_DIR)/csw24-shadow
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-shadow/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-shadow
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-shadow/kwg_data.o: $(BUILD_DIR)/csw24-shadow/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow/klv_data.o: $(BUILD_DIR)/csw24-shadow/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

CSW24_SHADOW_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-shadow/%.o,$(C_SOURCES))
CSW24_SHADOW_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=1

$(BUILD_DIR)/csw24-shadow/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-shadow
	$(CC) $(CSW24_SHADOW_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-shadow
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-shadow/scrabble.elf: $(BUILD_DIR)/csw24-shadow/boot.o $(CSW24_SHADOW_C_OBJECTS) $(BUILD_DIR)/csw24-shadow/kwg_data.o $(BUILD_DIR)/csw24-shadow/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-shadow.bin: $(BUILD_DIR)/csw24-shadow/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# CSW24 without shadow
#
csw24-noshadow: dirs $(OUT_DIR)/scrabble-csw24-noshadow.bin
	@echo "CSW24 no-shadow ROM: $(OUT_DIR)/scrabble-csw24-noshadow.bin"

$(BUILD_DIR)/csw24-noshadow:
	@mkdir -p $@

$(BUILD_DIR)/csw24-noshadow/kwg_data.c: | $(BUILD_DIR)/csw24-noshadow
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-noshadow/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-noshadow
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-noshadow/kwg_data.o: $(BUILD_DIR)/csw24-noshadow/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-noshadow/klv_data.o: $(BUILD_DIR)/csw24-noshadow/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

CSW24_NOSHADOW_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-noshadow/%.o,$(C_SOURCES))
CSW24_NOSHADOW_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=0

$(BUILD_DIR)/csw24-noshadow/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-noshadow
	$(CC) $(CSW24_NOSHADOW_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-noshadow/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-noshadow
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-noshadow/scrabble.elf: $(BUILD_DIR)/csw24-noshadow/boot.o $(CSW24_NOSHADOW_C_OBJECTS) $(BUILD_DIR)/csw24-noshadow/kwg_data.o $(BUILD_DIR)/csw24-noshadow/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-noshadow.bin: $(BUILD_DIR)/csw24-noshadow/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# NWL23 hybrid (NoShadow for 0 blanks, Shadow for 1+ blanks)
#
nwl23-hybrid: dirs $(OUT_DIR)/scrabble-nwl23-hybrid.bin
	@echo "NWL23 hybrid ROM: $(OUT_DIR)/scrabble-nwl23-hybrid.bin"

$(BUILD_DIR)/nwl23-hybrid:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-hybrid/kwg_data.c: | $(BUILD_DIR)/nwl23-hybrid
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-hybrid/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-hybrid
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-hybrid/kwg_data.o: $(BUILD_DIR)/nwl23-hybrid/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-hybrid/klv_data.o: $(BUILD_DIR)/nwl23-hybrid/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

NWL23_HYBRID_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-hybrid/%.o,$(C_SOURCES))
NWL23_HYBRID_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=1 -DUSE_HYBRID=1

$(BUILD_DIR)/nwl23-hybrid/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-hybrid
	$(CC) $(NWL23_HYBRID_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-hybrid/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-hybrid
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-hybrid/scrabble.elf: $(BUILD_DIR)/nwl23-hybrid/boot.o $(NWL23_HYBRID_C_OBJECTS) $(BUILD_DIR)/nwl23-hybrid/kwg_data.o $(BUILD_DIR)/nwl23-hybrid/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-hybrid.bin: $(BUILD_DIR)/nwl23-hybrid/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# CSW24 hybrid (NoShadow for 0 blanks, Shadow for 1+ blanks)
#
csw24-hybrid: dirs $(OUT_DIR)/scrabble-csw24-hybrid.bin
	@echo "CSW24 hybrid ROM: $(OUT_DIR)/scrabble-csw24-hybrid.bin"

$(BUILD_DIR)/csw24-hybrid:
	@mkdir -p $@

$(BUILD_DIR)/csw24-hybrid/kwg_data.c: | $(BUILD_DIR)/csw24-hybrid
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-hybrid/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-hybrid
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-hybrid/kwg_data.o: $(BUILD_DIR)/csw24-hybrid/kwg_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-hybrid/klv_data.o: $(BUILD_DIR)/csw24-hybrid/klv_data.c
	$(CC) $(CFLAGS) -c -o $@ $<

CSW24_HYBRID_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-hybrid/%.o,$(C_SOURCES))
CSW24_HYBRID_CFLAGS = $(CFLAGS) $(DEBUG_FLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=1 -DUSE_HYBRID=1

$(BUILD_DIR)/csw24-hybrid/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-hybrid
	$(CC) $(CSW24_HYBRID_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-hybrid/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-hybrid
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-hybrid/scrabble.elf: $(BUILD_DIR)/csw24-hybrid/boot.o $(CSW24_HYBRID_C_OBJECTS) $(BUILD_DIR)/csw24-hybrid/kwg_data.o $(BUILD_DIR)/csw24-hybrid/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-hybrid.bin: $(BUILD_DIR)/csw24-hybrid/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

#
# Debug build with MULT_SMALL validation
#
.PHONY: debug
debug:
	$(MAKE) all DEBUG_FLAGS="-DMULT_SMALL_DEBUG=1"

#
# Utility targets
#
clean:
	rm -rf $(BUILD_DIR) $(OUT_DIR)

# Print symbol tables
symbols-nwl23-shadow: $(BUILD_DIR)/nwl23-shadow/scrabble.elf
	$(NM) -n $<

symbols-nwl23-noshadow: $(BUILD_DIR)/nwl23-noshadow/scrabble.elf
	$(NM) -n $<

symbols-csw24-shadow: $(BUILD_DIR)/csw24-shadow/scrabble.elf
	$(NM) -n $<

symbols-csw24-noshadow: $(BUILD_DIR)/csw24-noshadow/scrabble.elf
	$(NM) -n $<

# Generate KLV16 files from Magpie KLV2 format (run once)
data/NWL23.klv16:
	python3 tools/klv2_to_klv16.py $(MAGPIE_DATA)/NWL23.klv2 $@

data/CSW24.klv16:
	python3 tools/klv2_to_klv16.py $(MAGPIE_DATA)/CSW24.klv2 $@

# Regenerate all KLV16 files
klv16: data/NWL23.klv16 data/CSW24.klv16

#
# Native test build with sanitizers
#
NATIVE_CC = clang
NATIVE_CFLAGS = -g -O0 -Wall -Wextra -fsanitize=address,undefined -DUSE_SHADOW=1
NATIVE_LDFLAGS = -fsanitize=address,undefined

NATIVE_SOURCES = src/board.c src/game.c src/movegen.c src/klv.c src/kwg.c src/libc.c
NATIVE_OBJECTS = $(patsubst src/%.c,build/native/%.o,$(NATIVE_SOURCES))

build/native:
	@mkdir -p $@

build/native/%.o: src/%.c | build/native
	$(NATIVE_CC) $(NATIVE_CFLAGS) -Iinc -c -o $@ $<

build/native/kwg_data.o: build/nwl23-shadow/kwg_data.c | build/native
	$(NATIVE_CC) $(NATIVE_CFLAGS) -Iinc -c -o $@ $<

build/native/klv_data.o: build/nwl23-shadow/klv_data.c | build/native
	$(NATIVE_CC) $(NATIVE_CFLAGS) -Iinc -c -o $@ $<

build/native/test_native.o: test_native.c | build/native
	$(NATIVE_CC) $(NATIVE_CFLAGS) -Iinc -c -o $@ $<

test-native: nwl23-shadow build/native/test_native.o $(NATIVE_OBJECTS) build/native/kwg_data.o build/native/klv_data.o
	$(NATIVE_CC) $(NATIVE_LDFLAGS) -o build/native/test_native \
		build/native/test_native.o $(NATIVE_OBJECTS) \
		build/native/kwg_data.o build/native/klv_data.o
	@echo "Running native test with sanitizers..."
	./build/native/test_native 8

# Native test WITHOUT shadow
NATIVE_NOSHADOW_CFLAGS = -g -O0 -Wall -Wextra -fsanitize=address,undefined -DUSE_SHADOW=0
NATIVE_NOSHADOW_OBJECTS = $(patsubst src/%.c,build/native-noshadow/%.o,$(NATIVE_SOURCES))

build/native-noshadow:
	@mkdir -p $@

build/native-noshadow/%.o: src/%.c | build/native-noshadow
	$(NATIVE_CC) $(NATIVE_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-noshadow/kwg_data.o: build/nwl23-noshadow/kwg_data.c | build/native-noshadow
	$(NATIVE_CC) $(NATIVE_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-noshadow/klv_data.o: build/nwl23-noshadow/klv_data.c | build/native-noshadow
	$(NATIVE_CC) $(NATIVE_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-noshadow/test_native.o: test_native.c | build/native-noshadow
	$(NATIVE_CC) $(NATIVE_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

test-native-noshadow: nwl23-noshadow build/native-noshadow/test_native.o $(NATIVE_NOSHADOW_OBJECTS) build/native-noshadow/kwg_data.o build/native-noshadow/klv_data.o
	$(NATIVE_CC) $(NATIVE_LDFLAGS) -o build/native-noshadow/test_native \
		build/native-noshadow/test_native.o $(NATIVE_NOSHADOW_OBJECTS) \
		build/native-noshadow/kwg_data.o build/native-noshadow/klv_data.o
	@echo "Running native test (no shadow) with sanitizers..."
	./build/native-noshadow/test_native 8

# Optimized native test build (for timing)
# -fno-builtin prevents the compiler from replacing our custom memset/memcpy
# with recursive calls to themselves, which causes stack overflow at -O3
NATIVE_OPT_CFLAGS = -O3 -DNDEBUG -DUSE_SHADOW=1 -fno-builtin

NATIVE_OPT_OBJECTS = $(patsubst src/%.c,build/native-opt/%.o,$(NATIVE_SOURCES))

build/native-opt:
	@mkdir -p $@

build/native-opt/%.o: src/%.c | build/native-opt
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/native-opt/kwg_data.o: build/nwl23-shadow/kwg_data.c | build/native-opt
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/native-opt/klv_data.o: build/nwl23-shadow/klv_data.c | build/native-opt
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/native-opt/test_native.o: test_native.c | build/native-opt
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

test-native-opt: nwl23-shadow build/native-opt/test_native.o $(NATIVE_OPT_OBJECTS) build/native-opt/kwg_data.o build/native-opt/klv_data.o
	$(NATIVE_CC) -o build/native-opt/test_native \
		build/native-opt/test_native.o $(NATIVE_OPT_OBJECTS) \
		build/native-opt/kwg_data.o build/native-opt/klv_data.o
	@echo "Running optimized native test..."
	./build/native-opt/test_native 100

# Optimized native test WITHOUT shadow (for timing comparison)
NATIVE_OPT_NOSHADOW_CFLAGS = -O3 -DNDEBUG -DUSE_SHADOW=0 -fno-builtin
NATIVE_OPT_NOSHADOW_OBJECTS = $(patsubst src/%.c,build/native-opt-noshadow/%.o,$(NATIVE_SOURCES))

build/native-opt-noshadow:
	@mkdir -p $@

build/native-opt-noshadow/%.o: src/%.c | build/native-opt-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-opt-noshadow/kwg_data.o: build/nwl23-noshadow/kwg_data.c | build/native-opt-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-opt-noshadow/klv_data.o: build/nwl23-noshadow/klv_data.c | build/native-opt-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/native-opt-noshadow/test_native.o: test_native.c | build/native-opt-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

test-native-opt-noshadow: nwl23-noshadow build/native-opt-noshadow/test_native.o $(NATIVE_OPT_NOSHADOW_OBJECTS) build/native-opt-noshadow/kwg_data.o build/native-opt-noshadow/klv_data.o
	$(NATIVE_CC) -o build/native-opt-noshadow/test_native \
		build/native-opt-noshadow/test_native.o $(NATIVE_OPT_NOSHADOW_OBJECTS) \
		build/native-opt-noshadow/kwg_data.o build/native-opt-noshadow/klv_data.o
	@echo "Running optimized native test (no shadow)..."
	./build/native-opt-noshadow/test_native 100

#
# Batch testing builds (for running many games)
#

# NWL23 shadow batch
build/batch-nwl23-shadow:
	@mkdir -p $@

build/batch-nwl23-shadow/%.o: src/%.c | build/batch-nwl23-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow/test_batch.o: test_batch.c | build/batch-nwl23-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow/kwg_data.o: build/nwl23-shadow/kwg_data.c | build/batch-nwl23-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow/klv_data.o: build/nwl23-shadow/klv_data.c | build/batch-nwl23-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

BATCH_NWL23_SHADOW_OBJECTS = $(patsubst src/%.c,build/batch-nwl23-shadow/%.o,$(NATIVE_SOURCES))

build/batch-nwl23-shadow/test_batch: build/batch-nwl23-shadow/test_batch.o $(BATCH_NWL23_SHADOW_OBJECTS) build/batch-nwl23-shadow/kwg_data.o build/batch-nwl23-shadow/klv_data.o
	$(NATIVE_CC) -o $@ build/batch-nwl23-shadow/test_batch.o $(BATCH_NWL23_SHADOW_OBJECTS) \
		build/batch-nwl23-shadow/kwg_data.o build/batch-nwl23-shadow/klv_data.o

# NWL23 noshadow batch
build/batch-nwl23-noshadow:
	@mkdir -p $@

build/batch-nwl23-noshadow/%.o: src/%.c | build/batch-nwl23-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-noshadow/test_batch.o: test_batch.c | build/batch-nwl23-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-noshadow/kwg_data.o: build/nwl23-noshadow/kwg_data.c | build/batch-nwl23-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-noshadow/klv_data.o: build/nwl23-noshadow/klv_data.c | build/batch-nwl23-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

BATCH_NWL23_NOSHADOW_OBJECTS = $(patsubst src/%.c,build/batch-nwl23-noshadow/%.o,$(NATIVE_SOURCES))

build/batch-nwl23-noshadow/test_batch: build/batch-nwl23-noshadow/test_batch.o $(BATCH_NWL23_NOSHADOW_OBJECTS) build/batch-nwl23-noshadow/kwg_data.o build/batch-nwl23-noshadow/klv_data.o
	$(NATIVE_CC) -o $@ build/batch-nwl23-noshadow/test_batch.o $(BATCH_NWL23_NOSHADOW_OBJECTS) \
		build/batch-nwl23-noshadow/kwg_data.o build/batch-nwl23-noshadow/klv_data.o

# CSW24 shadow batch
build/batch-csw24-shadow:
	@mkdir -p $@

build/batch-csw24-shadow/%.o: src/%.c | build/batch-csw24-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-shadow/test_batch.o: test_batch.c | build/batch-csw24-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-shadow/kwg_data.o: build/csw24-shadow/kwg_data.c | build/batch-csw24-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-shadow/klv_data.o: build/csw24-shadow/klv_data.c | build/batch-csw24-shadow
	$(NATIVE_CC) $(NATIVE_OPT_CFLAGS) -Iinc -c -o $@ $<

BATCH_CSW24_SHADOW_OBJECTS = $(patsubst src/%.c,build/batch-csw24-shadow/%.o,$(NATIVE_SOURCES))

build/batch-csw24-shadow/test_batch: csw24-shadow build/batch-csw24-shadow/test_batch.o $(BATCH_CSW24_SHADOW_OBJECTS) build/batch-csw24-shadow/kwg_data.o build/batch-csw24-shadow/klv_data.o
	$(NATIVE_CC) -o $@ build/batch-csw24-shadow/test_batch.o $(BATCH_CSW24_SHADOW_OBJECTS) \
		build/batch-csw24-shadow/kwg_data.o build/batch-csw24-shadow/klv_data.o

# CSW24 noshadow batch
build/batch-csw24-noshadow:
	@mkdir -p $@

build/batch-csw24-noshadow/%.o: src/%.c | build/batch-csw24-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-noshadow/test_batch.o: test_batch.c | build/batch-csw24-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-noshadow/kwg_data.o: build/csw24-noshadow/kwg_data.c | build/batch-csw24-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-csw24-noshadow/klv_data.o: build/csw24-noshadow/klv_data.c | build/batch-csw24-noshadow
	$(NATIVE_CC) $(NATIVE_OPT_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

BATCH_CSW24_NOSHADOW_OBJECTS = $(patsubst src/%.c,build/batch-csw24-noshadow/%.o,$(NATIVE_SOURCES))

build/batch-csw24-noshadow/test_batch: csw24-noshadow build/batch-csw24-noshadow/test_batch.o $(BATCH_CSW24_NOSHADOW_OBJECTS) build/batch-csw24-noshadow/kwg_data.o build/batch-csw24-noshadow/klv_data.o
	$(NATIVE_CC) -o $@ build/batch-csw24-noshadow/test_batch.o $(BATCH_CSW24_NOSHADOW_OBJECTS) \
		build/batch-csw24-noshadow/kwg_data.o build/batch-csw24-noshadow/klv_data.o

# Build all batch test binaries
batch-builds: build/batch-nwl23-shadow/test_batch build/batch-nwl23-noshadow/test_batch \
              build/batch-csw24-shadow/test_batch build/batch-csw24-noshadow/test_batch

# Shadow debug batch (for debugging bad cutoffs)
BATCH_SHADOW_DEBUG_CFLAGS = -g -O0 -Wall -DUSE_SHADOW=1 -DUSE_SHADOW_DEBUG=1

build/batch-nwl23-shadow-debug:
	@mkdir -p $@

build/batch-nwl23-shadow-debug/%.o: src/%.c | build/batch-nwl23-shadow-debug
	$(NATIVE_CC) $(BATCH_SHADOW_DEBUG_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow-debug/test_batch.o: test_batch.c | build/batch-nwl23-shadow-debug
	$(NATIVE_CC) $(BATCH_SHADOW_DEBUG_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow-debug/kwg_data.o: build/nwl23-shadow/kwg_data.c | build/batch-nwl23-shadow-debug
	$(NATIVE_CC) $(BATCH_SHADOW_DEBUG_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-shadow-debug/klv_data.o: build/nwl23-shadow/klv_data.c | build/batch-nwl23-shadow-debug
	$(NATIVE_CC) $(BATCH_SHADOW_DEBUG_CFLAGS) -Iinc -c -o $@ $<

BATCH_NWL23_SHADOW_DEBUG_OBJECTS = $(patsubst src/%.c,build/batch-nwl23-shadow-debug/%.o,$(NATIVE_SOURCES))

build/batch-nwl23-shadow-debug/test_batch: nwl23-shadow build/batch-nwl23-shadow-debug/test_batch.o $(BATCH_NWL23_SHADOW_DEBUG_OBJECTS) build/batch-nwl23-shadow-debug/kwg_data.o build/batch-nwl23-shadow-debug/klv_data.o
	$(NATIVE_CC) $(BATCH_SHADOW_DEBUG_CFLAGS) -o $@ build/batch-nwl23-shadow-debug/test_batch.o $(BATCH_NWL23_SHADOW_DEBUG_OBJECTS) \
		build/batch-nwl23-shadow-debug/kwg_data.o build/batch-nwl23-shadow-debug/klv_data.o

batch-shadow-debug: build/batch-nwl23-shadow-debug/test_batch
	@echo "Shadow debug batch: build/batch-nwl23-shadow-debug/test_batch"

# Timing build (for profiling movegen phases)
BATCH_TIMING_CFLAGS = -O3 -DNDEBUG -DUSE_SHADOW=1 -DUSE_TIMING=1

build/batch-nwl23-timing:
	@mkdir -p $@

build/batch-nwl23-timing/%.o: src/%.c | build/batch-nwl23-timing
	$(NATIVE_CC) $(BATCH_TIMING_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing/test_batch.o: test_batch.c | build/batch-nwl23-timing
	$(NATIVE_CC) $(BATCH_TIMING_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing/kwg_data.o: build/nwl23-shadow/kwg_data.c | build/batch-nwl23-timing
	$(NATIVE_CC) $(BATCH_TIMING_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing/klv_data.o: build/nwl23-shadow/klv_data.c | build/batch-nwl23-timing
	$(NATIVE_CC) $(BATCH_TIMING_CFLAGS) -Iinc -c -o $@ $<

BATCH_NWL23_TIMING_OBJECTS = $(patsubst src/%.c,build/batch-nwl23-timing/%.o,$(NATIVE_SOURCES))

build/batch-nwl23-timing/test_batch: nwl23-shadow build/batch-nwl23-timing/test_batch.o $(BATCH_NWL23_TIMING_OBJECTS) build/batch-nwl23-timing/kwg_data.o build/batch-nwl23-timing/klv_data.o
	$(NATIVE_CC) -O3 -o $@ build/batch-nwl23-timing/test_batch.o $(BATCH_NWL23_TIMING_OBJECTS) \
		build/batch-nwl23-timing/kwg_data.o build/batch-nwl23-timing/klv_data.o

batch-timing: build/batch-nwl23-timing/test_batch
	@echo "Timing batch: build/batch-nwl23-timing/test_batch"

# Timing build for noshadow
BATCH_TIMING_NOSHADOW_CFLAGS = -O3 -DNDEBUG -DUSE_SHADOW=0 -DUSE_TIMING=1

build/batch-nwl23-timing-noshadow:
	@mkdir -p $@

build/batch-nwl23-timing-noshadow/%.o: src/%.c | build/batch-nwl23-timing-noshadow
	$(NATIVE_CC) $(BATCH_TIMING_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing-noshadow/test_batch.o: test_batch.c | build/batch-nwl23-timing-noshadow
	$(NATIVE_CC) $(BATCH_TIMING_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing-noshadow/kwg_data.o: build/nwl23-noshadow/kwg_data.c | build/batch-nwl23-timing-noshadow
	$(NATIVE_CC) $(BATCH_TIMING_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

build/batch-nwl23-timing-noshadow/klv_data.o: build/nwl23-noshadow/klv_data.c | build/batch-nwl23-timing-noshadow
	$(NATIVE_CC) $(BATCH_TIMING_NOSHADOW_CFLAGS) -Iinc -c -o $@ $<

BATCH_NWL23_TIMING_NOSHADOW_OBJECTS = $(patsubst src/%.c,build/batch-nwl23-timing-noshadow/%.o,$(NATIVE_SOURCES))

build/batch-nwl23-timing-noshadow/test_batch: nwl23-noshadow build/batch-nwl23-timing-noshadow/test_batch.o $(BATCH_NWL23_TIMING_NOSHADOW_OBJECTS) build/batch-nwl23-timing-noshadow/kwg_data.o build/batch-nwl23-timing-noshadow/klv_data.o
	$(NATIVE_CC) -O3 -o $@ build/batch-nwl23-timing-noshadow/test_batch.o $(BATCH_NWL23_TIMING_NOSHADOW_OBJECTS) \
		build/batch-nwl23-timing-noshadow/kwg_data.o build/batch-nwl23-timing-noshadow/klv_data.o

batch-timing-noshadow: build/batch-nwl23-timing-noshadow/test_batch
	@echo "Timing noshadow batch: build/batch-nwl23-timing-noshadow/test_batch"

#
# Debug builds with DWARF symbols (for disassembly explorer)
# These use -g -O2 to get debug info while keeping optimizations
#

# Debug compiler flags - adds -g for DWARF debug info
DEBUG_CFLAGS = -m68000 -Wall -O2 -fno-late-combine-instructions -g -fno-builtin -fshort-enums
DEBUG_CFLAGS += -I$(INC_DIR)
DEBUG_CFLAGS += -nostdlib -ffreestanding

# Debug linker flags - uses linker script that preserves DWARF
DEBUG_LDFLAGS = -T linker_debug.ld -nostdlib

#
# NWL23 Shadow Debug Build
#
NWL23_SHADOW_DEBUG_CFLAGS = $(DEBUG_CFLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=1
NWL23_SHADOW_DEBUG_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-shadow-debug/%.o,$(C_SOURCES))

$(BUILD_DIR)/nwl23-shadow-debug:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-shadow-debug/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-shadow-debug
	$(CC) $(NWL23_SHADOW_DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-debug/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-shadow-debug
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-shadow-debug/kwg_data.c: | $(BUILD_DIR)/nwl23-shadow-debug
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-shadow-debug/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-shadow-debug
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-shadow-debug/kwg_data.o: $(BUILD_DIR)/nwl23-shadow-debug/kwg_data.c
	$(CC) $(DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-debug/klv_data.o: $(BUILD_DIR)/nwl23-shadow-debug/klv_data.c
	$(CC) $(DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-debug/scrabble.elf: $(BUILD_DIR)/nwl23-shadow-debug/boot.o $(NWL23_SHADOW_DEBUG_C_OBJECTS) $(BUILD_DIR)/nwl23-shadow-debug/kwg_data.o $(BUILD_DIR)/nwl23-shadow-debug/klv_data.o
	$(LD) $(DEBUG_LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

nwl23-shadow-debug: dirs $(BUILD_DIR)/nwl23-shadow-debug/scrabble.elf
	@echo "NWL23 shadow debug ELF (with DWARF): $(BUILD_DIR)/nwl23-shadow-debug/scrabble.elf"

#
# CSW24 Shadow Debug Build
#
CSW24_SHADOW_DEBUG_CFLAGS = $(DEBUG_CFLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=1
CSW24_SHADOW_DEBUG_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-shadow-debug/%.o,$(C_SOURCES))

$(BUILD_DIR)/csw24-shadow-debug:
	@mkdir -p $@

$(BUILD_DIR)/csw24-shadow-debug/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-shadow-debug
	$(CC) $(CSW24_SHADOW_DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-debug/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-shadow-debug
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-shadow-debug/kwg_data.c: | $(BUILD_DIR)/csw24-shadow-debug
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-shadow-debug/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-shadow-debug
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-shadow-debug/kwg_data.o: $(BUILD_DIR)/csw24-shadow-debug/kwg_data.c
	$(CC) $(DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-debug/klv_data.o: $(BUILD_DIR)/csw24-shadow-debug/klv_data.c
	$(CC) $(DEBUG_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-debug/scrabble.elf: $(BUILD_DIR)/csw24-shadow-debug/boot.o $(CSW24_SHADOW_DEBUG_C_OBJECTS) $(BUILD_DIR)/csw24-shadow-debug/kwg_data.o $(BUILD_DIR)/csw24-shadow-debug/klv_data.o
	$(LD) $(DEBUG_LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

csw24-shadow-debug: dirs $(BUILD_DIR)/csw24-shadow-debug/scrabble.elf
	@echo "CSW24 shadow debug ELF (with DWARF): $(BUILD_DIR)/csw24-shadow-debug/scrabble.elf"

# Build all debug variants
debug-builds: nwl23-shadow-debug csw24-shadow-debug
	@echo ""
	@echo "=== Debug builds complete (with DWARF symbols) ==="
	@echo "Use these for disassembly explorer:"
	@echo "  bazel build //:disasm_nwl23_shadow_debug"
	@echo "  bazel build //:disasm_csw24_shadow_debug"

#
# Timing builds for benchmarking (COLLECT_MOVE_STATS=1)
# These builds instrument move generation to collect per-move timing statistics
#

# Timing compiler flags
TIMING_CFLAGS = $(CFLAGS) -DCOLLECT_MOVE_STATS=1

#
# NWL23 Shadow Timing Build
#
NWL23_SHADOW_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=1
NWL23_SHADOW_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-shadow-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/nwl23-shadow-timing:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-shadow-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-shadow-timing
	$(CC) $(NWL23_SHADOW_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-shadow-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-shadow-timing/kwg_data.c: | $(BUILD_DIR)/nwl23-shadow-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-shadow-timing/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-shadow-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-shadow-timing/kwg_data.o: $(BUILD_DIR)/nwl23-shadow-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-timing/klv_data.o: $(BUILD_DIR)/nwl23-shadow-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-shadow-timing/scrabble.elf: $(BUILD_DIR)/nwl23-shadow-timing/boot.o $(NWL23_SHADOW_TIMING_C_OBJECTS) $(BUILD_DIR)/nwl23-shadow-timing/kwg_data.o $(BUILD_DIR)/nwl23-shadow-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-shadow-timing.bin: $(BUILD_DIR)/nwl23-shadow-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

nwl23-shadow-timing: dirs $(OUT_DIR)/scrabble-nwl23-shadow-timing.bin
	@echo "NWL23 shadow timing ROM: $(OUT_DIR)/scrabble-nwl23-shadow-timing.bin"
	@echo "NWL23 shadow timing ELF: $(BUILD_DIR)/nwl23-shadow-timing/scrabble.elf"

#
# CSW24 Shadow Timing Build
#
CSW24_SHADOW_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=1
CSW24_SHADOW_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-shadow-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/csw24-shadow-timing:
	@mkdir -p $@

$(BUILD_DIR)/csw24-shadow-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-shadow-timing
	$(CC) $(CSW24_SHADOW_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-shadow-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-shadow-timing/kwg_data.c: | $(BUILD_DIR)/csw24-shadow-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-shadow-timing/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-shadow-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-shadow-timing/kwg_data.o: $(BUILD_DIR)/csw24-shadow-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-timing/klv_data.o: $(BUILD_DIR)/csw24-shadow-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-shadow-timing/scrabble.elf: $(BUILD_DIR)/csw24-shadow-timing/boot.o $(CSW24_SHADOW_TIMING_C_OBJECTS) $(BUILD_DIR)/csw24-shadow-timing/kwg_data.o $(BUILD_DIR)/csw24-shadow-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-shadow-timing.bin: $(BUILD_DIR)/csw24-shadow-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

csw24-shadow-timing: dirs $(OUT_DIR)/scrabble-csw24-shadow-timing.bin
	@echo "CSW24 shadow timing ROM: $(OUT_DIR)/scrabble-csw24-shadow-timing.bin"
	@echo "CSW24 shadow timing ELF: $(BUILD_DIR)/csw24-shadow-timing/scrabble.elf"

#
# NWL23 NoShadow Timing Build
#
NWL23_NOSHADOW_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=0
NWL23_NOSHADOW_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-noshadow-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/nwl23-noshadow-timing:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-noshadow-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-noshadow-timing
	$(CC) $(NWL23_NOSHADOW_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-noshadow-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-noshadow-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-noshadow-timing/kwg_data.c: | $(BUILD_DIR)/nwl23-noshadow-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-noshadow-timing/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-noshadow-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-noshadow-timing/kwg_data.o: $(BUILD_DIR)/nwl23-noshadow-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-noshadow-timing/klv_data.o: $(BUILD_DIR)/nwl23-noshadow-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-noshadow-timing/scrabble.elf: $(BUILD_DIR)/nwl23-noshadow-timing/boot.o $(NWL23_NOSHADOW_TIMING_C_OBJECTS) $(BUILD_DIR)/nwl23-noshadow-timing/kwg_data.o $(BUILD_DIR)/nwl23-noshadow-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-noshadow-timing.bin: $(BUILD_DIR)/nwl23-noshadow-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

nwl23-noshadow-timing: dirs $(OUT_DIR)/scrabble-nwl23-noshadow-timing.bin
	@echo "NWL23 noshadow timing ROM: $(OUT_DIR)/scrabble-nwl23-noshadow-timing.bin"
	@echo "NWL23 noshadow timing ELF: $(BUILD_DIR)/nwl23-noshadow-timing/scrabble.elf"

#
# CSW24 NoShadow Timing Build
#
CSW24_NOSHADOW_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=0
CSW24_NOSHADOW_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-noshadow-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/csw24-noshadow-timing:
	@mkdir -p $@

$(BUILD_DIR)/csw24-noshadow-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-noshadow-timing
	$(CC) $(CSW24_NOSHADOW_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-noshadow-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-noshadow-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-noshadow-timing/kwg_data.c: | $(BUILD_DIR)/csw24-noshadow-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-noshadow-timing/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-noshadow-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-noshadow-timing/kwg_data.o: $(BUILD_DIR)/csw24-noshadow-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-noshadow-timing/klv_data.o: $(BUILD_DIR)/csw24-noshadow-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-noshadow-timing/scrabble.elf: $(BUILD_DIR)/csw24-noshadow-timing/boot.o $(CSW24_NOSHADOW_TIMING_C_OBJECTS) $(BUILD_DIR)/csw24-noshadow-timing/kwg_data.o $(BUILD_DIR)/csw24-noshadow-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-noshadow-timing.bin: $(BUILD_DIR)/csw24-noshadow-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

csw24-noshadow-timing: dirs $(OUT_DIR)/scrabble-csw24-noshadow-timing.bin
	@echo "CSW24 noshadow timing ROM: $(OUT_DIR)/scrabble-csw24-noshadow-timing.bin"
	@echo "CSW24 noshadow timing ELF: $(BUILD_DIR)/csw24-noshadow-timing/scrabble.elf"

#
# NWL23 Hybrid Timing Build
#
NWL23_HYBRID_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"NWL23"' -DUSE_SHADOW=1 -DUSE_HYBRID=1
NWL23_HYBRID_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/nwl23-hybrid-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/nwl23-hybrid-timing:
	@mkdir -p $@

$(BUILD_DIR)/nwl23-hybrid-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/nwl23-hybrid-timing
	$(CC) $(NWL23_HYBRID_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-hybrid-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/nwl23-hybrid-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/nwl23-hybrid-timing/kwg_data.c: | $(BUILD_DIR)/nwl23-hybrid-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/NWL23.kwg $@

$(BUILD_DIR)/nwl23-hybrid-timing/klv_data.c: data/NWL23.klv16 | $(BUILD_DIR)/nwl23-hybrid-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/nwl23-hybrid-timing/kwg_data.o: $(BUILD_DIR)/nwl23-hybrid-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-hybrid-timing/klv_data.o: $(BUILD_DIR)/nwl23-hybrid-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/nwl23-hybrid-timing/scrabble.elf: $(BUILD_DIR)/nwl23-hybrid-timing/boot.o $(NWL23_HYBRID_TIMING_C_OBJECTS) $(BUILD_DIR)/nwl23-hybrid-timing/kwg_data.o $(BUILD_DIR)/nwl23-hybrid-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-nwl23-hybrid-timing.bin: $(BUILD_DIR)/nwl23-hybrid-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

nwl23-hybrid-timing: dirs $(OUT_DIR)/scrabble-nwl23-hybrid-timing.bin
	@echo "NWL23 hybrid timing ROM: $(OUT_DIR)/scrabble-nwl23-hybrid-timing.bin"
	@echo "NWL23 hybrid timing ELF: $(BUILD_DIR)/nwl23-hybrid-timing/scrabble.elf"

#
# CSW24 Hybrid Timing Build
#
CSW24_HYBRID_TIMING_CFLAGS = $(TIMING_CFLAGS) -DLEXICON_NAME='"CSW24"' -DUSE_SHADOW=1 -DUSE_HYBRID=1
CSW24_HYBRID_TIMING_C_OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/csw24-hybrid-timing/%.o,$(C_SOURCES))

$(BUILD_DIR)/csw24-hybrid-timing:
	@mkdir -p $@

$(BUILD_DIR)/csw24-hybrid-timing/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)/csw24-hybrid-timing
	$(CC) $(CSW24_HYBRID_TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-hybrid-timing/%.o: $(SRC_DIR)/%.s | $(BUILD_DIR)/csw24-hybrid-timing
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD_DIR)/csw24-hybrid-timing/kwg_data.c: | $(BUILD_DIR)/csw24-hybrid-timing
	python3 tools/kwg2c.py $(MAGPIE_DATA)/CSW24.kwg $@

$(BUILD_DIR)/csw24-hybrid-timing/klv_data.c: data/CSW24.klv16 | $(BUILD_DIR)/csw24-hybrid-timing
	python3 tools/klv2c.py $< $@

$(BUILD_DIR)/csw24-hybrid-timing/kwg_data.o: $(BUILD_DIR)/csw24-hybrid-timing/kwg_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-hybrid-timing/klv_data.o: $(BUILD_DIR)/csw24-hybrid-timing/klv_data.c
	$(CC) $(TIMING_CFLAGS) -c -o $@ $<

$(BUILD_DIR)/csw24-hybrid-timing/scrabble.elf: $(BUILD_DIR)/csw24-hybrid-timing/boot.o $(CSW24_HYBRID_TIMING_C_OBJECTS) $(BUILD_DIR)/csw24-hybrid-timing/kwg_data.o $(BUILD_DIR)/csw24-hybrid-timing/klv_data.o
	$(LD) $(LDFLAGS) -o $@ $^ $(LIBGCC)
	perl tools/gccbug.pl $@

$(OUT_DIR)/scrabble-csw24-hybrid-timing.bin: $(BUILD_DIR)/csw24-hybrid-timing/scrabble.elf | dirs
	$(OBJCOPY) -O binary $< $@
	@SIZE=$$(stat -f%z $@ 2>/dev/null || stat -c%s $@); \
	if [ $$SIZE -lt 131072 ]; then \
		dd if=/dev/zero bs=1 count=$$((131072 - $$SIZE)) >> $@ 2>/dev/null; \
	fi

csw24-hybrid-timing: dirs $(OUT_DIR)/scrabble-csw24-hybrid-timing.bin
	@echo "CSW24 hybrid timing ROM: $(OUT_DIR)/scrabble-csw24-hybrid-timing.bin"
	@echo "CSW24 hybrid timing ELF: $(BUILD_DIR)/csw24-hybrid-timing/scrabble.elf"

# Build all timing variants
timing-builds: nwl23-shadow-timing csw24-shadow-timing nwl23-noshadow-timing csw24-noshadow-timing nwl23-hybrid-timing csw24-hybrid-timing
	@echo ""
	@echo "=== Timing builds complete (with COLLECT_MOVE_STATS) ==="
	@echo "Run bazel test //tests/gxtest:scrabble_timing_test to benchmark"
