# Source this: the DJGPP cross compiler, QEMU's plugin header, the work directory.
CHESS=${CHESS:-/Users/john/sources/dec18-mmxchess}   # read only
DJ=$CHESS/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-
WORK=${WORK:-/private/tmp/claude-501/dossnap/work/p5sim}
QEMU_INC=${QEMU_INC:-$(brew --prefix qemu)/include}
export MTOOLS_SKIP_CHECK=1
