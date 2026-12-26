/* The part of a C library that touches the SunOS 4 kernel: ours.  Everything
   else in libc.a, libcurses.a and libtermcap.a is NetBSD 1.0's (1994). */
#include <sys/types.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <signal.h>
#include <termios.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>

/* ---- memory: SunOS 4 promises that a freed block keeps its contents until
   the next malloc(), and one place in cmove.c relies on that. */
extern char end[];
static char *brk_now;
static char *more(n) unsigned n;
{
    char *p = brk_now ? brk_now : (char *)(((unsigned)end + 7) & ~7);
    if (__break(p + n) == -1) return 0;
    brk_now = p + n;
    return p;
}
char *sbrk(n) int n; { char *p = more((n + 7) & ~7); return p ? p : (char *)-1; }
/* Blocks of 2^b bytes behind an 8-byte head; the list pointer is in the head,
   so free() touches nothing of the contents. */
struct head { struct head *next; int bucket; };
static struct head *bucket[31];
static char *pool; static unsigned left;
void *malloc(n) size_t n;
{
    int b = 4; unsigned all; struct head *h;
    while (((unsigned)1 << b) < n) b++;
    all = ((unsigned)1 << b) + 8;
    if ((h = bucket[b]) != 0) { bucket[b] = h->next; return h + 1; }
    if (all > 65536) { if (!(h = (struct head *)more(all))) return 0; }
    else {
        if (left < all) { if (!(pool = more(262144))) return 0; left = 262144; }
        h = (struct head *)pool; pool += all; left -= all;
    }
    h->bucket = b;
    return h + 1;
}
void free(p) void *p;
{
    struct head *h;
    if (!p) return;
    h = (struct head *)p - 1; h->next = bucket[h->bucket]; bucket[h->bucket] = h;
}
void *calloc(a, b) size_t a, b; { void *p = malloc(a * b); if (p) bzero(p, a * b); return p; }
void *realloc(p, n) void *p; size_t n;
{
    void *q; unsigned old;
    if (!p) return malloc(n);
    old = (unsigned)1 << ((struct head *)p)[-1].bucket;
    if (n <= old) return p;
    if ((q = malloc(n)) != 0) { bcopy(p, q, old); free(p); }
    return q;
}

/* ---- signals: sigvec() with the library's trampoline */
static void (*handler[32])();
extern void _sun_tramp() asm("_sun_tramp");
struct sunvec { void (*h)(); int mask, flags; };
void sun_dispatch() asm("_sun_dispatch");
void sun_dispatch(sig, code, scp) int sig, code; void *scp; { (*handler[sig])(sig, code, scp); }
int sigaction(sig, act, old) int sig; const struct sigaction *act; struct sigaction *old;
{
    struct sunvec v, o; void (*was)() = handler[sig];
    if (act) {
        v.h = act->sa_handler; v.mask = act->sa_mask;
        /* SunOS: bit 1 = interrupt system calls, the opposite of SA_RESTART */
        v.flags = act->sa_flags & SA_RESTART ? 0 : 2;
        if (v.h != SIG_DFL && v.h != SIG_IGN) { handler[sig] = v.h; v.h = _sun_tramp; }
    }
    if (__sigvec(sig, act ? &v : 0, &o) == -1) return -1;
    if (old) { old->sa_handler = o.h == _sun_tramp ? was : (void *)o.h; old->sa_mask = o.mask; old->sa_flags = o.flags & 2 ? 0 : SA_RESTART; }
    return 0;
}
int sigprocmask(how, set, old) int how; const sigset_t *set; sigset_t *old;
{
    int was = __sigblock(0);
    if (set) { if (how == SIG_BLOCK) __sigblock(*set); else __sigsetmask(how == SIG_SETMASK ? *set : was & ~*set); }
    if (old) *old = was;
    return 0;
}
int sigsuspend(m) const sigset_t *m; { return __sigpause(*m); }

/* ---- terminal: TCGETS and TCSETS of SunOS 4 */
struct sunterm { unsigned iflag, oflag, cflag, lflag; char line; unsigned char cc[17]; };
#define S_TCGETS _IOR('T', 8, struct sunterm)
#define S_TCSETS(n) ((unsigned)(0x80000000 | (sizeof(struct sunterm) << 16) | ('T' << 8) | (9 + (n))))
static const unsigned pair_i[] = { IGNBRK,1, BRKINT,2, IGNPAR,4, PARMRK,8, INPCK,16, ISTRIP,32, INLCR,64, IGNCR,128, ICRNL,256, IXON,1024, IXANY,2048, IXOFF,4096, IMAXBEL,8192, 0 };
static const unsigned pair_o[] = { OPOST,1, ONLCR,4, OXTABS,0x1800, 0 };
static const unsigned pair_c[] = { CSTOPB,64, CREAD,128, PARENB,256, PARODD,512, HUPCL,1024, CLOCAL,2048, 0 };
static const unsigned pair_l[] = { ISIG,1, ICANON,2, ECHO,8, ECHOE,16, ECHOK,32, ECHONL,64, NOFLSH,128, TOSTOP,256, ECHOCTL,512, ECHOPRT,1024, ECHOKE,2048, PENDIN,0x4000, 0 };
static const signed char ccpos[] = { VINTR,0, VQUIT,1, VERASE,2, VKILL,3, VEOF,4, VEOL,5, VEOL2,6, VSTART,8, VSTOP,9, VSUSP,10, VDSUSP,11, VREPRINT,12, VDISCARD,13, VWERASE,14, VLNEXT,15, -1 };
static const int speeds[] = { 0,50,75,110,134,150,200,300,600,1200,1800,2400,4800,9600,19200,38400 };
static unsigned map(v, t, back) unsigned v; const unsigned *t; int back;
{ unsigned r = 0; for (; *t; t += 2) if ((v & t[back]) == t[back]) r |= t[!back]; return r; }
int tcgetattr(fd, t) int fd; struct termios *t;
{
    struct sunterm s; const signed char *p; int i;
    if (ioctl(fd, S_TCGETS, &s) == -1) return -1;
    bzero(t, sizeof *t);
    t->c_iflag = map(s.iflag, pair_i, 1); t->c_oflag = map(s.oflag, pair_o, 1);
    t->c_cflag = map(s.cflag, pair_c, 1) | ((s.cflag >> 4 & 3) << 8); t->c_lflag = map(s.lflag, pair_l, 1);
    for (i = 0; i < NCCS; i++) t->c_cc[i] = _POSIX_VDISABLE;
    for (p = ccpos; *p >= 0; p += 2) t->c_cc[p[0]] = s.cc[p[1]] ? s.cc[p[1]] : _POSIX_VDISABLE;
    if (!(s.lflag & 2)) { t->c_cc[VMIN] = s.cc[4]; t->c_cc[VTIME] = s.cc[5]; } else { t->c_cc[VMIN] = 1; t->c_cc[VTIME] = 0; }
    t->c_ispeed = t->c_ospeed = speeds[s.cflag & 15];
    return 0;
}
int tcsetattr(fd, how, t) int fd, how; const struct termios *t;
{
    struct sunterm s; const signed char *p; int i;
    how &= 3;
    bzero(&s, sizeof s);
    s.iflag = map(t->c_iflag, pair_i, 0); s.oflag = map(t->c_oflag, pair_o, 0);
    s.cflag = map(t->c_cflag, pair_c, 0) | ((t->c_cflag & CSIZE) >> 8 << 4); s.lflag = map(t->c_lflag, pair_l, 0);
    for (i = 0; i < 16; i++) if (speeds[i] == t->c_ospeed) s.cflag |= i;
    for (p = ccpos; *p >= 0; p += 2) s.cc[p[1]] = t->c_cc[p[0]] == _POSIX_VDISABLE ? 0 : t->c_cc[p[0]];
    if (!(s.lflag & 2)) { s.cc[4] = t->c_cc[VMIN]; s.cc[5] = t->c_cc[VTIME]; }
    return ioctl(fd, S_TCSETS(how), &s);
}
int isatty(fd) int fd; { struct sunterm s; return ioctl(fd, S_TCGETS, &s) != -1; }

/* ---- time and sleep */
time_t time(p) time_t *p; { struct timeval t; if (gettimeofday(&t, 0) == -1) return -1; if (p) *p = t.tv_sec; return t.tv_sec; }
int usleep(us) unsigned us; { struct timeval t; t.tv_sec = us / 1000000; t.tv_usec = us % 1000000; return select(0, 0, 0, 0, &t); }
int sleep(s) unsigned s; { struct timeval t; t.tv_sec = s; t.tv_usec = 0; select(0, 0, 0, 0, &t); return 0; }

/* ---- processes */
int nice(n) int n; { int p = getpriority(0, 0); return setpriority(0, 0, p + n); }
int wait(st) int *st; { return wait4(-1, st, 0, 0); }
int system(c) const char *c;
{
    extern char **environ; int st, pid; char *av[4];
    if (!c) return 1;
    av[0] = "sh"; av[1] = "-c"; av[2] = (char *)c; av[3] = 0;
    if ((pid = fork()) == -1) return -1;
    if (!pid) { execve("/bin/sh", av, environ); _exit(127); }
    while (wait4(pid, &st, 0, 0) == -1) if (errno != EINTR) return -1;
    return st;
}

/* ---- names: /etc/hosts only.  There is no resolver in here, so the program
   cannot find a machine that the owner has not written down himself. */
struct hostent *gethostbyname(name) const char *name;
{
    static struct hostent h; static struct in_addr a; static char *list[2], *none[1], line[256], nm[256]; char *w; FILE *f;
    if (!(f = fopen("/etc/hosts", "r"))) return 0;
    while (fgets(line, sizeof line, f)) {
        if ((w = strchr(line, '#')) != 0) *w = 0;
        if (!(w = strtok(line, " \t\n"))) continue;
        a.s_addr = inet_addr(w);
        while ((w = strtok((char *)0, " \t\n")) != 0) if (!strcasecmp(w, name)) {
            fclose(f); strcpy(nm, name); list[0] = (char *)&a; h.h_name = nm; h.h_aliases = none;
            h.h_addrtype = AF_INET; h.h_length = 4; h.h_addr_list = list; return &h;
        }
    }
    fclose(f);
    return 0;
}

/* ---- what the borrowed library asks for and does not need here */
void *dbopen() { errno = ENOENT; return 0; }
void __main() { }
void abort() { sigset_t none = 0; fflush((FILE *)0); sigprocmask(SIG_SETMASK, &none, 0); signal(SIGABRT, SIG_DFL); kill(getpid(), SIGABRT); _exit(1); }
struct lconv *localeconv() { static char *dot = "."; return (struct lconv *)&dot; }   /* decimal_point is its first member */
struct sunstat { short dev; int ino; unsigned short mode; short nlink; unsigned short uid, gid; short rdev; int size, atime, s1, mtime, s2, ctime, s3, blksize, blocks, s4[2]; };
int fstat(fd, st) int fd; struct stat *st;
{
    struct sunstat s;
    if (__fstat(fd, &s) == -1) return -1;
    bzero(st, sizeof *st);
    st->st_dev = s.dev; st->st_ino = s.ino; st->st_mode = s.mode; st->st_nlink = s.nlink; st->st_size = s.size;
    st->st_blksize = s.blksize; st->st_blocks = s.blocks;
    return 0;
}
