/* Tela e fluxo do Ad Hoc (2 jogadores). A simulacao roda em lockstep: cada console so avanca um quadro
   quando tem a entrada dos dois controles; a mesma semente + as mesmas entradas dao o mesmo jogo. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "net.h"
#include "plat.h"

int NetPlayed = 0;
static Net NET;
enum { NS_MENU, NS_CONN, NS_LOBBY };
static int ns = NS_MENU, nsSel = 1, nsTeam = 0, nsRole = 0, nsT = 0, nsActive = 0;
static char nsMsg[64] = "";
static Opt savedOpt;

static int tsend(void *ud, const void *b, int n) { (void)ud; return plat_net_send(b, n); }
static int trecv(void *ud, void *b, int m) { (void)ud; return plat_net_recv(b, m); }

void netSceneEnter(void) { ns = NS_MENU; nsSel = 1; nsMsg[0] = 0; SCENE = SC_NET; }

static void netCleanup(void) {
  if (!nsActive) return;
  plat_net_close(); netEndMatch(); OPT = savedOpt; nsActive = 0; NetPlayed = 1;
}
static void netAbort(const char *msg) {
  if (NET.started && !NET.quit) lsQuit(&NET);
  netCleanup(); M.active = 0; ns = NS_MENU; nsSel = 1;
  snprintf(nsMsg, sizeof nsMsg, "%s", msg ? msg : ""); SCENE = SC_NET; NetPlayed = 0;
}

static void startNetMatch(void) {
  const NetPeer *h = nsRole == 0 ? &NET.me : &NET.peer, *c = nsRole == 0 ? &NET.peer : &NET.me;
  savedOpt = OPT; nsActive = 1;
  OPT.half = NET.opts.half; OPT.big = NET.opts.big; OPT.offside = NET.opts.offside; OPT.stadium = NET.opts.stadium; OPT.ball = NET.opts.ball; OPT.replay = 0;
  int t1 = clampi(h->team, 0, NCLUBS - 1), t2 = clampi(c->team, 0, NCLUBS - 1);
  if (t1 == t2) t2 = (t2 + 1) % NCLUBS;
  Tac a = { h->tac[0], h->tac[1], h->tac[2], h->tac[3] }, b = { c->tac[0], c->tac[1], c->tac[2], c->tac[3] };
  int str[2] = { h->str, c->str };
  newNetMatch(t1, t2, &a, h->form, &b, c->form, NET.opts.seed, str);
  M.localTeam = nsRole == 0 ? 1 : 2;
  lsBegin(&NET, 4);
  SCENE = SC_MATCH;
}

static void begin(int role) {
  if (!plat_net_open()) { snprintf(nsMsg, sizeof nsMsg, "AD HOC INDISPONIVEL (LIGUE O WLAN / BUILD SEM AD HOC)"); return; }
  nsRole = role; netInit(&NET, role, tsend, trecv, NULL); ns = NS_CONN; nsT = 0; nsMsg[0] = 0;
}

void sceneNet(void) {
  drawBG(T_MAINBG >= 0 ? T_MAINBG : T_MENU);
  ctxt(6, "AD HOC - 2 JOGADORES", C_YELLOW, 240);
  box(30, 28, 420, 196, C_PANEL);
  if (ns == NS_MENU) {
    char l0[48]; snprintf(l0, sizeof l0, "< %s >", TEAMS[nsTeam].name);
    static const char *lab[4] = { "", "HOSPEDAR PARTIDA", "ENTRAR NA PARTIDA", "VOLTAR" };
    for (int i = 0; i < 4; i++) {
      int y = 40 + i * 26;
      if (nsSel == i) box(40, y - 4, 250, 22, C_SEL);
      ctxt(y, i == 0 ? l0 : lab[i], nsSel == i ? C_BLACK : C_WHITE, 165);
    }
    drawCrest(nsTeam, 340, 50, 64);
    ctxt(156, "1) Os dois PSPs: ligue a chave do WLAN.", C_GREY, 240);
    ctxt(170, "2) Um escolhe HOSPEDAR e o outro ENTRAR.", C_GREY, 240);
    ctxt(184, "3) O anfitriao define campo e tempo.", C_GREY, 240);
    ctxt(198, "Jogo em rede: o anfitriao e o time 1.", C_GREY, 240);
    if (nsMsg[0]) ctxt(212, nsMsg, C_ORANGE, 240);
    if (hit(B_UP)) nsSel = (nsSel + 3) % 4;
    if (hit(B_DOWN)) nsSel = (nsSel + 1) % 4;
    if (nsSel == 0) { if (hit(B_LEFT)) nsTeam = (nsTeam + NCLUBS - 1) % NCLUBS; if (hit(B_RIGHT)) nsTeam = (nsTeam + 1) % NCLUBS; }
    if (hit(B_CROSS)) { if (nsSel == 1) begin(0); else if (nsSel == 2) begin(1); else if (nsSel == 3) SCENE = SC_MENU; }
    if (hit(B_TRIANGLE) || hit(B_CIRCLE)) SCENE = SC_MENU;
    return;
  }
  const char *what = ns == NS_CONN ? "CONECTANDO AO GRUPO AD HOC" : (nsRole == 0 ? "PROCURANDO O CONVIDADO" : "PROCURANDO O ANFITRIAO");
  char dots[8] = "..."; dots[(TICK / 15) % 4] = 0;
  char line[64]; snprintf(line, sizeof line, "%s%s", what, dots);
  ctxt(90, line, C_WHITE, 240);
  ctxt(130, nsRole == 0 ? "Peca ao outro jogador: ENTRAR NA PARTIDA" : "Peca ao outro jogador: HOSPEDAR PARTIDA", C_GREY, 240);
  ctxt(190, "O / TRIANGULO: cancelar", C_GREY, 240);
  nsT++;
  if (hit(B_CIRCLE) || hit(B_TRIANGLE)) { plat_net_close(); ns = NS_MENU; nsSel = 1; snprintf(nsMsg, sizeof nsMsg, "CANCELADO"); return; }
  if (ns == NS_CONN) {
    int st = plat_net_status();
    if (st < 0 || nsT > 60 * 20) { plat_net_close(); ns = NS_MENU; snprintf(nsMsg, sizeof nsMsg, "NAO FOI POSSIVEL ENTRAR NO GRUPO AD HOC"); return; }
    if (st == 2) {
      NetPeer me = { (unsigned char)nsTeam, (unsigned char)TEAMS[nsTeam].str, { (unsigned char)UserTac.ment, (unsigned char)UserTac.press, (unsigned char)UserTac.width, (unsigned char)UserTac.mark }, (unsigned char)UserForm };
      NetOpts op = { (unsigned char)OPT.half, (unsigned char)OPT.big, (unsigned char)OPT.offside, (unsigned char)OPT.stadium, (unsigned char)OPT.ball, rnd32() ^ (plat_ticks() * 2654435761u) };
      nlStart(&NET, &me, &op); ns = NS_LOBBY; nsT = 0;
    }
  } else {
    int r = nlPoll(&NET);
    if (r == NL_FAIL) { plat_net_close(); ns = NS_MENU; nsSel = 1; snprintf(nsMsg, sizeof nsMsg, "NINGUEM ENCONTRADO"); }
    else if (r == NL_READY) startNetMatch();
  }
}

/* quadro de uma partida em rede: so simula quando os dois controles chegaram */
void netMatchFrame(void) {
  if (!M.active || !nsActive) { netAbort(NULL); return; }
  if (M.state == ST_FULL) {                        /* fim de jogo: cada console sai quando quiser */
    sceneMatch();
    if (SCENE != SC_MATCH) netCleanup();
    return;
  }
  if (hitRaw(B_SELECT)) { netAbort("PARTIDA ENCERRADA"); return; }
  unsigned i1, i2;
  if (lsStep(&NET, netPackLocal(), stateHash(), &i1, &i2)) { netPads(i1, i2); sceneMatch(); }
  else {
    drawMatchView();
    if (NET.stall > 20) { box(110, 100, 260, 40, C_PANEL); ctxt(104, "AGUARDANDO O OUTRO CONSOLE...", C_WHITE, 240); ctxt(120, "SELECT: sair", C_GREY, 240); }
  }
  if (NET.quit) netAbort("O OUTRO JOGADOR SAIU");
  else if (NET.desync) netAbort("JOGOS DESSINCRONIZADOS");
  else if (NET.stall > 60 * 7) netAbort("CONEXAO PERDIDA");
  else if (SCENE != SC_MATCH) netCleanup();
}
