/* Ad Hoc de ponta a ponta: dois PROCESSOS rodam o jogo de verdade (menu -> lobby -> partida) trocando pacotes
   por um socket com perda. No fim, o estado das duas simulacoes tem que ser identico. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include "../src/game.h"
extern int TEST_BTN[12]; extern int TEST_AX, TEST_AY;
static int myfd, lossPct = 20, role;
int plat_net_open(void) { return 1; }
int plat_net_status(void) { return 2; }
int plat_net_send(const void *b, int n) { if (rand() % 100 < lossPct) return n; return (int)send(myfd, b, n, MSG_DONTWAIT); }
int plat_net_recv(void *b, int m) { int r = (int)recv(myfd, b, m, MSG_DONTWAIT); return r > 0 ? r : 0; }
void plat_net_close(void) {}
static void press(int b) { for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; TEST_BTN[b] = 1; game_frame(); usleep(300); for (int i = 0; i < 12; i++) TEST_BTN[i] = 0; game_frame(); }
static int child(int wfd) {
  srand(100 + role); alarm(90);
  game_init(); SCENE = SC_MENU; OPT.half = 3; OPT.big = role == 0 ? 1 : 0;       /* o convidado tem opcoes diferentes: vale as do anfitriao */
  UserTac.press = role ? 0 : 2; UserForm = role ? 1 : 0;
  extern void netSceneEnter(void); netSceneEnter();
  if (role == 1) press(B_DOWN);                  /* convidado: ENTRAR NA PARTIDA */
  if (role == 0) { press(B_RIGHT); press(B_RIGHT); }   /* anfitriao: escolhe outro time */
  press(B_CROSS);
  unsigned is = 31337 + role * 17, recHash = 0; int rec = 0, extra = 0;
  for (long f = 0; f < 200000; f++) {
    is = is * 1664525u + 1013904223u;
    for (int i = 0; i < 12; i++) TEST_BTN[i] = 0;
    if (SCENE == SC_MATCH) {
      TEST_AX = ((int)((is >> 5) % 129) - 64); TEST_AY = ((int)((is >> 13) % 129) - 64);
      if ((is >> 20) % 24 == 0) TEST_BTN[B_CROSS] = 1;
      if ((is >> 20) % 47 == 1) TEST_BTN[B_CIRCLE] = 1;
      if ((is >> 20) % 61 == 2) TEST_BTN[B_TRIANGLE] = 1;
      if ((is >> 20) % 83 == 3) { TEST_BTN[B_L] = 1; TEST_BTN[B_CIRCLE] = 1; }
    }
    game_frame(); usleep(300);
    if (getenv("V") && f % 300 == 0 && f < 3000) printf("[%d] f=%ld cena=%d net=%d hf=%d\n", role, f, SCENE, M.net, M.hf);
    if (SCENE == SC_MATCH && M.net && !rec && M.hf >= 2500) { recHash = stateHash(); rec = 1; }
    if (rec && ++extra > 900) break;
    if (SCENE != SC_MATCH && SCENE != SC_NET && SCENE != SC_MENU) break;
  }
  int ok = rec;
  unsigned out[4] = { recHash, (unsigned)M.score[1], (unsigned)M.score[2], (unsigned)ok };
  (void)!write(wfd, out, sizeof out);
  printf("  console %d: hash=%08x placar=%d x %d times=%d/%d papel=%d campo=%s\n", role, recHash, M.score[1], M.score[2], M.team[1], M.team[2], M.localTeam, M.big ? "grande" : "pequeno");
  return ok ? 0 : 1;
}
int main(void) {
  int sp[2], ph[2], pc[2];
  socketpair(AF_UNIX, SOCK_DGRAM, 0, sp); (void)!pipe(ph); (void)!pipe(pc);
  fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) { role = 1; myfd = sp[1]; int r = child(pc[1]); fflush(stdout); _exit(r); }
  pid_t pid0 = fork();
  if (pid0 == 0) { role = 0; myfd = sp[0]; int r = child(ph[1]); fflush(stdout); _exit(r); }
  int st1 = 0, st0 = 0; waitpid(pid, &st1, 0); waitpid(pid0, &st0, 0);
  unsigned a[4] = { 0 }, b[4] = { 0 };
  (void)!read(ph[0], a, sizeof a); (void)!read(pc[0], b, sizeof b);
  int same = a[3] && b[3] && a[0] == b[0] && a[1] == b[1] && a[2] == b[2];
  printf("fim: anfitriao %08x (%u x %u) / convidado %08x (%u x %u) -> %s\n", a[0], a[1], a[2], b[0], b[1], b[2], same ? "IGUAIS" : "DIVERGIRAM");
  printf(same ? "adhoc ponta a ponta ok\n" : "adhoc ponta a ponta FALHOU\n");
  return same ? 0 : 1;
}
