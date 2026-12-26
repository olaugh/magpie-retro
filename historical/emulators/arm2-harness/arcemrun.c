/* arcemrun: arm2run with ArcEm's processor instead of its own. The memory, the options and the OS calls are
 * those of arm2run.c, which is included; only the instructions are carried out by other people's code.
 *
 * usage: arcemrun [-k KB] [-d directory] image       (-t is accepted, but its times mean nothing here) */
#define main arm2run_main
#include "arm2run.c"
#undef main

extern void run_arcem(u32 *mem, u32 base, u32 size);

void host_stop(const char *why, u32 v, const u32 *regs)
{
  memcpy(r, regs, sizeof r);
  r[15] = (r[15] - 8) & PCMASK;
  die(why, v);
}

void host_swi(u32 n, u32 *regs, u32 *flags)
{
  memcpy(r, regs, sizeof r);
  psr = *flags;
  do_swi(n);
  memcpy(regs, r, 15 * sizeof r[0]);
  *flags = psr;
}

int main(int argc, char **argv)
{
  int c;
  u32 kb = 3500;
  const char *dir = NULL;
  FILE *f;
  while ((c = getopt(argc, argv, "k:t:d:")) != -1) {
    if (c == 'k') kb = atoi(optarg) & ~3; else if (c == 'd') dir = optarg; else if (c != 't') return 2;
  }
  if (optind >= argc || !(f = fopen(argv[optind], "rb"))) { fprintf(stderr, "usage: arcemrun [-k KB] [-d dir] image\n"); return 2; }
  limit = BASE + kb * 1024;
  if (posix_memalign((void **) &ram, 4096, kb * 1024)) return 2;
  memset(ram, 0xa5, kb * 1024);
  if (fread(ram, 1, kb * 1024, f) < 128) return 2;
  fclose(f);
  if (dir && chdir(dir) != 0) { perror(dir); return 2; }
  run_arcem((u32 *) ram, BASE, kb * 1024);
  return 0;
}
