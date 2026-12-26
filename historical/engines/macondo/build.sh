#!/bin/bash
# build.sh VERSION [go build flags, e.g. -race]: work/bin/macondo_line-VERSION (or with the suffix in $OUT) from the untouched files of that release.
# Needs work/env.sh (module cache of its own, checksum database on) and, for 1.x, the Zig 0.17.1 compiler in work/zig.
set -e; cd "$(dirname "$0")"; V=$1; shift; W=$PWD/work; D=$W/macondo-$V; L=$PWD/line; . work/env.sh; mkdir -p work/bin
G=$HOME/sources/retro-scrabble/original/macondo/macondo.git
[ -d $D ] || { mkdir $D; git --git-dir=$G archive v$V -- . ':(exclude)notebooks' ':(exclude)docs' ':(exclude)gui' ':(exclude)pytorch' | tar x -C $D; }
if [ "${V%%.*}" = 1 ]; then (cd $D/zigcore; ZIG_GLOBAL_CACHE_DIR=$W/zigcache nice $W/zig/zig-aarch64-macos-0.17.1/zig build -j4 -Doptimize=ReleaseFast -Dversion=v$V); cp $D/zigcore/zig-out/bin/macondo-zig work/bin/macondo-zig-$V; (cd line; GOFLAGS= nice go build -o $W/bin/siu_line siu_line.go); exit; fi
C=$D/cmd/line; mkdir -p $C; rm -f $C/*.go; cp line/main.go $C/
case $V in
0.2.10) cp line/glue-0210.go $C/;;
0.2.11) cp line/glue-0211.go $C/;;
0.4.4) cp line/glue-044.go line/glue-first.go $C/;;
0.4.8) sed 's/@INIT@/p.MoveGenerator(), \&p.Game/; s/@SIMINIT@//' line/glue-runner.go.in > $C/glue.go; cp line/glue-words.go line/glue-first.go $C/;;
0.4.13) sed 's/@INIT@/p.MoveGenerator(), second(), \&p.Game, \&conf/; s/@SIMINIT@/, \&conf/' line/glue-runner.go.in > $C/glue.go; cp line/glue-words.go line/glue-first.go line/glue-second.go $C/;;
*)  T=github.com/domino14/word-golib/tilemapping; U=UserVisiblePlayedTiles
    if grep -q '^	github.com/domino14/word-golib' $D/go.mod; then :; elif [ -d $D/tilemapping ]; then T=github.com/domino14/macondo/tilemapping; else T=github.com/domino14/macondo/alphabet; U=UserVisible; fi
    P=; if grep -q '^type ParsedCGP' $D/cgp/parse.go; then P=.Game; fi
    sed "s#@TILEMAPPING@#$T#; s/@VISIBLE@/$U/; s/@GAME@/$P/" line/glue-bot.go.in > $C/glue.go
    if grep -q viper.Viper $D/config/config.go; then cp line/glue-config-new.go $C/; else cp line/glue-config-old.go $C/; fi
    if grep -q SetEndgameThreads $D/ai/bot/bot_player.go; then cp line/glue-more-threads.go $C/; else cp line/glue-more-none.go $C/; fi;;
esac
if [ $V = 0.8.5 ]; then M=$W/memory-4gb; mkdir -p $M; chmod u+w $M/* 2>/dev/null || true; cp $GOMODCACHE/github.com/pbnjay/memory@*/{go.mod,memory.go} $M/ 2>/dev/null || { printf 'module github.com/pbnjay/memory\n\ngo 1.16\n' > $M/go.mod; printf 'package memory\n\nfunc TotalMemory() uint64 { return sysTotalMemory() }\n\nfunc FreeMemory() uint64 { return sysFreeMemory() }\n' > $M/memory.go; }; chmod u+w $M/*; cp line/totalmem.go $M/; cp $D/go.sum $W/line-0.8.5.sum; cp $D/go.mod $W/line-0.8.5.mod; printf '\nreplace github.com/pbnjay/memory => %s\n' $M >> $W/line-0.8.5.mod; set -- -modfile=$W/line-0.8.5.mod "$@"; fi
# the modules are those named in the release's own go.mod and go.sum; nothing is updated
(cd $D; nice go build -p 4 "$@" -o $W/bin/macondo_line-$V$OUT ./cmd/line)
