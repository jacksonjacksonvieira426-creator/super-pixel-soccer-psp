/* Ad Hoc: determinismo da simulacao com dois humanos (mesma semente + mesmas entradas = mesmo jogo) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/game.h"
static unsigned lcg(unsigned *s) { *s = *s * 1664525u + 1013904223u; return *s >> 8; }
static unsigned fakeIn(unsigned *s, int f) {            /* entrada plausivel: direcao que muda de tempos em tempos + botoes */
  static unsigned dir[3]; static int hold[3]; if (f == 0) { memset(dir, 0, sizeof dir); memset(hold, 0, sizeof hold); }
  int k = (int)(*s & 1);
  if (--hold[k] <= 0) { hold[k] = 10 + (int)(lcg(s) % 30); dir[k] = lcg(s); }
  unsigned m = 0; int ax = (int)((dir[k] >> 3) % 33) - 16, ay = (int)((dir[k] >> 9) % 33) - 16;
  m |= (unsigned)(ax + 16) << 12; m |= (unsigned)(ay + 16) << 18;
  unsigned r = lcg(s);
  if ((r & 31) == 0) m |= 1u << B_CROSS;
  if ((r & 63) == 1) m |= 1u << B_CIRCLE;
  if ((r & 127) == 2) m |= 1u << B_TRIANGLE;
  if ((r & 255) == 3) m |= (1u << B_L) | (1u << B_CROSS);
  if ((r & 255) == 4) m |= 1u << B_SQUARE;
  if (r & 0x8000) m |= 1u << B_R;
  (void)f; return m;
}
static unsigned runOnce(int big, int frames, unsigned *hashes, int *nh, int *scores) {
  Tac t1 = { 1, 1, 0, 1 }, t2 = { 2, 0, 1, 0 }; int str[2] = { 4, 3 };
  OPT.big = big; OPT.half = 3; OPT.offside = 1; OPT.replay = 1;
  newNetMatch(2, 9, &t1, 1, &t2, 2, 0xC0FFEEu, str);
  SCENE = SC_MATCH; unsigned is = 777; int h = 0;
  for (int f = 0; f < frames; f++) {
    unsigned a = fakeIn(&is, f), b = fakeIn(&is, f);
    netPads(a, b);
    sceneMatch();
    if (f % 200 == 0 && h < 400) hashes[h++] = stateHash();
    if (SCENE != SC_MATCH) break;
  }
  *nh = h; scores[0] = M.score[1]; scores[1] = M.score[2];
  unsigned fin = stateHash(); netEndMatch(); return fin;
}
int main(void) {
  game_init(); int fails = 0;
  for (int big = 0; big < 2; big++) {
    static unsigned hA[400], hB[400]; int nA, nB, sA[2], sB[2];
    rand(); for (int i = 0; i < 37; i++) (void)rnd32();      /* estado diferente de RNG/aleatoriedade local antes de cada partida */
    unsigned fa = runOnce(big, 9000, hA, &nA, sA);
    for (int i = 0; i < 91; i++) { (void)rnd32(); } srand(999); (void)rand();
    unsigned fb = runOnce(big, 9000, hB, &nB, sB);
    int same = (fa == fb && nA == nB && !memcmp(hA, hB, nA * sizeof(unsigned)) && sA[0] == sB[0] && sA[1] == sB[1]);
    printf("campo %s: %d amostras, placar %d x %d / %d x %d -> %s\n", big ? "grande" : "pequeno", nA, sA[0], sA[1], sB[0], sB[1], same ? "IGUAIS" : "DIVERGIU");
    if (!same) { fails++; for (int i = 0; i < nA && i < nB; i++) if (hA[i] != hB[i]) { printf("  primeira divergencia na amostra %d (quadro ~%d)\n", i, i * 200); break; } }
  }
  /* o humano do time 2 realmente se mexe com o pad 2 */
  { Tac t = { 1, 1, 0, 1 }; int str[2] = { 3, 3 };
    OPT.big = 1; newNetMatch(0, 1, &t, 0, &t, 0, 5, str); SCENE = SC_MATCH; M.state = ST_PLAY; M.freeze = 0;
    Player *c2 = M.ctrl2; float x0 = c2 ? c2->x : 0;
    for (int f = 0; f < 40; f++) { netPads(0, (unsigned)31 << 12 | (unsigned)16 << 18); sceneMatch(); }
    printf("humano do time 2: ctrl2=%s moveu %.0f\n", c2 ? "ok" : "NULO", c2 ? c2->x - x0 : 0.0f);
    if (!c2 || fabsf(c2->x - x0) < 10) { printf("FALHA: pad 2 nao controla o time 2\n"); fails++; }
    netEndMatch(); }
  printf(fails ? "adhoc-sim: %d FALHAS\n" : "adhoc-sim ok\n", fails);
  return fails ? 1 : 0;
}
