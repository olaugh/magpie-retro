#!/bin/zsh
# collect-ports.sh REPO: copies our own source for every port into REPO/ports, side by side as here, so that relative paths still work.
# Allowed kinds of file only. Never: ROMs, disk images, word lists and tables made from them, emulators, downloads, build output.
R=$1; S=${0:A:h}; [[ -d $R/.git || -f $R/.git ]] || { echo "not a repository: $R"; exit 1; }
F=(--exclude=.git --exclude=build/ --exclude=work/ --exclude=dl/ --exclude=out/ --exclude=dist/ --exclude=disks/ --exclude=words/ --exclude=saves/ --exclude=ref/ --exclude=__pycache__/ --exclude=.DS_Store --exclude='run[0-9]*/' --exclude=final/ --exclude=port-brief.md --exclude=USER-DIRECTION.md --exclude=FEEDBACK.md --exclude=NWL23.txt --exclude=CSW24.txt)
for e in c h cc cpp hpp s S asm inc i m mm rs swift ld lds x cfg conf mk sh py pl lua js toml md rc def cmd bat gcg diff patch list exp plist; F+=(--include="*.$e")
F+=(--include='dxtiles/**.txt' --include='*.gas' --include='*.lock' --include='*.want' --include='*.keys' --include=.gitignore --include=FROZEN.txt --include=settings.txt)
F+=(--include=Makefile --include='*/' --include='pictures/*.png' --exclude='*')
mkdir -p $R/ports
for d in common samplepos magpie-{dos,68k,tg16,neogeo,jaguar,n64,psx,psp,gamecube,wii,nes,lynx,sms,nspire}; do rsync -a --prune-empty-dirs $F $S/$d/ $R/ports/$d/; done
for d in retro snes gameboy; do rsync -a --prune-empty-dirs $F $S/magpie-$d/play/ $R/ports/magpie-$d/play/; done
cp $S/scratch-move.sh $S/collect-ports.sh $S/DESKTOP.md $R/ports/ 2>/dev/null; cp $S/magpie-retro/tools/gccbug.pl $R/tools/
# what the historical engines need to run: ours only. ACBot, the simulated Mavens, word lists, game records and letters stay out.
H=$HOME/sources/retro-scrabble; V=$HOME/sources/retro-scrabble-private; O=$R/historical
X=(--exclude=.DS_Store --exclude=__pycache__/ --exclude=work/ --exclude=results/ --exclude=build/ --exclude='*.o' --exclude='*.gz' --exclude=acbot/ --exclude=acbot-2001/ --exclude=fast/ --exclude=dictionaries/ --exclude='src-*' --exclude='thomas-1989' --exclude='*binaries' --exclude=golden/ --exclude=app/ --exclude=scrab --exclude=scrabq --exclude=scrab-signed)
mkdir -p $O/toolchains/riscos $O/toolchains/sunos $O/emulators $O/machines
rsync -a --prune-empty-dirs $X $H/automation $H/engines $O/; rsync -a --prune-empty-dirs --exclude=.DS_Store $H/patches $O/
rsync -a --prune-empty-dirs $X $H/tests $O/
rsync -a $X $H/emulators/{arcem-headless,arm2-harness} $O/emulators/
rsync -a $X $H/toolchains/crab-host $O/toolchains/; rsync -a $X $H/toolchains/riscos/{env.sh,patches,scripts} $O/toolchains/riscos/
rsync -a $X --exclude=cross/ $H/toolchains/sunos/ $O/toolchains/sunos/
for m in winxp win311; do mkdir -p $O/machines/$m; for f in m.py settle.py bp.py fat.py run.sh; do [[ -f $V/$m/$f ]] && cp $V/$m/$f $O/machines/$m/; done; done
mkdir -p $O/machines/xp3dfx $O/engines/tsp; cp $V/box86/xp3dfx/{play.sh,86box.cfg} $O/machines/xp3dfx/; cp $V/files/tsp-windows/decode.py $O/engines/tsp/
