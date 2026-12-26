# mkbios.py DIR zoom-rom.py: the two BIOS archives the emulator wants, all of free parts: nullbios, its own zoom table, an empty font and a silent Z80 program
import sys, os, subprocess, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); from m1 import m1
d = sys.argv[1]; lo = d + '/000-lo.lo'; subprocess.check_call([sys.executable, '-I', sys.argv[2], '-o', lo])
for h, n, z in ((0, 'neo-epo.bin', 'aes.zip'), (1, 'sp-s2.sp1', 'neogeo.zip')):
    with zipfile.ZipFile(d + '/' + z, 'w', zipfile.ZIP_DEFLATED) as f:
        f.write('%s/b%d.bin' % (d, h), n); f.write(lo, '000-lo.lo'); f.writestr('sfix.sfix', bytes(131072)); f.writestr('sm1.sm1', m1())
