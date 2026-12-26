/* What 4.3BSD's curses and Crab call and toolchains/sunos/libc lacks. Ours.
   gtty and stty: the old terminal calls, over the termios calls of SunOS 4. */
#include <termios.h>
#include <string.h>
struct old { char ispeed, ospeed, erase, kill; short flags; };		/* struct sgttyb, see ../include/sgtty.h */
static speed_t speeds[16] = { 0,50,75,110,134,150,200,300,600,1200,1800,2400,4800,9600,19200,38400 };
int gtty(fd, o) int fd; struct old *o;
{
    struct termios t; int i;
    if (tcgetattr(fd, &t) == -1) return -1;
    bzero(o, sizeof *o);
    for (i = 0; i < 16; i++) if (speeds[i] == t.c_ospeed) o->ispeed = o->ospeed = i;
    o->erase = t.c_cc[VERASE]; o->kill = t.c_cc[VKILL];
    if (!(t.c_lflag & ICANON)) o->flags |= t.c_lflag & ISIG ? 0x02 : 0x20;	/* CBREAK, RAW */
    if (t.c_lflag & ECHO) o->flags |= 0x08;
    if (t.c_iflag & ICRNL) o->flags |= 0x10;					/* CRMOD */
    if (t.c_oflag & OXTABS) o->flags |= 0x0c00;
    return 0;
}
int stty(fd, o) int fd; struct old *o;
{
    struct termios t; int f = o->flags, raw = f & 0x20;
    if (tcgetattr(fd, &t) == -1) return -1;
    t.c_cc[VERASE] = o->erase; t.c_cc[VKILL] = o->kill;
    t.c_lflag &= ~(ICANON | ISIG | ECHO | IEXTEN);
    if (!raw) t.c_lflag |= ISIG;
    if (!raw && !(f & 0x02)) t.c_lflag |= ICANON; else { t.c_cc[VMIN] = 1; t.c_cc[VTIME] = 0; }
    if (f & 0x08) t.c_lflag |= ECHO;
    t.c_iflag &= ~(ICRNL | IXON); if (!raw) t.c_iflag |= IXON | (f & 0x10 ? ICRNL : 0);
    t.c_oflag &= ~(OPOST | ONLCR | OXTABS); if (!raw) t.c_oflag |= OPOST | (f & 0x10 ? ONLCR : 0) | (f & 0x0c00 ? OXTABS : 0);
    return tcsetattr(fd, 1, &t);
}
int sigblock(m) int m; { return __sigblock(m); }
int sigsetmask(m) int m; { return __sigsetmask(m); }
int stat(p, b) char *p; void *b; { int r, f = open(p, 0, 0); if (f < 0) return -1; r = fstat(f, b); close(f); return r; }
