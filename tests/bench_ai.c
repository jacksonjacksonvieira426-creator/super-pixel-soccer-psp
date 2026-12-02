/* Mede o equilibrio da IA: gols, finalizacoes, posse e passes numa serie de jogos IA x IA */
#include <stdio.h>
#include <stdlib.h>
#include "../src/game.h"
extern int TEST_BTN[12];
int main(int argc, char **argv) {
  int N = argc > 1 ? atoi(argv[1]) : 24;
  game_init(); dbgAllAI = 1;
  int gs[3] = {0}, sh[3] = {0}, wins1 = 0, wins2 = 0, draws = 0, strong = 0, weak = 0, nstr = 0;
  for (int big = 0; big < 2; big++) for (int g = 0; g < N; g++) {
    int a = (g * 7) % NCLUBS, b = (g * 11 + 5) % NCLUBS; if (a == b) b = (b + 1) % NCLUBS;
    OPT.big = big; OPT.half = 1; OPT.replay = 0; OPT.offside = 1;
    newMatch(a, b, 0, 0, 0, MODE_FRIENDLY); SCENE = SC_MATCH;
    for (long f = 0; f < 40000 && SCENE == SC_MATCH; f++) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; if (M.state == ST_FULL) break; game_frame(); }
    gs[1] += M.score[1]; gs[2] += M.score[2]; sh[1] += M.shots[1]; sh[2] += M.shots[2];
    if (M.score[1] > M.score[2]) wins1++; else if (M.score[1] < M.score[2]) wins2++; else draws++;
    int sa = TEAMS[a].str, sb = TEAMS[b].str;
    if (sa != sb) { nstr++; if ((sa > sb && M.score[1] > M.score[2]) || (sb > sa && M.score[2] > M.score[1])) strong++; else if ((sa > sb && M.score[1] < M.score[2]) || (sb > sa && M.score[2] < M.score[1])) weak++; }
    SCENE = SC_MENU;
  }
  int T = 2 * N;
  printf("jogos=%d gols/jogo=%.2f finalizacoes/jogo=%.1f | casa %d empates %d fora %d | mais forte venceu %d, mais fraco venceu %d (de %d jogos desiguais)\n", T, (gs[1] + gs[2]) / (float)T, (sh[1] + sh[2]) / (float)T, wins1, draws, wins2, strong, weak, nstr);
  return 0;
}
