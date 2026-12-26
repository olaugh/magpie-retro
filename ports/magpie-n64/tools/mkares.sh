#!/bin/bash
# Builds build/n64 (tests, no window) and build/n64play (tools/play.sh) from ares (../tools-dl/neogeo-ares, ISC and others, read only): its Nintendo 64 with a clock counter and tools/ares/model.py's costs put into a copy
set -e; cd "$(dirname "$0")/.."; D=$PWD; A=$D/../tools-dl/neogeo-ares/ares; O=$D/work/ares; mkdir -p $O/inc/n64 $O/o build
R=$A/ares/n64/vulkan/parallel-rdp
[ -d $O/inc/n64/cpu ] && [ $O/inc/stamp -nt tools/ares/model.py ] || { rm -rf $O/inc/n64; mkdir -p $O/inc/n64; cp -R $A/ares/n64/cpu $A/ares/n64/n64.cpp $O/inc/n64/; mkdir $O/inc/n64/system; sed "s/private:/public:/" $A/ares/n64/system/system.hpp > $O/inc/n64/system/system.hpp; python3 -I tools/ares/model.py $O/inc/n64; touch $O/inc/stamp; }
sed 's/#include <ares\/resource\/resource.cpp>//; s/@[A-Z_]*@/x/' $A/ares/ares/ares.cpp.in > $O/ares.cpp.new; cmp -s $O/ares.cpp.new $O/ares.cpp || cp $O/ares.cpp.new $O/ares.cpp; mkdir -p $O/inc/ares/resource
export F="-O2 -w -DVULKAN -DPROFILE_PERFORMANCE -DSLJIT_HAVE_CONFIG_PRE=1 -DSLJIT_HAVE_CONFIG_POST=1 -DVK_NO_PROTOTYPES -I$O/inc -I$A/ares -I$A -I$A/nall -I$A/thirdparty -I$A/thirdparty/sljit/sljit_src -I$R/parallel-rdp -I$R/volk -I$R/vulkan -I$R/vulkan-headers/include -I$R/util" O
{ echo $O/ares.cpp; echo $O/inc/n64/n64.cpp; echo $A/ares/component/processor/sm5k/sm5k.cpp; echo $A/ares/component/arcade/dip-switches.cpp; echo $A/ares/ares/memory/fixed-allocator.cpp; echo $A/nall/nall/nall.cpp; echo $A/libco/libco.c; echo $A/thirdparty/sljit/sljit_src/sljitLir.c; echo $A/thirdparty/sljitAllocator.cpp; echo $A/ares/n64/vulkan/vulkan.cpp
  (cd $R; ls parallel-rdp/*.cpp vulkan/*.cpp vulkan/texture/texture_format.cpp util/{arena_allocator,logging,thread_id,aligned_alloc,timer,timeline_trace_file,thread_name,environment}.cpp volk/volk.c | sed "s|^|$R/|"); } | grep -v 'fossilize\|wsi\|renderdoc\|performance_query\|vulkan_managers' > $O/list
cat > $O/one.sh <<'X'
f=$1; o=$O/o/$(echo $f | md5 | cut -c1-8)-$(basename $f).o; [ $o -nt $f ] && [ $o -nt $O/inc/stamp -o "${f#*inc}" = "$f" ] && exit 0
case $f in *.c) nice -n 10 clang $F -c -o $o $f;; *) nice -n 10 clang++ -std=c++20 $F -c -o $o $f;; esac || { echo "failed: $f"; exit 255; }
X
xargs -P 4 -n 1 bash $O/one.sh < $O/list
L="-framework CoreFoundation -framework IOKit"; clang++ -std=c++20 $F -o build/n64 tools/ares/n64.cpp $O/o/*.o $L
[ -f tools/ares/play.cpp ] && clang++ -std=c++20 $F -I/opt/homebrew/include -o build/n64play tools/ares/play.cpp $O/o/*.o $L -L/opt/homebrew/lib -lSDL3; ls -la build/n64*
