# make test: the hello program and the checks of the SDK, in the mock calculator (qemu)
LLVM ?= /Users/john/sources/llvm-mos-dl/llvm-mos/bin
A = -target armv5te-none-eabi -mcpu=arm926ej-s -marm
B = build
test: $(B)/mock.elf
	$(MAKE) -C ../hello
	$(MAKE) -f selftest.mk
	./run.sh ../hello/build/hello.tns hello.keys
	./run.sh $(B)/selftest.tns selftest.keys
$(B)/mock.elf: mock.c mock.S mock.ld
	mkdir -p $(B)
	clang $(A) -O2 -ffreestanding -fno-builtin -fno-pic -fno-unwind-tables -fno-asynchronous-unwind-tables -Wall -Wno-misleading-indentation -c mock.c -o $(B)/mock.c.o
	clang $(A) -c mock.S -o $(B)/mock.S.o
	$(LLVM)/ld.lld -m armelf_linux_eabi -T mock.ld $(B)/mock.S.o $(B)/mock.c.o -o $@
clean:
	rm -rf $(B)
.PHONY: test clean
