#include <stdio.h>
#include <stdlib.h>
#include "../src/game.h"
extern int TEST_BTN[12];
void rec_open(const char *f); void rec_close(void);
static void run(int n) { for (int f = 0; f < n; f++) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); } }
static void snap(const char *name) { char p[96]; snprintf(p, sizeof p, "/tmp/ops_%s.txt", name); rec_open(p); for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); rec_close(); }
int main(void) {
  remove("save.txt"); remove("career.dat"); remove("manager.dat"); remove("extras.txt"); srand(8);
  game_init(); OPT.half = 2; dbgAllAI = 1;
  OPT.big = 0; OPT.stadium = 8; newMatch(30, 24, 0, 0, 0, MODE_FRIENDLY); SCENE = SC_MATCH; run(60 * 9); snap("nm_small");
  OPT.stadium = 0; newMatch(25, 26, 0, 0, 0, MODE_FRIENDLY); run(60 * 10); snap("nm_small2");
  OPT.big = 1; OPT.stadium = 10; newMatch(30, 27, 0, 0, 0, MODE_FRIENDLY); run(60 * 8); snap("nm_big");
  OPT.big = 0; OPT.stadium = 12; srand(3); newMatch(30, 28, 0, 0, 0, MODE_FRIENDLY);
  for (int f = 0; f < 60 * 300 && M.state != ST_GOAL; f++) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); }
  run(40); snap("nm_goal");
  dbgAllAI = 0; SCENE = SC_TRAINSEL; snap("nm_train");
  return 0;
}
