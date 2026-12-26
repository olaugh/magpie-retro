/* made by mkpos.py from game.gcg, a real game: not to be edited */
typedef struct { const char *bd[15]; u8 nlast, last[7][2], npend, pend[7][3], crow, ccol, cdown, rack[7], marks; const char *mine, *theirs, *bag, *unseen, *play[7], *sc[7]; u8 second, sel; const char *head, *sim[5], *val[5]; u8 grade[5]; const char *msg; } SamplePos;
#define SAMPLES 3
static const SamplePos samplepos[SAMPLES] = {
 { /* turn 16: a blank in the last play, W and K on the rack, the arrow gone over two tiles */
  {"...............", "...............", "............V..", "..AX.......QI..", "..TITAN....UR..", ".....GULF..EL..", ".O.Z..GOAF.E...", "DICOT..WHEEN...", ".L.E..MESH.....", ".S.CRYER.......", "IT.I.OESTrIN...", "NO.A...........", "IN.............", "OE.............", "N.............."},
  7, {{10, 5}, {10, 6}, {10, 7}, {10, 8}, {10, 9}, {10, 10}, {10, 11}}, 1, {{5, 10, 23}},
  5, 13, 0, {4, 5, 11, 16, 20, 21, 255}, 0,
  "199", "312", "21 IN BAG", "AAAAABBDDEEGIIJLMOOPRRRSUVY?",
  {"D7 ZOE(C)IA", "5C TITAN", "4C AX", "8A DIC(O)T", "B7 O(I)LSTONE", "A11 INION", "11F OESTrIN"}, {"36", "17", "38", "24", "70", "27", "81"}, 85, 6,
  "250000 ITERS", {"6K W(EL)K", "B2 TWP", "12D (A)WK", "B2 TUP", "B2 DUP"}, {"4.9%", "4.0%", "3.8%", "3.5%", "3.5%"}, {0, 1, 2, 2, 2}, "SIMMING."},
 { /* turn 23: a crowded board, a blank just put down, the arrow at the edge */
  {"APP............", ".Y.............", "DEG.........V.O", ".TAX.......QI.R", "..TITAN..BAUR.D", ".....GULF.WELKE", ".O.Z..GOAF.E..A", "DICOT..WHEEN..L", ".L.E..MESH.....", ".S.CRYER.......", "IT.I.OESTrIN...", "NO.A.......UVA.", "IN.............", "OE.............", "N.............."},
  3, {{11, 11}, {11, 12}, {11, 13}}, 4, {{9, 13, 10}, {10, 13, 9}, {12, 13, 15}, {13, 13, 147}},
  14, 13, 1, {255, 1, 5, 255, 255, 13, 255}, 0,
  "391", "282", "0 IN BAG", "BDIRRSU",
  {"6K W(EL)K", "O3 ORDEAL", "B1 PYET", "5J BA(UR)", "3A D(E)G", "1A A(P)P", "12L UVA"}, {"21", "36", "28", "22", "18", "21", "16"}, 85, 6,
  "SPREAD", {"N10 JI(A)Os", "O12 sIJO", "O12 sOJA", "O12 sJOE", "O11 dEMOI"}, {"+161", "+151", "+146", "+144", "+143"}, {0, 3, 3, 4, 4}, "SOLVED."},
 { /* turn 5: the review of an exchange, its tiles marked */
  {"...............", "...............", "...............", "...........Q...", "...........U...", ".....GULF..E...", "......GOAF.E...", ".......WHEEN...", "...............", "...............", "...............", "...............", "...............", "...............", "..............."},
  4, {{5, 5}, {5, 6}, {5, 7}, {5, 8}}, 0, {{0, 0, 0}},
  15, 0, 0, {1, 5, 5, 5, 8, 13, 24}, 7,
  "47", "72", "69 IN BAG", "AAAAAAABBCCDDDDEEEEEGIIIIIIIIIJKLLLMNNNNNOOOOOOOPPRRRRRRSSSSTTTTTTUUVVWYYZ??",
  {"L4 QUEEN", "7G GOAF", "6F GULF", "ex AEE", "M3 VIRL", "9G MESH", "10D CRYER"}, {"42", "27", "30", "0", "29", "40", "30"}, 85, 3,
  "250008 ITERS", {"M5 HEX", "M5 MAX", "M6 EX", "9E HEME", "9E HAME"}, {"50.9%", "46.3%", "46.2%", "44.0%", "43.4%"}, {0, 3, 3, 3, 4}, "TURN 5 OF 26"}};
