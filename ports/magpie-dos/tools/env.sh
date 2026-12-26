# Source this: the DJGPP cross compiler and the emulators. Everything written goes to $WORK.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)"
CHESS=${CHESS:-/Users/john/sources/dec18-mmxchess}
DJ=$CHESS/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-
WORK=${WORK:-/private/tmp/claude-501/dossnap/work/screen}
CWSDPMI=$CHESS/third_party/dl-cwsdpmi/bin/CWSDPMI.EXE
BOX86=/Applications/86Box.app
export MTOOLS_SKIP_CHECK=1
