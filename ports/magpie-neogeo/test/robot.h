/* the robot (robot.c) and the machine it plays on (tools/ng.c) */
typedef struct { int (*read)(unsigned a); void (*press)(int keys, int frames); long (*frames)(void); void (*pic)(const char *file); int (*idle)(void);
  void (*off)(void);            /* the power goes and comes back */
  void (*cut)(int bytes);       /* the next save to the card ends after so many bytes, and the power with it */
  int (*cuts)(void);            /* how often that has happened */
  int mvs; } Robot;
int robot_run(const Robot *r, const char *symfile, int games, int seed);
