/* SunOS 4 <a.out.h>, as far as Crab's compdict.c uses it. Ours: only the published layout and numbers of the format. */
struct exec {
    unsigned a_dynamic:1, a_toolversion:7, a_machtype:8, a_magic:16;
    unsigned a_text, a_data, a_bss, a_syms, a_entry, a_trsize, a_drsize;
};
#define TV_SUN4 1
#define M_SPARC 3
#define OMAGIC 0407
struct nlist { union { char *n_name; long n_strx; } n_un; unsigned char n_type; char n_other; short n_desc; unsigned long n_value; };
#define N_EXT 1
#define N_TEXT 4
#define N_DATA 6
