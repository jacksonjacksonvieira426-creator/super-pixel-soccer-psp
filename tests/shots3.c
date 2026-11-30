#include <stdio.h>
#include <stdlib.h>
#include "../src/game.h"
extern int TEST_BTN[12];
void rec_open(const char *f); void rec_close(void);
void game_debug_set(int what, int v);
static void snap(const char *name) { char p[96]; snprintf(p, sizeof p, "/tmp/ops_%s.txt", name); rec_open(p); for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); rec_close(); }
static void tap(int b) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); TEST_BTN[b] = 1; game_frame(); TEST_BTN[b] = 0; game_frame(); }
int main(void) {
  remove("save.txt"); remove("career.dat"); remove("manager.dat"); remove("extras.txt"); srand(4);
  game_init();
  SCENE = SC_TITLE; snap("n_title");
  SCENE = SC_MENU; snap("n_menu");
  SCENE = SC_MENU; game_debug_set(0, 1); tap(B_CROSS); snap("n_teamsel");
  tap(B_CROSS); snap("n_league");
  mgrNew(0, 1); MGR.sub = 0; SCENE = SC_MGR; snap("n_hub");
  MGR.sub = 6; snap("n_club");
  MGR.sub = 1; snap("n_squad");
  MGR.sub = 7; snap("n_fin");
  return 0;
}
