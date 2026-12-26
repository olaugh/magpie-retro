"""The emulated SPARCstation 5 (or the interpreter sunrun) behind the interface of ../vax/vaxcon.py, so that
../vax/play_game.py can play on it: CRAB_MACHINE=ss5 or CRAB_MACHINE=sunrun."""
import os,pty,sys,struct,fcntl,termios,signal
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,HERE+'/../vax')
from vaxcon import Vax,Screen
class Sun(Vax):
    def __init__(s,machine,name,flags,log=None):
        s.log=open(log,'w') if log else None; s.out=''; s.scr=Screen()
        pid,fd=pty.fork()
        if pid==0:
            os.nice(5);
            os.execv(HERE+'/play.sh',['play.sh',machine,name]+flags)
        s.pid,s.fd=pid,fd; fcntl.ioctl(fd,termios.TIOCSWINSZ,struct.pack('HHHH',24,80,0,0))
    def halt(s):
        s.quiet(3,20)
        try: os.killpg(s.pid,signal.SIGTERM)       # the pty's own process group: play.sh and the emulator it started
        except (ProcessLookupError,PermissionError): pass   # it has ended by itself (macOS says EPERM then)
        os.waitpid(s.pid,0)
