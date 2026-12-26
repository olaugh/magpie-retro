# Source this. Everything written goes to $P5W
DOS="$(cd "$(dirname "${BASH_SOURCE[0]:-$0}")/.." && pwd)"
COMMON=${COMMON:-$DOS/../common}
LEXICA=${LEXICA:-$DOS/../tools-dl/magpie-main/MAGPIE/data/lexica}
P5W=${P5W:-/private/tmp/claude-501/dossnap/work/p5}
CHESS=${CHESS:-/Users/john/sources/dec18-mmxchess}
DJ=$CHESS/third_party/djgpp-x/djgpp/bin/i586-pc-msdosdjgpp-
CWSDPMI=$CHESS/third_party/dl-cwsdpmi/bin/CWSDPMI.EXE
BOX86=/Applications/86Box.app
export MTOOLS_SKIP_CHECK=1
