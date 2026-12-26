#!/bin/sh
# Free SPARCstation 5 for SunOS 4 programs: NetBSD 10/sparc kernel (SunOS emulation) and a root
# file system that holds only our init and the programs under test.
# usage: build.sh kernel          once, after NetBSD's build.sh has made the tools
#        build.sh root DIR IMAGE  DIR becomes / (it needs etc/jobs); init, devices and termcap are added
set -e
H=$(cd "$(dirname "$0")" && pwd); P=$(cd $H/../../.. && pwd); T=$P/emulators/build/sunos; N=$P/emulators/src/sunos/netbsd-10; B=$T/nb/tools/bin
case $1 in
kernel)
    printf 'include "arch/sparc/conf/GENERIC"\nno config netbsd\nconfig netbsd root on sd0a type ffs\n' > $N/sys/arch/sparc/conf/MUSEUM
    cd $N; HOST_CFLAGS="-O -w" ./build.sh -U -u -j3 -m sparc -O $T/nb/obj -T $T/nb/tools -D $T/nb/dest -R $T/nb/rel -V MKX11=no kernel=MUSEUM
    cp $T/nb/obj/sys/arch/sparc/compile/MUSEUM/netbsd $T/netbsd-MUSEUM ;;
root)
    D=$(cd "$2" && pwd); mkdir -p $D/sbin $D/bin $D/etc $D/dev $D/tmp; X=$T/cross/sparc-sun-sunos4.1.3/bin
    for x in init:sbin/init minish:bin/sh; do
        $T/gcc272/xgcc -B$T/gcc272/ -B$X/ -w -nostdinc -I$T/inc -O2 -c -o $T/x.o $H/${x%:*}.c 2>/dev/null
        rm -f $D/${x#*:}; $X/ld -dc -dp -e start -o $D/${x#*:} $T/lib/start.o $T/x.o -L$T/lib -lc; chmod 755 $D/${x#*:}
    done
    sed '/^#/d' $P/engines/acbot/sunos/termcap > $D/etc/termcap
    printf '/set uid=0 gid=0 mode=0755\n. type=dir\n./dev type=dir\n./dev/console type=char device=netbsd,0,0 mode=0666\n./dev/null type=char device=netbsd,3,2 mode=0666\n./dev/tty type=char device=netbsd,2,0 mode=0666\n' > $T/root.mtree
    $B/nbmakefs -t ffs -B big -s 64m -o version=1,bsize=8192,fsize=1024 -F $T/root.mtree -N $N/etc "$3.fs" $D
    python3 $H/../sunlabel.py "$3.fs" "$3" 0
    rm "$3.fs" ;;
esac
