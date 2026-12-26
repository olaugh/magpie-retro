/* /bin/sh of the free test machine, as far as botdaem needs it: `cat A >> B'.  Ours, not a shell. */
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
int main(argc, argv) int argc; char **argv;
{
    char a[200], b[200], buf[4096]; int f, g, n;
    if (argc != 3 || strcmp(argv[1], "-c") || sscanf(argv[2], "cat %199s >> %199s", a, b) != 2) { fprintf(stderr, "sh: only `cat A >> B' is known here\n"); return 1; }
    if ((f = open(a, O_RDONLY, 0)) < 0 || (g = open(b, O_WRONLY | O_CREAT | O_APPEND, 0644)) < 0) { perror("cat"); return 1; }
    while ((n = read(f, buf, sizeof buf)) > 0) write(g, buf, n);
    return 0;
}
