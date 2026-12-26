# disks: one for each lexicon, and for machines with 2 MB and more a second one, MAGPIE2: all of the leaves, which are read if it is in another drive, and for CSW24 the table of the rated players. A drawer for a hard disk has everything
DISK = dist/MAGPIE-NWL23.adf dist/MAGPIE-CSW24.adf dist/MAGPIE2-NWL23.adf dist/MAGPIE2-CSW24.adf
ICONS = $B/icons/ok
$(ICONS): tools/mkicon.py ; mkdir -p $B/icons; $(PY) $< $B/icons; touch $@
$B/boot.bin: $X/bootblock.s ; $(CC) -c $< -o $B/boot.o; m68k-elf-objcopy -O binary $B/boot.o $@
$B/ss: ; printf 'MAGPIE\n' > $@
$B/readme: README.txt ; cp $< $@
WK = $(COMMON)/build
dist/MAGPIE-NWL23.adf dist/MAGPIE-CSW24.adf: dist/MAGPIE-%.adf: $B/MAGPIE $B/boot.bin $B/ss $(ICONS) README.txt $X/mkadf.py
	mkdir -p dist; $(PY) $X/mkadf.py $@ -b $B/boot.bin -n MAGPIE $B/ss=s/startup-sequence $B/MAGPIE=MAGPIE $(TAB)/$*/$*.d68=$*.d68 $(TAB)/$*/$*.lv4=$*.lv4 $B/icons/tool.info=MAGPIE.info $B/icons/disk.info=Disk.info README.txt=README $(if $(filter NWL23,$*),$(WK)/NWL23.wk=NWL23.wk)
dist/MAGPIE2-NWL23.adf: $(ICONS) $X/mkadf.py ; mkdir -p dist; $(PY) $X/mkadf.py $@ -n MAGPIE2 $(TAB)/NWL23/NWL23.lvs=NWL23.lvs $B/icons/disk.info=Disk.info
dist/MAGPIE2-CSW24.adf: $(ICONS) $X/mkadf.py ; mkdir -p dist; $(PY) $X/mkadf.py $@ -n MAGPIE2 $(WK)/CSW24.wk=CSW24.wk $(TAB)/CSW24/CSW24.lvs=CSW24.lvs $B/icons/disk.info=Disk.info
disks: $(DISK) drawer
drawer: $B/MAGPIE $(ICONS)
	mkdir -p dist/MAGPIE; cp $B/MAGPIE dist/MAGPIE/MAGPIE; cp $B/icons/tool.info dist/MAGPIE/MAGPIE.info; cp $B/icons/drawer.info dist/MAGPIE.info; cp README.txt dist/MAGPIE/README
	for l in NWL23 CSW24; do cp $(TAB)/$$l/$$l.d68 $(TAB)/$$l/$$l.lv4 $(TAB)/$$l/$$l.lvs $(WK)/$$l.wk dist/MAGPIE/; done
.PHONY: drawer
# the referee: see test/play.c. Other tests: test/ref.sh with RULES=1 or MONKEY=n, test/modes.sh, test/keep.sh, test/wb.sh, test/saves.sh (disks changed, protected or missing), MAGPIE TEST in a shell and `play CHECK`
test: disks ; COMMON=$(COMMON) B=$B sh test/build.sh; COMMON=$(COMMON) B=$B LEV=0 RULES=1 FIRST=1 CLOCK=0 sh test/ref.sh NWL23 1 1; COMMON=$(COMMON) B=$B sh test/ref.sh NWL23 4 1; COMMON=$(COMMON) B=$B LEV=0 sh test/ref.sh CSW24 2 1
