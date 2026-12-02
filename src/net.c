#include <string.h>
#include "net.h"

enum { P_HELLO = 1, P_JOIN, P_START, P_INPUT, P_QUIT };
#define HASH_EVERY 120
#define VER(n) ((unsigned char)(NET_VERSION | ((n)->role << 7)))     /* bit 7 = papel de quem enviou */
#define VOK(n, b) (((b)[1] & 0x7F) == NET_VERSION && ((b)[1] >> 7) != (n)->role)

static void put32(unsigned char *p, unsigned v) { p[0] = v & 255; p[1] = (v >> 8) & 255; p[2] = (v >> 16) & 255; p[3] = (v >> 24) & 255; }
static unsigned get32(const unsigned char *p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned)p[3] << 24); }

void netInit(Net *n, int role, int (*send)(void *, const void *, int), int (*recv)(void *, void *, int), void *ud) {
  memset(n, 0, sizeof *n); n->role = role; n->send = send; n->recv = recv; n->ud = ud; n->delay = 4;
}

static int packPeer(unsigned char *b, const NetPeer *p) { b[0] = p->team; b[1] = p->str; memcpy(b + 2, p->tac, 4); b[6] = p->form; return 7; }
static void unpackPeer(const unsigned char *b, NetPeer *p) { p->team = b[0]; p->str = b[1]; memcpy(p->tac, b + 2, 4); p->form = b[6]; }
static int packOpts(unsigned char *b, const NetOpts *o) { b[0] = o->half; b[1] = o->big; b[2] = o->offside; b[3] = o->stadium; b[4] = o->ball; put32(b + 5, o->seed); return 9; }
static void unpackOpts(const unsigned char *b, NetOpts *o) { o->half = b[0]; o->big = b[1]; o->offside = b[2]; o->stadium = b[3]; o->ball = b[4]; o->seed = get32(b + 5); }

void nlStart(Net *n, const NetPeer *me, const NetOpts *opts) {
  n->me = *me; if (opts) n->opts = *opts; n->lobby = NL_WAIT; n->timeout = 0; n->gotJoin = n->gotStart = 0;
}

int nlPoll(Net *n) {
  if (n->lobby != NL_WAIT) return n->lobby;
  unsigned char b[LS_MAXPKT];
  int len;
  while ((len = n->recv(n->ud, b, sizeof b)) > 0) {
    n->timeout = 0;
    if (b[0] == P_HELLO && n->role == 1 && len >= 2 + 7 + 9 && VOK(n, b)) { unpackPeer(b + 2, &n->peer); unpackOpts(b + 9, &n->opts); n->gotJoin = 1; }
    else if (b[0] == P_JOIN && n->role == 0 && len >= 2 + 7 && VOK(n, b)) { unpackPeer(b + 2, &n->peer); n->gotJoin = 1; }
    else if (b[0] == P_START && n->role == 1 && n->gotJoin && VOK(n, b)) { n->gotStart = 1; }
    else if (b[0] == P_INPUT && n->role == 0 && n->gotJoin && VOK(n, b)) { n->gotStart = 1; }       /* o convidado ja esta jogando */
  }
  /* repete as mensagens do handshake (o PDP nao garante entrega) */
  if (++n->timeout > 60 * 20) { n->lobby = NL_FAIL; return n->lobby; }
  if ((++n->tick % 12) == 1) {
    unsigned char o[LS_MAXPKT]; int k = 0;
    if (n->role == 0) {
      if (!n->gotJoin) { o[0] = P_HELLO; o[1] = VER(n); k = 2; k += packPeer(o + k, &n->me); k += packOpts(o + k, &n->opts); }
      else { o[0] = P_START; o[1] = VER(n); k = 2; }
    } else if (n->gotJoin) { o[0] = P_JOIN; o[1] = VER(n); k = 2; k += packPeer(o + k, &n->me); }
    if (k) n->send(n->ud, o, k);
  }
  if (n->role == 0 && n->gotJoin && ++n->readyT > 30) n->lobby = NL_READY;     /* envia START por ~0,5 s e comeca */
  if (n->role == 1 && n->gotStart) n->lobby = NL_READY;
  return n->lobby;
}

void lsBegin(Net *n, int delay) {
  n->delay = delay; n->cur = 0; n->localNext = (unsigned)delay; n->remoteHave = (unsigned)delay; n->peerAck = 0; n->stall = 0; n->started = 1;
  memset(n->in, 0, sizeof n->in); memset(n->have, 0, sizeof n->have);
  for (int f = 0; f < delay; f++) for (int s = 0; s < 2; s++) n->have[s][f % LS_RING] = 1;    /* primeiros quadros: entrada vazia dos dois */
  memset(n->myHas, 0, sizeof n->myHas); memset(n->peerHas, 0, sizeof n->peerHas);
}

static void checkHash(Net *n) {
  for (int i = 0; i < 8; i++) if (n->myHas[i] && n->peerHas[i] && n->myHashF[i] == n->peerHashF[i] && n->myHash[i] != n->peerHash[i]) n->desync = 1;
}

static void sendInputs(Net *n) {
  unsigned char o[LS_MAXPKT]; int k = 0;
  o[k++] = P_INPUT; o[k++] = VER(n);
  put32(o + k, n->remoteHave); k += 4;                       /* ja recebi seus quadros ate aqui */
  unsigned base = n->peerAck, cnt = n->localNext - base; if (cnt > 20) { base = n->localNext - 20; cnt = 20; }
  put32(o + k, base); k += 4; o[k++] = (unsigned char)cnt;
  for (unsigned i = 0; i < cnt; i++) { put32(o + k, n->in[0][(base + i) % LS_RING]); k += 4; }
  int hi = -1; unsigned bf = 0;
  for (int i = 0; i < 8; i++) if (n->myHas[i] && (hi < 0 || n->myHashF[i] > bf)) { hi = i; bf = n->myHashF[i]; }
  put32(o + k, hi >= 0 ? bf : 0xFFFFFFFFu); k += 4; put32(o + k, hi >= 0 ? n->myHash[hi] : 0); k += 4;
  n->send(n->ud, o, k); n->sent++;
}

int lsStep(Net *n, unsigned localMask, unsigned simHash, unsigned *in1, unsigned *in2) {
  if (n->quit) return 0;
  /* 1) enfileira a entrada local para daqui a `delay` quadros */
  if (n->localNext < n->cur + (unsigned)n->delay + 1) {
    n->in[0][n->localNext % LS_RING] = localMask; n->have[0][n->localNext % LS_RING] = 1; n->localNext++;
  }
  if (n->cur % HASH_EVERY == 0 && !(n->myHas[(n->cur / HASH_EVERY) % 8] && n->myHashF[(n->cur / HASH_EVERY) % 8] == n->cur)) {
    int s = (n->cur / HASH_EVERY) % 8; n->myHash[s] = simHash; n->myHashF[s] = n->cur; n->myHas[s] = 1;
  }
  /* 2) recebe tudo que chegou */
  unsigned char b[LS_MAXPKT]; int len;
  while ((len = n->recv(n->ud, b, sizeof b)) > 0) {
    n->recvd++; n->stall = 0;
    if (len < 2 || !VOK(n, b)) continue;                                 /* eco do proprio pacote ou versao diferente */
    if (b[0] == P_QUIT) { n->quit = 1; return 0; }
    if (b[0] != P_INPUT || len < 11) continue;     /* HELLO/JOIN/START atrasados */
    n->remoteSeen = 1;
    unsigned ack = get32(b + 2), base = get32(b + 6); int cnt = b[10];
    if (ack > n->peerAck) n->peerAck = ack;
    if (len < 11 + cnt * 4 + 8) continue;
    for (int i = 0; i < cnt; i++) {
      unsigned f = base + (unsigned)i;
      if (f < n->cur || f >= n->cur + LS_RING - 8) continue;           /* repeticao antiga ou longe demais */
      n->in[1][f % LS_RING] = get32(b + 11 + i * 4); n->have[1][f % LS_RING] = 1;
    }
    while (n->remoteHave < n->cur + LS_RING - 8 && (n->remoteHave < n->cur || n->have[1][n->remoteHave % LS_RING])) n->remoteHave++;
    unsigned hf = get32(b + 11 + cnt * 4), hv = get32(b + 15 + cnt * 4);
    if (hf != 0xFFFFFFFFu) { int s = (hf / HASH_EVERY) % 8; n->peerHash[s] = hv; n->peerHashF[s] = hf; n->peerHas[s] = 1; }
    checkHash(n);
  }
  /* 3) manda o que o outro ainda nao confirmou (reenvio constante: cobre perdas) */
  sendInputs(n);
  /* 4) da para avancar? */
  unsigned s = n->cur % LS_RING;
  if (n->have[0][s] && n->have[1][s]) {
    unsigned mine = n->in[0][s], theirs = n->in[1][s];
    *in1 = n->role == 0 ? mine : theirs; *in2 = n->role == 0 ? theirs : mine;
    n->have[0][s] = 0; n->have[1][s] = 0; n->cur++; n->stall = 0;
    return 1;
  }
  n->stall++;
  return 0;
}

void lsQuit(Net *n) { unsigned char o[2] = { P_QUIT, VER(n) }; for (int i = 0; i < 3; i++) n->send(n->ud, o, 2); n->quit = 1; }
