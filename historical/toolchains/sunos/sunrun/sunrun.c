/* sunrun: runs a static SunOS 4 SPARC a.out program on this Mac.  Ours.
   A plain interpreter for the user-mode SPARC V7/V8 instructions, with the
   SunOS 4 system calls passed on to macOS.  Memory is big-endian, pointers and
   longs are 32 bits, as on the SPARCstation.  It is a checking tool, not a
   machine: the machine is QEMU's SPARCstation 5, see ../README.md.

   usage: sunrun PROGRAM ARGS...
   Connections go to 127.0.0.1 only.
     SUNRUN_TIME       value for time() at the start and always
     SUNRUN_TICK_USEC  replaces a select() wait of exactly 500000 us
     SUNRUN_PORT       port on localhost instead of the one asked for
     SUNRUN_HOSTS      file to be read as /etc/hosts
     SUNRUN_TRACE      print the system calls on stderr
     SUNRUN_COUNT      print the number of instructions at the end */
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

#define MEM  (64u << 20)                 /* text, data, heap: 64 MB, as in the emulated SS-5 */
#define STK  (4u << 20)
#define TOP  0xf8000000u                 /* stack top of a sun4 */
static uint8_t *mem, *stk;
static uint32_t win[256][16];            /* window frames: 8 locals + 8 ins each */
static uint32_t g[8], o[8], *l, *in;     /* l = win[w], in = win[w]+8 */
static int w;
static uint32_t pc, npc, y, cc;          /* cc: N8 Z4 V2 C1 */
static uint32_t f[32], fsr; static int fcc;
static uint32_t brk_; static uint64_t count; static int trace;
static char *cwdhosts;

static void die(const char *m, uint32_t a) { fprintf(stderr, "sunrun: %s %08x at pc %08x\n", m, a, pc); abort(); }
static inline uint8_t *at(uint32_t a, unsigned n)
{
    if (a < MEM - n && a >= 0x2000) return mem + a;
    if (a >= TOP - STK && a <= TOP - n) return stk + (a - (TOP - STK));
    die("segmentation fault", a); return 0;
}
static inline uint32_t r32(uint32_t a) { if (a & 3) die("bus error", a); uint32_t v; memcpy(&v, at(a, 4), 4); return __builtin_bswap32(v); }
static inline void w32(uint32_t a, uint32_t v) { if (a & 3) die("bus error", a); v = __builtin_bswap32(v); memcpy(at(a, 4), &v, 4); }
static inline uint32_t r16(uint32_t a) { if (a & 1) die("bus error", a); uint8_t *p = at(a, 2); return p[0] << 8 | p[1]; }
static inline void w16(uint32_t a, uint32_t v) { if (a & 1) die("bus error", a); uint8_t *p = at(a, 2); p[0] = v >> 8; p[1] = v; }
static inline uint32_t R(int n) { return n < 8 ? g[n] : n < 16 ? o[n - 8] : n < 24 ? l[n - 16] : in[n - 24]; }
static inline void W(int n, uint32_t v) { if (n >= 24) in[n - 24] = v; else if (n >= 16) l[n - 16] = v; else if (n >= 8) o[n - 8] = v; else if (n) g[n] = v; }
static double D(int n) { uint64_t v = (uint64_t)f[n & ~1] << 32 | f[n | 1]; double d; memcpy(&d, &v, 8); return d; }
static void WD(int n, double d) { uint64_t v; memcpy(&v, &d, 8); f[n & ~1] = v >> 32; f[n | 1] = (uint32_t)v; }
static float F(int n) { float x; memcpy(&x, &f[n], 4); return x; }
static void WF(int n, float x) { memcpy(&f[n], &x, 4); }
static char *str(uint32_t a) { return (char *)at(a, 1); }

/* The SPARC spills register windows to the stack; a program that looks at its
   own frames (varargs, setjmp) needs them there.  "ta 3" asks for that. */
static void flush(void)
{
    uint32_t sp = o[6];
    for (int i = w; i > 0; i--) { for (int k = 0; k < 16; k++) w32(sp + 4 * k, win[i][k]); sp = win[i][14]; if (!sp) break; }
}
static void save(uint32_t v, int rd)
{
    if (w >= 254) die("too many windows", w);
    w++; memcpy(win[w] + 8, o, 32); l = win[w]; in = l + 8;
    memset(o, 0, 32); W(rd, v);
}
static void restore_(uint32_t v, int rd)
{
    if (w < 1) die("window underflow", w);
    memcpy(o, in, 32); w--; l = win[w]; in = l + 8; W(rd, v);
}

/* ---- signals */
static volatile sig_atomic_t pend; static uint32_t sh[32], smask_[32], sfl[32], mask;
static void catch_(int s) { pend |= 1 << (s - 1); }
static void deliver(void)
{
    for (int s = 1; s < 32; s++) if ((pend & ~mask) >> (s - 1) & 1) {
        __sync_fetch_and_and(&pend, ~(1 << (s - 1)));
        uint32_t sp = (o[6] - 64 - 16 - 32) & ~7u;
        flush();
        w32(sp + 64, s); w32(sp + 68, 0); w32(sp + 72, sp + 80); w32(sp + 76, 0);
        w32(sp + 80, 0); w32(sp + 84, mask); w32(sp + 88, o[6]); w32(sp + 92, pc); w32(sp + 96, npc);
        w32(sp + 100, cc << 20); w32(sp + 104, g[1]); w32(sp + 108, o[0]);
        /* The kernel runs the handler on the new frame; the frame above stays
           the interrupted one, so its windows are kept as they are. */
        o[6] = sp; mask |= smask_[s] | 1u << (s - 1); pc = sh[s]; npc = pc + 4; return;
    }
}

/* ---- terminal: SunOS 4 struct termios, 36 bytes */
static const unsigned ti[] = { IGNBRK,1, BRKINT,2, IGNPAR,4, PARMRK,8, INPCK,16, ISTRIP,32, INLCR,64, IGNCR,128, ICRNL,256, IXON,1024, IXANY,2048, IXOFF,4096, IMAXBEL,8192, 0 };
static const unsigned to[] = { OPOST,1, ONLCR,4, OXTABS,0x1800, 0 };
static const unsigned tc[] = { CSTOPB,64, CREAD,128, PARENB,256, PARODD,512, HUPCL,1024, CLOCAL,2048, 0 };
static const unsigned tl[] = { ISIG,1, ICANON,2, ECHO,8, ECHOE,16, ECHOK,32, ECHONL,64, NOFLSH,128, TOSTOP,256, ECHOCTL,512, ECHOPRT,1024, ECHOKE,2048, PENDIN,0x4000, 0 };
static const signed char pos[] = { VINTR,0, VQUIT,1, VERASE,2, VKILL,3, VEOF,4, VEOL,5, VEOL2,6, VSTART,8, VSTOP,9, VSUSP,10, VDSUSP,11, VREPRINT,12, VDISCARD,13, VWERASE,14, VLNEXT,15, -1 };
static unsigned map(unsigned long v, const unsigned *t, int back) { unsigned r = 0; for (; *t; t += 2) if ((v & t[back]) == t[back]) r |= t[!back]; return r; }
static int doioctl(int fd, uint32_t rq, uint32_t a)
{
    struct termios t; struct winsize z; int i; const signed char *p;
    switch (rq) {
    case 0x40087468: if (ioctl(fd, TIOCGWINSZ, &z)) return -1; w16(a, z.ws_row); w16(a + 2, z.ws_col); w16(a + 4, 0); w16(a + 6, 0); return 0;
    case 0x40245408:
        if (tcgetattr(fd, &t)) return -1;
        w32(a, map(t.c_iflag, ti, 0)); w32(a + 4, map(t.c_oflag, to, 0)); w32(a + 8, map(t.c_cflag, tc, 0) | ((t.c_cflag & CSIZE) >> 8 << 4) | 13); w32(a + 12, map(t.c_lflag, tl, 0));
        memset(at(a + 16, 20), 0, 20); for (p = pos; *p >= 0; p += 2) at(a + 17 + p[1], 1)[0] = t.c_cc[p[0]] == _POSIX_VDISABLE ? 0 : t.c_cc[p[0]];
        if (!(t.c_lflag & ICANON)) { at(a + 21, 1)[0] = t.c_cc[VMIN]; at(a + 22, 1)[0] = t.c_cc[VTIME]; }
        return 0;
    case 0x80245409: case 0x8024540a: case 0x8024540b:
        if (tcgetattr(fd, &t)) return -1;
        t.c_iflag = map(r32(a), ti, 1); t.c_oflag = map(r32(a + 4), to, 1); i = r32(a + 8); t.c_cflag = map(i, tc, 1) | ((i >> 4 & 3) << 8); t.c_lflag = map(r32(a + 12), tl, 1);
        for (p = pos; *p >= 0; p += 2) { int c = at(a + 17 + p[1], 1)[0]; t.c_cc[p[0]] = c ? c : _POSIX_VDISABLE; }
        if (!(t.c_lflag & ICANON)) { t.c_cc[VMIN] = at(a + 21, 1)[0]; t.c_cc[VTIME] = at(a + 22, 1)[0]; }
        return tcsetattr(fd, rq - 0x80245409, &t);
    }
    if (trace) fprintf(stderr, "ioctl %08x unknown\n", rq);
    errno = ENOTTY; return -1;
}
static void setsig(int s)
{
    struct sigaction a; memset(&a, 0, sizeof a);
    a.sa_handler = sh[s] == 0 ? SIG_DFL : sh[s] == 1 ? SIG_IGN : catch_; if (!(sfl[s] & 2)) a.sa_flags = SA_RESTART;
    sigaction(s, &a, 0);
}
static char **vec(uint32_t a) { int n = 0; while (r32(a + 4 * n)) n++; char **v = calloc(n + 3, sizeof *v); for (int i = 0; i < n; i++) v[i + 2] = str(r32(a + 4 * i)); return v; }
static char *self;
static void syscall_(void)
{
    uint32_t n = g[1], a = o[0], b = o[1], c = o[2], d = o[3], e_ = o[4]; long r = -1; int two = 0; char *s;
    errno = 0;
    if (trace) fprintf(stderr, "syscall %u (%x, %x, %x, %x)", n, a, b, c, d);
    switch (n) {
    case 1: if (getenv("SUNRUN_COUNT")) fprintf(stderr, "sunrun: %llu instructions\n", count); _exit(a & 255);
    case 2: { int p[2]; (void)p; pid_t k = fork(); r = k; if (k == 0) { r = getppid(); o[1] = 1; } else o[1] = 0; two = 1; break; }
    case 3: r = read(a, at(b, c ? c : 1), c); break;
    case 4: r = write(a, at(b, c ? c : 1), c); break;
    case 5: s = str(a); if (!strcmp(s, "/etc/hosts") && cwdhosts) s = cwdhosts;
        r = open(s, (b & 3) | (b & 8 ? O_APPEND : 0) | (b & 0x200 ? O_CREAT : 0) | (b & 0x400 ? O_TRUNC : 0) | (b & 0x800 ? O_EXCL : 0), c); break;
    case 6: r = close(a); break;
    case 7: { int st; r = wait4((int)a, &st, c, 0); if (r > 0 && b) w32(b, st); break; }
    case 9: r = link(str(a), str(b)); break;
    case 10: r = unlink(str(a)); break;
    case 12: r = chdir(str(a)); break;
    case 15: r = chmod(str(a), b); break;
    case 17: if (a < MEM - 65536) { if (a > brk_) memset(mem + brk_, 0, a - brk_); brk_ = a; r = 0; } else errno = ENOMEM; break;
    case 19: r = lseek(a, (int)b, c); break;
    case 20: r = getpid(); break;
    case 24: r = getuid(); break;
    case 33: r = access(str(a), b); break;
    case 37: r = kill((int)a, b); break;
    case 41: r = dup(a); break;
    case 47: r = getgid(); break;
    case 54: r = doioctl(a, b, c); break;
    case 59: { /* execve: another SunOS program through sunrun, else the Mac's own (/bin/sh) */
        char *pth = str(a); int fd = open(pth, O_RDONLY); uint8_t h[4] = {0}; if (fd < 0) break; read(fd, h, 4); close(fd);
        char **v = vec(b); extern char **environ; 
        if (h[1] == 3 && h[2] == 1 && (h[3] == 7 || h[3] == 8 || h[3] == 0x0b)) { v[1] = pth; v[0] = self; if (v[2]) memmove(v + 2, v + 3, 8 * 1); char **q = vec(b); q[0] = self; q[1] = pth; int i = 2; for (; q[i + 1] && q[2]; i++) q[i] = q[i + 1]; q[i] = 0; execve(self, q, environ); }
        else execve(pth, v + 2, environ);
        break; }
    case 62: { struct stat st; r = fstat(a, &st); if (!r) { memset(at(b, 64), 0, 64); w16(b, st.st_dev); w32(b + 4, (uint32_t)st.st_ino); w16(b + 8, st.st_mode); w16(b + 10, st.st_nlink); w32(b + 20, (uint32_t)st.st_size); w32(b + 24, (uint32_t)st.st_atime); w32(b + 32, (uint32_t)st.st_mtime); w32(b + 40, (uint32_t)st.st_ctime); w32(b + 48, 8192); w32(b + 52, (uint32_t)st.st_blocks); } break; }
    case 64: r = 4096; break;
    case 81: r = getpgrp(); break;
    case 89: r = 64; break;
    case 90: r = dup2(a, b); break;
    case 92: r = fcntl(a, b == 3 || b == 4 || b == 1 || b == 2 ? (int)b : -1, c); break;
    case 93: { fd_set s3[3]; uint32_t p[3] = { b, c, d }; struct timeval t, *tp = 0; int k, i, m = a > 256 ? 256 : a;
        for (k = 0; k < 3; k++) { FD_ZERO(&s3[k]); if (p[k]) for (i = 0; i < m; i++) if (r32(p[k] + i / 32 * 4) >> (i & 31) & 1) FD_SET(i, &s3[k]); }
        if (e_) { t.tv_sec = r32(e_); t.tv_usec = r32(e_ + 4); tp = &t; const char *x = getenv("SUNRUN_TICK_USEC"); if (x && !a && !t.tv_sec && t.tv_usec == 500000) t.tv_usec = atoi(x); }
        r = select(m, p[0] ? &s3[0] : 0, p[1] ? &s3[1] : 0, p[2] ? &s3[2] : 0, tp);
        if (r >= 0) for (k = 0; k < 3; k++) if (p[k]) for (i = 0; i < m; i += 32) { uint32_t v = 0; for (int j = 0; j < 32; j++) if (FD_ISSET(i + j, &s3[k])) v |= 1u << j; w32(p[k] + i / 8, v); }
        break; }
    case 95: r = fsync(a); break;
    case 96: r = setpriority(a, b, (int)c); break;
    case 97: if (a == 2) r = socket(AF_INET, b, 0); else errno = EAFNOSUPPORT; break;
    case 98: { struct sockaddr_in q; memset(&q, 0, sizeof q); const char *x = getenv("SUNRUN_PORT"); q.sin_len = sizeof q; q.sin_family = AF_INET; q.sin_port = htons(x ? atoi(x) : r16(b + 2)); q.sin_addr.s_addr = htonl(INADDR_LOOPBACK); r = connect(a, (struct sockaddr *)&q, sizeof q); break; }
    case 100: r = getpriority(a, b); if (r == -1 && !errno) { r = 0; } break;
    case 108: { int s1 = a; if (s1 < 1 || s1 > 31) { errno = EINVAL; break; } if (c) { w32(c, sh[s1]); w32(c + 4, smask_[s1]); w32(c + 8, sfl[s1]); }
        if (b) { sh[s1] = r32(b); smask_[s1] = r32(b + 4); sfl[s1] = r32(b + 8); setsig(s1); } r = 0; break; }
    case 109: r = mask; mask |= a; break;
    case 110: r = mask; mask = a; break;
    case 111: { uint32_t m = mask; mask = a; while (!(pend & ~mask)) usleep(10000); (void)m; errno = EINTR; break; }
    case 116: { struct timeval t; if (getenv("SUNRUN_CLOCK")) { t.tv_sec = count / 1000000; t.tv_usec = count % 1000000; } else gettimeofday(&t, 0); const char *x = getenv("SUNRUN_TIME"); if (x) { t.tv_sec = atol(x); t.tv_usec = 0; } if (a) { w32(a, (uint32_t)t.tv_sec); w32(a + 4, t.tv_usec); } r = 0; break; }
    case 139: { uint32_t z = a; mask = r32(z + 4); uint32_t sp = r32(z + 8); pc = r32(z + 12); npc = r32(z + 16); cc = r32(z + 20) >> 20 & 15; g[1] = r32(z + 24); uint32_t o0 = r32(z + 28); o[6] = sp; o[0] = o0; if (trace) fprintf(stderr, " sigreturn\n"); return; }
    default: fprintf(stderr, "sunrun: system call %u is not there\n", n); errno = ENOSYS;
    }
    if (r == -1 && errno) { cc |= 1; o[0] = errno < 70 ? errno : 22; } else { cc &= ~1u; o[0] = (uint32_t)r; if (!two) o[1] = 0; }
    if (trace) fprintf(stderr, " = %ld%s%s\n", r, r == -1 ? " " : "", r == -1 ? strerror(errno) : "");
}

static int cond(int c)
{
    int N = cc >> 3, Z = cc >> 2 & 1, V = cc >> 1 & 1, C = cc & 1, t;
    switch (c & 7) { case 0: t = 0; break; case 1: t = Z; break; case 2: t = Z | (N ^ V); break; case 3: t = N ^ V; break; case 4: t = C | Z; break; case 5: t = C; break; case 6: t = N; break; default: t = V; }
    return c & 8 ? !t : t;
}
static int fcond(int c)      /* fcc: 0 = equal, 1 = less, 2 = greater, 3 = unordered */
{
    static const uint8_t m[8] = { 0, 14, 6, 10, 2, 12, 4, 8 }; int t = m[c & 7] >> fcc & 1;
    return c & 8 ? !t : t;
}
static uint32_t add(uint32_t a, uint32_t b, uint32_t c, int s) { uint32_t r = a + b + c; if (s) cc = (r >> 31) << 3 | (!r) << 2 | (((a ^ ~b) & (a ^ r)) >> 31) << 1 | (((uint64_t)a + b + c) >> 32 & 1); return r; }
static uint32_t sub(uint32_t a, uint32_t b, uint32_t c, int s) { uint32_t r = a - b - c; if (s) cc = (r >> 31) << 3 | (!r) << 2 | (((a ^ b) & (a ^ r)) >> 31) << 1 | ((uint64_t)a < (uint64_t)b + c); return r; }
static uint32_t logic(uint32_t r, int s) { if (s) cc = (r >> 31) << 3 | (!r) << 2; return r; }

static void run(void)
{
    for (;;) {
        if (pend & ~mask) deliver();
        uint32_t i = r32(pc), next = npc, after = npc + 4; int rd = i >> 25 & 31, op3 = i >> 19 & 63; count++;
        switch (i >> 30) {
        case 0: {
            int k = i >> 22 & 7;
            if (k == 4) W(rd, i << 10);
            else if (k == 2 || k == 6) {
                int c = rd & 15, t = k == 2 ? cond(c) : fcond(c), an = rd >> 4;
                if (t) { after = pc + ((int32_t)(i << 10) >> 8); if (an && c == 8) { next = after; after += 4; } }
                else if (an) { next = npc + 4; after = npc + 8; }
            } else die("unknown instruction", i);
            break; }
        case 1: o[7] = pc; after = pc + (i << 2); break;
        case 2: {
            uint32_t a = R(i >> 14 & 31), b = i & 0x2000 ? (uint32_t)((int32_t)(i << 19) >> 19) : R(i & 31), v = 0; int s = op3 >> 4 & 1; uint64_t q;
            if (op3 < 32) {
                switch (op3 & 15) {
                case 0: v = add(a, b, 0, s); break; case 1: v = logic(a & b, s); break; case 2: v = logic(a | b, s); break; case 3: v = logic(a ^ b, s); break;
                case 4: v = sub(a, b, 0, s); break; case 5: v = logic(a & ~b, s); break; case 6: v = logic(a | ~b, s); break; case 7: v = logic(a ^ ~b, s); break;
                case 8: v = add(a, b, cc & 1, s); break; case 12: v = sub(a, b, cc & 1, s); break;
                case 10: q = (uint64_t)a * b; y = q >> 32; v = logic((uint32_t)q, s); break;
                case 11: q = (int64_t)(int32_t)a * (int32_t)b; y = q >> 32; v = logic((uint32_t)q, s); break;
                default: die("unknown instruction", i);
                }
                W(rd, v); break;
            }
            switch (op3) {
            case 0x24: { uint32_t x = (a >> 1) | ((cc >> 3 ^ cc >> 1) & 1) << 31, m = y & 1 ? b : 0; y = y >> 1 | (a & 1) << 31; W(rd, add(x, m, 0, 1)); break; }
            case 0x25: W(rd, a << (b & 31)); break;
            case 0x26: W(rd, a >> (b & 31)); break;
            case 0x27: W(rd, (int32_t)a >> (b & 31)); break;
            case 0x28: W(rd, y); break;
            case 0x30: y = a ^ b; break;
            case 0x3c: save(a + b, rd); break;
            case 0x3d: restore_(a + b, rd); break;
            case 0x38: W(rd, pc); after = a + b; if (after & 3) die("bad jump", after); break;
            case 0x3b: break;
            case 0x3a: if (cond(rd & 15)) { int t = (a + b) & 127; pc = next; npc = after; if (t == 0) syscall_(); else if (t == 3) flush(); else die("trap", t); continue; } break;
            case 0x34: {
                int x = i >> 14 & 31, z = i & 31;
                switch (i >> 5 & 511) {
                case 1: f[rd] = f[z]; break; case 5: f[rd] = f[z] ^ 0x80000000u; break; case 9: f[rd] = f[z] & 0x7fffffff; break;
                case 0x29: WF(rd, sqrtf(F(z))); break; case 0x2a: WD(rd, sqrt(D(z))); break;
                case 0x41: WF(rd, F(x) + F(z)); break; case 0x42: WD(rd, D(x) + D(z)); break;
                case 0x45: WF(rd, F(x) - F(z)); break; case 0x46: WD(rd, D(x) - D(z)); break;
                case 0x49: WF(rd, F(x) * F(z)); break; case 0x4a: WD(rd, D(x) * D(z)); break;
                case 0x4d: WF(rd, F(x) / F(z)); break; case 0x4e: WD(rd, D(x) / D(z)); break;
                case 0x69: WD(rd, (double)F(x) * F(z)); break;
                case 0xc4: WF(rd, (float)(int32_t)f[z]); break; case 0xc8: WD(rd, (int32_t)f[z]); break;
                case 0xc6: WF(rd, (float)D(z)); break; case 0xc9: WD(rd, F(z)); break;
                case 0xd1: f[rd] = (uint32_t)(int32_t)F(z); break; case 0xd2: f[rd] = (uint32_t)(int32_t)D(z); break;
                default: die("unknown FPU instruction", i);
                } break; }
            case 0x35: { int x = i >> 14 & 31, z = i & 31, k = i >> 5 & 511; double p, q2; if (k == 0x51 || k == 0x55) { p = F(x); q2 = F(z); } else if (k == 0x52 || k == 0x56) { p = D(x); q2 = D(z); } else { die("unknown FPU compare", i); break; } fcc = p == q2 ? 0 : p < q2 ? 1 : p > q2 ? 2 : 3; break; }
            default: die("unknown instruction", i);
            } break; }
        default: {
            uint32_t a = R(i >> 14 & 31) + (i & 0x2000 ? (uint32_t)((int32_t)(i << 19) >> 19) : R(i & 31)), v;
            switch (op3) {
            case 0: W(rd, r32(a)); break; case 1: W(rd, at(a, 1)[0]); break; case 2: W(rd, r16(a)); break;
            case 3: if (a & 7) die("bus error", a); v = r32(a); { uint32_t v2 = r32(a + 4); W(rd & ~1, v); W(rd | 1, v2); } break;
            case 4: w32(a, R(rd)); break; case 5: at(a, 1)[0] = R(rd); break; case 6: w16(a, R(rd)); break;
            case 7: if (a & 7) die("bus error", a); w32(a, R(rd & ~1)); w32(a + 4, R(rd | 1)); break;
            case 9: W(rd, (int32_t)(int8_t)at(a, 1)[0]); break; case 10: W(rd, (int32_t)(int16_t)r16(a)); break;
            case 13: v = at(a, 1)[0]; at(a, 1)[0] = 255; W(rd, v); break;
            case 15: v = r32(a); w32(a, R(rd)); W(rd, v); break;
            case 0x20: f[rd] = r32(a); break; case 0x21: fsr = r32(a); fcc = fsr >> 10 & 3; break;
            case 0x23: if (a & 7) die("bus error", a); f[rd & ~1] = r32(a); f[rd | 1] = r32(a + 4); break;
            case 0x24: w32(a, f[rd]); break; case 0x25: w32(a, (fsr & ~0xc00u) | fcc << 10); break;
            case 0x27: if (a & 7) die("bus error", a); w32(a, f[rd & ~1]); w32(a + 4, f[rd | 1]); break;
            default: die("unknown instruction", i);
            } }
        }
        pc = next; npc = after;
    }
}

int main(int argc, char **argv, char **envp)
{
    static char me[4096]; uint8_t h[32]; uint32_t v[8]; int fd, i, n, ne;
    if (argc < 2) { fprintf(stderr, "usage: sunrun PROGRAM ARGS...\n"); return 2; }
    realpath(argv[0], me); self = strchr(argv[0], '/') ? me : argv[0];
    trace = getenv("SUNRUN_TRACE") != 0; cwdhosts = getenv("SUNRUN_HOSTS");
    if ((fd = open(argv[1], O_RDONLY)) < 0 || read(fd, h, 32) != 32) { perror(argv[1]); return 2; }
    for (i = 0; i < 8; i++) v[i] = h[4 * i] << 24 | h[4 * i + 1] << 16 | h[4 * i + 2] << 8 | h[4 * i + 3];
    int mg = v[0] & 0xffff;
    if (h[1] != 3 || (mg != 0x10b && mg != 0x108 && mg != 0x107) || h[0] & 0x80) { fprintf(stderr, "sunrun: not a static SunOS 4 SPARC program\n"); return 2; }
    mem = calloc(1, MEM); stk = calloc(1, STK);
    uint32_t text = v[1], data = v[2], bss = v[3], daddr = mg == 0x107 ? 0x2000 + text : (0x2000 + text + 0x1fff) & ~0x1fffu;
    lseek(fd, mg == 0x10b ? 0 : 32, 0); read(fd, mem + 0x2000, text); read(fd, mem + daddr, data); close(fd);
    brk_ = (daddr + data + bss + 0xfff) & ~0xfffu;
    /* argc, argv, envp, strings */
    for (ne = 0; envp[ne]; ne++) ; n = argc - 1;
    uint32_t s = TOP - 16, *p = calloc(n + ne, 4);
    for (i = 0; i < n + ne; i++) { char *t = i < n ? argv[i + 1] : envp[i - n]; uint32_t len = strlen(t) + 1; s -= len; memcpy(at(s, len), t, len); p[i] = s; }
    uint32_t sp = (s - 4 * (n + ne + 3) - 64 - 8) & ~7u;
    w32(sp + 64, n); for (i = 0; i < n; i++) w32(sp + 68 + 4 * i, p[i]); w32(sp + 68 + 4 * n, 0);
    for (i = 0; i < ne; i++) w32(sp + 72 + 4 * (n + i), p[n + i]); w32(sp + 72 + 4 * (n + ne), 0);
    l = win[0]; in = l + 8; o[6] = sp; pc = v[5]; npc = pc + 4; run();
}
