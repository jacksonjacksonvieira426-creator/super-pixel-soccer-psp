/* Mecanicas novas: chute com efeito, passe em profundidade, gingado, cabeceio */
#include <stdio.h>
#include <stdlib.h>
#include "../src/game.h"
extern int TEST_BTN[12]; extern int TEST_AX, TEST_AY;
static void step(void) { game_frame(); }
static void clearBtn(void) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; TEST_AX = TEST_AY = 0; }
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: "); printf(__VA_ARGS__); printf("\n"); fails++; } } while (0)

static void setup(int big) {
  OPT.big = big; OPT.replay = 0; OPT.offside = 0; OPT.half = 3;
  newMatch(0, 1, 0, 0, 0, MODE_FRIENDLY);
  SCENE = SC_MATCH; M.state = ST_PLAY; M.st = 0; M.freeze = 0; M.hf = 0;
  clearBtn();
}
static void onlyHuman(Player *h) {                 /* tira todos os outros de campo */
  for (int k = 0; k < M.np; k++) { M.pl[k].out = (&M.pl[k] != h); M.pl[k].vx = M.pl[k].vy = 0; }
  M.ctrl = h;
}

int main(void) {
  game_init(); srand(11);
  /* ---- 1) chute com efeito entra no gol de varias posicoes (sem goleiro) ---- */
  int tries = 0, goalsCurve = 0, goalsStraight = 0;
  for (int mode = 0; mode < 2; mode++) {
    for (int big = 0; big < 2; big++) {
      for (int ypos = 0; ypos < 7; ypos++) {
        for (int pw = 0; pw < 2; pw++) {
          setup(big);
          Player *h = &M.pl[M.nform - 1];
          onlyHuman(h);
          float gyc = (GOAL_Y1 + GOAL_Y2) * 0.5f, span = (GOAL_Y2 - GOAL_Y1);
          h->x = FL - (big ? 330 : 190); h->y = clampf(gyc + (ypos - 3) * span * 0.55f, 20, FW - 20);
          h->fx = 1; h->fy = 0; h->sta = 1;
          M.ball.owner = h; M.ball.x = h->x; M.ball.y = h->y;
          int g0 = M.score[1];
          for (int f = 0; f < 36 + pw * 8; f++) { clearBtn(); TEST_BTN[B_CIRCLE] = 1; if (mode == 0) TEST_BTN[B_L] = 1; step(); }
          clearBtn(); step();
          for (int f = 0; f < 200 && M.state == ST_PLAY; f++) { clearBtn(); step(); }
          tries++;
          if (getenv("V")) printf("modo=%d big=%d y=%d pw=%d -> %s  bola(%.0f,%.0f,z=%.1f) gol y=[%.0f,%.0f] estado=%d\n", mode, big, ypos, pw, M.score[1] > g0 ? "GOL" : "nao", M.ball.x, M.ball.y, M.ball.z, GOAL_Y1, GOAL_Y2, M.state);
          if (M.score[1] > g0) { if (mode == 0) goalsCurve++; else goalsStraight++; }
        }
      }
    }
  }
  printf("efeito: %d/%d gols (reto, mesma mira: %d/%d)  curvas=%d gols-de-curva=%d\n", goalsCurve, tries / 2, goalsStraight, tries / 2, dbgCurves, dbgCurveGoals);
  CHECK(dbgCurves >= tries / 2, "chute com efeito nao foi disparado (%d)", dbgCurves);
  CHECK(goalsCurve * 100 >= (tries / 2) * 75, "poucos gols de efeito: %d de %d", goalsCurve, tries / 2);

  /* ---- 2) passe em profundidade: bola vai para o espaco a frente do companheiro ---- */
  int th0 = dbgThrough, okThrough = 0, nThrough = 0;
  for (int big = 0; big < 2; big++) {
    setup(big);
    Player *h = &M.pl[M.nform - 3], *mate = &M.pl[M.nform - 1];
    for (int k = 0; k < M.np; k++) { M.pl[k].out = (&M.pl[k] != h && &M.pl[k] != mate); }
    M.ctrl = h;
    h->x = FL * 0.40f; h->y = FW * 0.5f; h->fx = 1; h->fy = 0;
    mate->x = FL * 0.58f; mate->y = FW * 0.5f - 40; mate->vx = mate->vy = 0;
    M.ball.owner = h;
    float mateX0 = mate->x;
    clearBtn(); TEST_BTN[B_L] = 1; TEST_BTN[B_CROSS] = 1; TEST_BTN[B_RIGHT] = 1; step();
    clearBtn();
    mate->out = 1;                       /* sem ninguem para dominar: onde a bola vai parar? */
    float maxX = 0;
    for (int f = 0; f < 150; f++) { step(); if (M.ball.x > maxX) maxX = M.ball.x; }
    nThrough++;
    printf("profundidade (big=%d): bola foi ate x=%.0f; companheiro estava em x=%.0f\n", big, maxX, mateX0);
    if (dbgThrough > th0 && maxX > mateX0 + 20) okThrough++;
    th0 = dbgThrough;
  }
  CHECK(okThrough == nThrough, "passe em profundidade nao foi para frente do companheiro (%d/%d)", okThrough, nThrough);

  /* ---- 3) gingado derruba o bote do marcador, sem falta ---- */
  setup(1);
  {
    Player *att = &M.pl[M.nform + 8], *def = &M.pl[8];   /* atacante do time 2 com a bola, zagueiro humano do time 1 */
    for (int k = 0; k < M.np; k++) M.pl[k].out = (&M.pl[k] != att && &M.pl[k] != def);
    M.ctrl = def;
    att->x = FL * 0.5f; att->y = FW * 0.5f; att->skill = 12; att->fx = -1; att->fy = 0;
    def->x = att->x - 6; def->y = att->y; def->fx = 1; def->fy = 0;
    M.ball.owner = att;
    int d0 = dbgDodges, f0 = dbgFouls;
    clearBtn(); TEST_BTN[B_CIRCLE] = 1; step();
    clearBtn(); step();
    CHECK(dbgDodges == d0 + 1, "finta nao driblou o desarme");
    CHECK(dbgFouls == f0, "finta nao devia gerar falta");
    CHECK(M.ball.owner == att, "driblado devia manter a bola");
    CHECK(def->stun > 0, "marcador devia ficar atordoado");
  }
  /* gingado do humano: dispara, acelera e recarrega */
  setup(1);
  {
    Player *h = &M.pl[10];
    onlyHuman(h);
    h->x = 300; h->y = 300; h->fx = 1; h->fy = 0; h->sta = 1; M.ball.owner = h;
    int s0 = dbgSkills;
    clearBtn(); TEST_BTN[B_TRIANGLE] = 1; TEST_BTN[B_RIGHT] = 1; step();
    CHECK(dbgSkills == s0 + 1 && h->skill > 0 && h->skillcd > 0, "gingado nao disparou");
    clearBtn(); TEST_BTN[B_RIGHT] = 1; step(); TEST_BTN[B_TRIANGLE] = 1; step();   /* nao repete durante a recarga */
    CHECK(dbgSkills == s0 + 1, "gingado repetiu durante a recarga");
  }

  /* ---- 4) cabeceio: bola alta perto de um jogador de linha ---- */
  setup(1);
  {
    Player *h = &M.pl[10];
    onlyHuman(h);
    h->x = FL * 0.80f; h->y = FW * 0.5f; h->kick = 0;
    M.ball.owner = NULL; M.ball.x = h->x + 3; M.ball.y = h->y; M.ball.z = 22; M.ball.vx = 1; M.ball.vy = 0; M.ball.vz = -0.5f;
    int hd0 = dbgHeaders, sh0 = M.shots[1];
    clearBtn(); step();
    CHECK(dbgHeaders == hd0 + 1, "cabeceio nao aconteceu");
    CHECK(M.shots[1] == sh0 + 1, "cabeceio na area devia contar como finalizacao");
    CHECK(M.ball.vx > 1.5f, "cabeceio devia mandar a bola para o gol adversario (vx=%.2f)", M.ball.vx);
  }
  /* sem cabeceio na bola baixa nem no futsal */
  setup(1);
  {
    Player *h = &M.pl[10]; onlyHuman(h);
    h->x = FL * 0.5f; h->y = FW * 0.5f; h->kick = 0;
    M.ball.owner = NULL; M.ball.x = h->x + 3; M.ball.y = h->y; M.ball.z = 4; M.ball.vx = 0.5f; M.ball.vy = 0; M.ball.vz = 0;
    int hd0 = dbgHeaders; clearBtn(); step();
    CHECK(dbgHeaders == hd0, "bola rasteira nao deve ser cabeceada");
  }
  /* Neymar: gingado mais longo e recarga menor que um jogador comum */
  setup(1);
  {
    Player *h = &M.pl[10]; onlyHuman(h);
    h->x = 300; h->y = 300; h->fx = 1; h->fy = 0; h->sta = 1; M.ball.owner = h;
    h->kit = KIT_NEYMAR;
    clearBtn(); TEST_BTN[B_TRIANGLE] = 1; step();
    CHECK(h->skill >= 24 && h->skillcd <= 56, "gingado do Neymar (skill=%d recarga=%d)", h->skill, h->skillcd);
    CHECK(T_ATLAS4 >= 0, "atlas4 do Neymar nao carregou");
    CHECK(NF_COUNT == 14, "quadros do Neymar: %d", NF_COUNT);
  }
  printf("cabeceios=%d gingados=%d dribles=%d cruzamentos=%d profundidade=%d\n", dbgHeaders, dbgSkills, dbgDodges, dbgCrosses, dbgThrough);
  printf(fails ? "mecanicas: %d FALHAS\n" : "mecanicas ok\n", fails);
  return fails ? 1 : 0;
}
