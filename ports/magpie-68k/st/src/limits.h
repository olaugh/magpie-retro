/* How long MAGPIE may take on an 8 MHz 68000 (engine2/DESIGN.md): seconds on its clock, frames of 1/60 s */
#define LOWTIME 15      /* below this a blank is one letter, below twice this 4, three times 8 */
#define TWOBLANKS 300   /* with two blanks and less than this on the clock: 12 letters for each */
#define ENDPLAY 48      /* searches for an endgame in play */
#define ENDREVIEW 48    /* in the review; Ctrl+E tries ENDDEEP */
#define ENDDEEP 250
#define BAGPLAYS 8      /* one tile in the bag: plays to compare, and seconds */
#define BAGTIME 45
#define PEGTIME 60      /* with less on the clock that search is left out */
