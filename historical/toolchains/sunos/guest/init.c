/* init of the free test machine: a SunOS 4 program (static a.out, see ../libc)
   that the NetBSD/sparc kernel starts through its SunOS emulation.  It does what
   /etc/jobs says, one job a line, and halts the machine:
     rw                                 make / writable
     net ADDRESS                        give lo0 and le0 their addresses
     run DIR INPUT PROGRAM ARGS...      INPUT is a file, or - for the console */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
extern char **environ;
struct sunifreq { char name[16]; union { struct { short family; unsigned short port; unsigned addr; char pad[8]; } in; short flags; } u; };
static void up(name, addr) char *name, *addr;
{
    struct sunifreq r; int s = socket(AF_INET, SOCK_DGRAM, 0);
    bzero(&r, sizeof r); strcpy(r.name, name); r.u.in.family = AF_INET; r.u.in.addr = inet_addr(addr);
    if (ioctl(s, _IOW('i', 12, struct sunifreq), &r) == -1) perror(name);
    bzero(&r, sizeof r); strcpy(r.name, name); r.u.flags = 1;            /* IFF_UP */
    if (ioctl(s, _IOW('i', 16, struct sunifreq), &r) == -1) perror(name);
    close(s);
}
int main()
{
    static char line[512], *av[32]; FILE *f; int i, fd, st, pid; char *w;
    static char *env[] = { "HOME=/", "TERM=vt100", "TERMCAP=/etc/termcap", "PATH=/bin", 0 };
    environ = env;
    setsid();
    fd = open("/dev/console", O_RDWR, 0); if (fd > 0) dup2(fd, 0); dup2(0, 1); dup2(0, 2); if (fd > 2) close(fd);
    printf("\ninit: a SunOS 4 program is process %d\n", getpid());
    if (!(f = fopen("/etc/jobs", "r"))) perror("/etc/jobs");
    else while (fgets(line, sizeof line, f)) {
        for (i = 0, w = strtok(line, " \n"); w && i < 31; w = strtok((char *)0, " \n")) av[i++] = w;
        av[i] = 0;
        if (!i || av[0][0] == '#') continue;
        if (!strcmp(av[0], "rw")) {     /* SunOS mount(): remount (0x10), type by name (4); no device name: stay on the same one */
            static int args[64];
            if (__mount("4.2", "/", 0x14, args) == -1) perror("mount /");
            continue;
        }
        if (!strcmp(av[0], "net")) { up("lo0", "127.0.0.1"); up("le0", av[1]); continue; }
        printf("BEGIN %s\n", av[2]); fflush(stdout);
        if (!(pid = fork())) {
            if (chdir(av[1]) == -1) perror(av[1]);
            if (strcmp(av[2], "-")) { close(0); if (open(av[2], O_RDONLY, 0) != 0) perror(av[2]); }
            execve(av[3], av + 3, env); perror(av[3]); _exit(126);
        }
        while ((i = wait4(-1, &st, 0, 0)) != pid && i != -1) ;
        printf("END %s status %d signal %d\n", av[2], st >> 8 & 255, st & 127); fflush(stdout);
    }
    printf("init: finished\n"); fflush(stdout); sleep(1);
    sync(); reboot(8);                                                    /* RB_HALT */
    for (;;) sleep(10);
}
