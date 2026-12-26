#!/bin/sh
# System-call stubs with SunOS 4 numbers (from NetBSD's sys/compat/sunos/syscalls.master, 1994).
for x in _exit:1 read:3 write:4 open:5 close:6 wait4:7 link:9 unlink:10 chdir:12 chmod:15 lseek:19 getpid:20 \
  getuid:24 access:33 kill:37 dup:41 getgid:47 ioctl:54 execve:59 getpagesize:64 getdtablesize:89 __fstat:62 __break:17 getpgrp:81 \
  setitimer:83 dup2:90 fcntl:92 select:93 fsync:95 setpriority:96 socket:97 connect:98 getpriority:100 \
  bind:104 sync:36 setsid:175 reboot:55 writev:121 readv:120 __mount:167 listen:106 __sigvec:108 __sigblock:109 __sigsetmask:110 __sigpause:111 gettimeofday:116; do
  n=${x%:*}; c=${x#*:}
  printf '\t.text\n\t.global _%s\n_%s:\n\tmov %s, %%g1\n\tta 0\n\tbcs 1f\n\tnop\n\tretl\n\tnop\n1:\n\tsethi %%hi(cerror), %%g1\n\tjmp %%g1 + %%lo(cerror)\n\tnop\n' $n $n $c
done
# fork: %o1 is 0 in the parent, 1 in the child
printf '\t.text\n\t.global _fork\n_fork:\n\tmov 2, %%g1\n\tta 0\n\tbcs 1f\n\tnop\n\tdec %%o1\n\tretl\n\tand %%o0, %%o1, %%o0\n1:\n\tsethi %%hi(cerror), %%g1\n\tjmp %%g1 + %%lo(cerror)\n\tnop\n'
