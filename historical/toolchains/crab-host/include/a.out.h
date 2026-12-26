/* Layout of the 4.3BSD VAX a.out header and nlist (numbers from the 4.3BSD manual a.out(5)),
   with 32-bit fields, so that the host compdict writes the same dict.o as the VAX one. */
struct exec { unsigned a_magic,a_text,a_data,a_bss,a_syms,a_entry,a_trsize,a_drsize; };
#define OMAGIC 0407
struct nlist { union { int n_strx; } n_un; unsigned char n_type; char n_other; short n_desc; unsigned n_value; };
#define N_EXT 1
#define N_TEXT 4
#define N_DATA 6
