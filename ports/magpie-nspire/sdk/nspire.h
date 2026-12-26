/* The TI-Nspire CX II as our programs see it, without Ndless's libraries. NOTES.md says where each fact comes from. */
#ifndef NSPIRE_H
#define NSPIRE_H
#define LCD_W 320
#define LCD_H 240
#define RGB(r, g, b) ((unsigned short)(((r) & 0xF8) << 8 | ((g) & 0xFC) << 3 | (b) >> 3))

int ns_start(char **argv);      /* first of all: screen to RGB565, clock on, the program's folder noted. 0 if this Ndless cannot run us */
void ns_stop(void);             /* before leaving main or calling exit: gives all back */
void exit(int code) __attribute__((noreturn));      /* never 0xDEAD: Ndless reads it as "could not load" */

void ns_blit(const unsigned short *px);     /* 320x240, rows from the top, pixels from the left. Word aligned */

#define NS_HZ 32768
unsigned long ns_ticks(void);               /* counts up at NS_HZ from ns_start, wraps after 36 hours */
void ns_sleep(unsigned long ticks);         /* the CPU halted for that long */
void ns_until(unsigned long tick);          /* the same, until ns_ticks() is there; returns at once if it is past */

/* Keys: row register and column bit, as wired on the CX and CX II */
#define NK(row, bit) ((row) << 16 | (bit))
#define NK_RET NK(0x10, 0x001)
#define NK_ENTER NK(0x10, 0x002)
#define NK_SPACE NK(0x10, 0x010)
#define NK_NEG NK(0x10, 0x008)
#define NK_HOME NK(0x10, 0x200)
#define NK_MENU NK(0x1C, 0x020)
#define NK_ESC NK(0x1C, 0x080)
#define NK_TAB NK(0x1C, 0x200)
#define NK_DOC NK(0x1C, 0x008)
#define NK_CTRL NK(0x1E, 0x200)
#define NK_SHIFT NK(0x1E, 0x100)
#define NK_DEL NK(0x1A, 0x200)
#define NK_VAR NK(0x1A, 0x002)
#define NK_CAT NK(0x1A, 0x080)
#define NK_PAD NK(0x1A, 0x400)              /* the scratchpad key */
#define NK_PLUS NK(0x1C, 0x004)
#define NK_MINUS NK(0x1A, 0x004)
#define NK_TIMES NK(0x18, 0x100)
#define NK_DIVIDE NK(0x16, 0x100)
#define NK_PERIOD NK(0x1A, 0x010)
#define NK_COMMA NK(0x1E, 0x400)
#define NK_QUES NK(0x10, 0x100)
int ns_key(int k);              /* is it down now */
int ns_letter(void);            /* the letter key down now, 1 to 26, or 0 */
int ns_digit(void);             /* the digit key down now, 0 to 9, or -1 */
int ns_any(void);               /* any key, the ON key or a click of the pad */
int ns_on(void);                /* the ON key, which is not in the matrix */
typedef struct { unsigned char touch, click; unsigned short x, y, w, h; } NsPad;    /* y grows upwards; w and h: the largest x and y */
int ns_pad(NsPad *p);           /* reads the touchpad over its slow bus: once a frame is enough. 0 if it did not answer */
enum { NP_NONE, NP_UP, NP_UPRIGHT, NP_RIGHT, NP_DOWNRIGHT, NP_DOWN, NP_DOWNLEFT, NP_LEFT, NP_UPLEFT, NP_MIDDLE };
int ns_zone(const NsPad *p);    /* the third of the pad the finger is in: the arrows are clicks there */

/* Files by name, in the folder the program was started from. Names must end in .tns, or the calculator and TI's software do not show them. */
long ns_load(const char *name, void *to, long max);     /* bytes read, or -1 */
int ns_save(const char *name, const void *from, long n);/* 1 if all was written and closed */
void *ns_alloc(unsigned long n);                        /* 32-byte aligned, zeroed; 0 if there is none. ns_stop frees all */

void *os_fopen(const char *path, const char *mode); unsigned long os_fread(void *, unsigned long size, unsigned long n, void *f);
unsigned long os_fwrite(const void *, unsigned long size, unsigned long n, void *f); int os_fclose(void *f);
void *os_malloc(unsigned long); void os_free(void *); int os_unlink(const char *); int os_puts(const char *);
int os_touch_read(int first, int last, void *to); int os_touch_write(int first, int last, const void *from); void cpu_wait(void); const char *os_documents(void);
unsigned nl_rev(void); unsigned nl_hwsubtype(void); void (*nl_lcd_blit(int type))(const void *); int nl_lcd_init(int type);
void *memcpy(void *, const void *, unsigned long); void *memmove(void *, const void *, unsigned long); void *memset(void *, int, unsigned long);
#endif
