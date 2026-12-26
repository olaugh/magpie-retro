#!/bin/zsh
# everything the harness is proved with, about half a minute, one job at a time. LEX: where the lexicon files are. SEEDS, GAMES to do more
cd "$(dirname "$0")/.."; L=${LEX:-../../common/build}; D=${DICT:-NWL23}; bad=0; T=build/tmp; mkdir -p $T
ok() { if [[ $1 == 0 ]]; then echo "ok: $2"; else echo "FAILED: $2"; bad=1; fi; }
test/compare.sh 1 4000; ok $? "random instructions against qemu"
for s in $(seq 2 ${SEEDS:-5}); do test/compare.sh $s 12000 || bad=1; done
test/progs.sh; ok $? "C programs, ARM and Thumb, against qemu and the Mac"
build/nsx -ikb 0 -dkb 0 -svc 0 build/cyc.elf > $T/cyc; ok $? "pipeline: $(tail -1 $T/cyc)"
build/nsx -svc 0 build/mem.elf > $T/mem; ok $? "caches and RAM: $(tail -1 $T/mem)"
cp test/hello.txt $T/; build/nsx -w -dir $T build/hello.elf f 200 s $T/hello.ppm k A 3 e > $T/hello; [[ $? == 42 ]] && diff -q $T/hello test/hello.want >/dev/null; ok $? "the hooks"
for i in 0 1 2 3 4 5; do build/nsx build/broken$i.elf > $T/broken 2>&1; [[ $? == 3 ]]; ok $? "caught: $(head -1 $T/broken)"; done
for s in $(seq 1 ${GAMES:-5}); do build/nsx -dir $L build/mini.elf f $((60 + s * 7)) R $L/$D.gen.lex $L/$D.gen.lvs 1 $s > $T/robot 2>&1; ok $? "robot, seed $s: $(tail -1 $T/robot | grep -o '[0-9]* games.*wrong')"; done
# a game with some leaves spoiled must be noticed
mkdir -p $T/lex; cp $L/$D.gen.lex $L/$D.wk $T/lex/; python3 -I -c 'import sys; b = bytearray(open(sys.argv[1], "rb").read()); b[1::10] = bytes(x ^ 8 for x in b[1::10]); open(sys.argv[2], "wb").write(b)' $L/$D.gen.lvs $T/lex/$D.gen.lvs
build/nsx -dir $T/lex build/mini.elf f 95 R $L/$D.gen.lex $L/$D.gen.lvs 1 5 > $T/robot 2>&1; [[ $? == 1 ]] && grep -q "reviewed: [1-9][0-9]* wrong" $T/robot; ok $? "robot notices spoiled leaves: $(tail -1 $T/robot | grep -o '[0-9]* games.*wrong')"
exit $bad
