# Rules for a .tns. Set NAME, SRCS (.c files, by any path) and TITLE, then include this. Needs only Apple's clang, ld.lld, llvm-objcopy and python3.
COMMON ?= ../common
LLVM ?= /Users/john/sources/llvm-mos-dl/llvm-mos/bin
SDK := $(dir $(lastword $(MAKEFILE_LIST)))
B ?= build
AUTHOR ?= 
NOTICE ?= 
VERSION ?= 1
ARCH = -target armv5te-none-eabi -mcpu=arm926ej-s -marm -mfloat-abi=soft
CFLAGS += $(ARCH) -O2 -ffreestanding -fno-pic -fno-common -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -I$(SDK)
LINK = $(LLVM)/ld.lld -m armelf_linux_eabi -T $(SDK)nspire.ld --gc-sections --emit-relocs
OBJS = $(patsubst %,$(B)/%.o,$(notdir $(SRCS)) start.S rt.S nspire.c)
VPATH = $(sort $(dir $(SRCS))) $(SDK)
# any address does for the check; Ndless gives multiples of 4 only
CHECK_AT = 0x11234568
$(B)/$(NAME).tns: $(OBJS) $(SDK)nspire.ld $(SDK)mktns.py $(SDK)checktns.py
	$(LINK) --defsym=BASE=0 $(OBJS) -o $(B)/$(NAME).elf
	$(LINK) --defsym=BASE=$(CHECK_AT) $(OBJS) -o $(B)/$(NAME).at.elf
	$(LLVM)/llvm-objcopy -O binary $(B)/$(NAME).at.elf $(B)/$(NAME).at.bin
	@! xcrun objdump -d --no-show-raw-insn $(B)/$(NAME).elf | grep -E '	(ldrd|strd)	' || { echo "ldrd/strd: Ndless loads us at multiples of 4, they need 8"; exit 1; }
	python3 $(SDK)mktns.py $(B)/$(NAME).elf $@.new --name "$(TITLE)" --author "$(AUTHOR)" --notice "$(NOTICE)" --version $(VERSION)
	python3 $(SDK)checktns.py $@.new $(CHECK_AT) $(B)/$(NAME).at.bin
	mv $@.new $@
$(B)/%.c.o: %.c $(SDK)nspire.h | $(B)
	clang $(CFLAGS) -c $< -o $@
$(B)/%.S.o: %.S | $(B)
	clang $(ARCH) -c $< -o $@
$(B):
	mkdir -p $@
clean:
	rm -rf $(B)
.PHONY: clean
