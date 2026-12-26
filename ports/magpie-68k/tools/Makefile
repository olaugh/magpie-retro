# The proof programs and their disks: make, then make run. What each part is: TOOLS.md
COMMON ?= ../../common
B ?= /private/tmp/claude-501/m68k/tools
DL ?= ../../tools-dl/m68k-tools
# -fno-late-combine-instructions: GCC 15 and 16 make wrong 68000 code with it (PR 123853, PR 125728); gccbug.pl looks at every program linked
CC = m68k-elf-gcc -m68000 -Os -fno-late-combine-instructions -fomit-frame-pointer -ffreestanding --param=min-pagesize=0 -fno-builtin -fno-tree-loop-distribute-patterns -Wall -Wextra -Wno-misleading-indentation -Imach -Idraw -I$(COMMON)
DRAWC = pix theme text plays layout fonts board
SRC = test demo rnd
all: $(B)/st/test.st $(B)/amiga/test.adf
$(B)/%/ok:
	mkdir -p $(@D); touch $@
ST = -DPOINTER -DFONTS_ST
AM = -DFONTS_AMIGA
OBJ = $(addsuffix .o,$(DRAWC) $(SRC) pix68 spin log)
VPATH = draw test mach
$(B)/st/%.o: %.c $(B)/st/ok $(wildcard */*.h) ; $(CC) $(ST) -c $< -o $@
$(addprefix $(B)/st/,pix.o text.o board.o) $(addprefix $(B)/amiga/,pix.o text.o board.o): CC += -O2
$(B)/st/%.o: %.s $(B)/st/ok ; $(CC) -c $< -o $@
$(B)/amiga/%.o: %.c $(B)/amiga/ok $(wildcard */*.h) ; $(CC) $(AM) -c $< -o $@
$(B)/amiga/%.o: %.s $(B)/amiga/ok ; $(CC) -c $< -o $@
$(B)/st/test.elf: $(addprefix $(B)/st/,st0.o st.o ptr.o $(OBJ)) exe/st.ld
	$(CC) -nostdlib -Wl,--emit-relocs -T exe/st.ld -o $@ $(filter %.o,$^) $(filter %.a,$^) -lgcc && perl gccbug.pl $@ && m68k-elf-nm $@ > $(@:.elf=.sym)
$(B)/amiga/test.elf: $(addprefix $(B)/amiga/,amiga0.o amiga.o $(OBJ)) exe/amiga.ld
	$(CC) -nostdlib -Wl,--emit-relocs -T exe/amiga.ld -o $@ $(filter %.o,$^) -lgcc && perl gccbug.pl $@ && m68k-elf-nm $@ > $(@:.elf=.sym)
$(B)/st/TEST.PRG: $(B)/st/test.elf exe/elf2exe.py ; python3 -I exe/elf2exe.py st $< $@
$(B)/amiga/test: $(B)/amiga/test.elf exe/elf2exe.py ; python3 -I exe/elf2exe.py amiga $< $@
$(B)/big.dat: ; python3 -I test/mkbig.py $@
$(B)/amiga/boot.bin: exe/bootblock.s ; $(CC) -c $< -o $(B)/amiga/boot.o; m68k-elf-objcopy -O binary $(B)/amiga/boot.o $@
$(B)/st/test.st: $(B)/st/TEST.PRG $(B)/big.dat exe/mkst.py ; python3 -I exe/mkst.py $@ $<=AUTO/TEST.PRG $(B)/big.dat=BIG.DAT
$(B)/amiga/test.adf: $(B)/amiga/test $(B)/big.dat $(B)/amiga/boot.bin exe/mkadf.py ; printf 'test\n' > $(B)/amiga/ss; python3 -I exe/mkadf.py $@ -b $(B)/amiga/boot.bin $<=test $(B)/amiga/ss=s/startup-sequence $(B)/big.dat=BIG.DAT
fonts: ; COMMON=$(COMMON) python3 -I draw/mkfonts.py; python3 -I draw/layoutcheck.py
.PHONY: all fonts
.SECONDARY:
ref: ; sed 's/pix_fill/c_fill/g; s/pix_glyph/c_glyph/g' draw/pix.c > $(B)/c_pix.c; cc -DHOST -DFONTS_ALL -DDRAWN_TO -Wall -Wextra -O1 -fsanitize=address,undefined -Imach -Idraw -o $(B)/ref test/ref.c test/rnd.c $(B)/c_pix.c draw/pixc.c draw/theme.c draw/fonts.c draw/layout.c; $(B)/ref 1500
run: all ref ; sh test/run.sh $(B)/run $(B)
lists: ; COMMON=$(COMMON) sh test/lists.sh $(B)/lists; COMMON=$(COMMON) sh test/lists.sh $(B)/stress stress
.PHONY: run ref lists
