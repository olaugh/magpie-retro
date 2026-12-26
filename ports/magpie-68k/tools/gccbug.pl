#!/usr/bin/perl
# gccbug.pl X.elf: stops the build if GCC wrote one of two things that a 68000 cannot do as meant. Both come from -flate-combine-instructions, which is why it is off:
#  1. "move.w (a0)+,(a0,d0)" (also -(a0)) meaning the a0 before the step: the store lands one element off, silently. GCC PR 123853, GCC 15 and later
#  2. a word or long read at an odd fixed address, for a byte that lies at its end ("and.l b-3,d0"): address error on a 68000. GCC PR 125728, GCC 16
# Only reads into a register count: tables among the code look like odd instructions too. If a line it names lies in a table, move the table to .rodata.
# A bad X.elf is deleted, so that make does not take it for finished.
use strict; my $f = shift or die "gccbug.pl X.elf\n"; my $bad = 0;
open my $d, '-|', 'm68k-elf-objdump', '-d', $f or die "gccbug.pl: no m68k-elf-objdump\n"; my $lines = 0;
while (<$d>) {
  $lines++ if /^\s+[0-9a-f]+:\t/;
  if (/\t\w+\s+%a(\d)@[+-],%a(\d)@(?![+-])/ and $1 == $2) { print "GCC bug, PR 123853: $_"; $bad = 1 }
  if (/\t(?!lea|pea)\w+[wl] ([0-9a-f]+)(?: <[^>]*>)?,%[ad]\d\s*$/ and hex($1) & 1) { print "GCC bug, PR 125728, odd address: $_"; $bad = 1 }
}
close $d or die "gccbug.pl: cannot read $f\n"; die "gccbug.pl: no code in $f\n" unless $lines;
if ($bad) { unlink $f; print "$f deleted: see gccbug.pl\n" } exit $bad;
