/* Mede chamadas de desenho por quadro e tempo de CPU (PC) numa partida so com IA */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../src/game.h"
extern int TEST_BTN[12]; extern long TEST_BLITS, TEST_RECTS;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(int argc, char **argv) {
  game_init(); srand(5);
  for (int big = 0; big < 2; big++) {
    OPT.big = big; OPT.replay = 0; OPT.half = 3;
    newMatch(8, 11, 0, 0, 0, MODE_FRIENDLY); SCENE = SC_MATCH; dbgAllAI = 1;
    long maxB = 0, maxR = 0, sumB = 0, sumR = 0; int N = 20000;
    double t0 = now(), tu = 0, td = 0;
    for (int f = 0; f < N; f++) {
      for (int i = 0; i < 12; i++) TEST_BTN[i] = 0;
      long b0 = TEST_BLITS, r0 = TEST_RECTS;
      double a = now();
      game_frame();
      td += now() - a;
      long b = TEST_BLITS - b0, r = TEST_RECTS - r0;
      sumB += b; sumR += r; if (b > maxB) maxB = b; if (r > maxR) maxR = r;
      if (SCENE != SC_MATCH) { newMatch(8, 11, 0, 0, 0, MODE_FRIENDLY); SCENE = SC_MATCH; }
    }
    double tt = now() - t0; (void)tu; (void)td;
    printf("campo %s: blits/quadro medio=%.1f max=%ld | rects/quadro medio=%.1f max=%ld | CPU %.1f us/quadro\n", big ? "grande" : "pequeno", sumB / (double)N, maxB, sumR / (double)N, maxR, tt / N * 1e6);
  }
  return 0;
}
