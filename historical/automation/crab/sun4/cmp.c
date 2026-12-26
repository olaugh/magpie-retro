/* cmp A B: says whether two files are the same. For the emulated Sun, which has no other programs. Ours. */
#include <stdio.h>
main(ac, av) int ac; char **av;
{
    FILE *a = fopen(av[1], "r"), *b = fopen(av[2], "r"); long n = 0; int c;
    if (!a || !b) { printf("cannot open\n"); exit(1); }
    while ((c = getc(a)) == getc(b)) { if (c == EOF) { printf("%s %s: identical, %d bytes\n", av[1], av[2], n); exit(0); } n++; }
    printf("%s %s: differ at byte %d\n", av[1], av[2], n); exit(1);
}
