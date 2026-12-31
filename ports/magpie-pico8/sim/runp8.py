# runp8.py <cart.p8> [seconds] [home]: a cartridge in headless PICO-8 until it prints DONE
import subprocess,sys,threading,tempfile
p=subprocess.Popen([__import__('os').environ.get('PICO8','/Applications/PICO-8.app/Contents/MacOS/pico8'),'-home',sys.argv[3] if len(sys.argv)>3 else tempfile.mkdtemp(),'-x',sys.argv[1]],stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
k=threading.Timer(float(sys.argv[2]) if len(sys.argv)>2 else 50,p.kill); k.start()
for l in p.stdout:
    l=l.decode('latin1')
    if not l.startswith('RUNNING'): sys.stdout.write(l); sys.stdout.flush()
    if 'error' in l: threading.Timer(1,p.kill).start()
    if l.startswith('DONE'): break
p.kill(); k.cancel()
