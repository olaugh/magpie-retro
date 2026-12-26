#!/bin/bash
# Which constants matter: one run of MEMBENCH, each constant moved alone (430TX base).
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; source "$here/env.sh"
printf 'MEMBENCH > C:\\OUT.TXT\n' > "$WORK/sens.bat"
"$here/run_qemu.sh" sens "$WORK/sens.bat" "$WORK/bin/MEMBENCH.EXE" -- cfg=tx cfg=hit10=tx:hit=10 cfg=conf8=tx:conflict=8 \
  cfg=empty=tx:conflict=3.5 cfg=walk10=tx:walk=10 cfg=norefr=tx:refresh=0 cfg=cast12=tx:castout=12 cfg=lim512=tx:l2limit=512 \
  cfg=nol2=tx:l2kb=0 cfg=l1ab0=tx:l1above=0 cfg=lhit=tx:loadhit=1 cfg=4k=tx:pages=4 cfg=4kfill=tx:pages=4:walkl1=1:walk=26 >/dev/null
python3 -I "$here/report.py" "$WORK/sens.txt" "$WORK/sens.win"
