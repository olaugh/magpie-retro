typedef struct { int (*read)(unsigned a); void (*press)(int keys, int frames); long (*frames)(void); int big, align; void (*pic)(const char *file); void (*write)(unsigned a, int v);
  /* battery RAM of 32 KB, for robotcut.h: a copy of it; starting the machine anew with such a copy, its work RAM full of anything (null: the RESET button) */
  void (*battery)(unsigned char *to); void (*boot)(const unsigned char *with);
  int (*pixel)(int x, int y); int gb; } Robot;    /* keys as in app.h; 0 just waits. press releases them for as long after */
#ifdef __cplusplus
extern "C"
#endif
extern void (*robot_wrote)(unsigned at, int n, int next);      /* to be called after each write of n bytes; next: the second byte before it */
#ifdef __cplusplus
extern "C"
#endif
int robot_run(const Robot *r, const char *symfile, const char *lex, const char *lvs, int games, int seed, int quirks);
