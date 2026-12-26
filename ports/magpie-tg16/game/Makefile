# make: both cards, build/magpie-CSW24.pce and build/magpie-NWL23.pce. make mine: the owner's settings, build/magpie-mine-*.pce. make test: the robot, 12 games in each of four builds. make mash: any buttons at all. make emus: against Mesen's and Geargrafx's cores. make pictures
P=cd .. &&
all: eng
	$P python3 -I game/build.py
mine: eng
	$P python3 -I game/build.py -mine
eng: ../build/fonts1.c
	$P python3 -I tools/patch.py common/engine.c build/engine_n.c && test/mk.sh
../build/fonts1.c: ../tools/fonts.py fonts2.py
	$P python3 tools/fonts.py && python3 game/fonts2.py
robot: all mine
	$P nice game/test/mk.sh
test: robot
	$P nice game/test/run.sh 12
mash: robot
	$P nice game/test/mash.sh
saves: robot
	$P for r in "robot_NWL23 NWL23 0 9" "robot_CSW24 CSW24 20 29" "robotm_NWL23 NWL23 40 49 -mine" "robotm_CSW24 CSW24 60 69 -mine"; do nice build/$$r -bram & done; wait; nice game/test/saves.sh CSW24 && nice game/test/saves.sh NWL23 1500 777
emus: all
	$P nice game/test/emus.sh CSW24 && nice game/test/emus.sh NWL23 170000 777
pictures: robot
	$P nice game/test/pics.sh
.PHONY: all mine eng robot test mash saves emus pictures
