/* Ad Hoc: protocolo de lobby + lockstep (independe do console). O transporte e ligado por funcoes. */
#ifndef NET_H
#define NET_H
#define NET_VERSION 1
#define LS_RING 256
#define LS_MAXPKT 160
typedef struct { unsigned char team, str, tac[4], form; } NetPeer;
typedef struct { unsigned char half, big, offside, stadium, ball; unsigned seed; } NetOpts;
enum { NL_IDLE, NL_WAIT, NL_READY, NL_FAIL };

typedef struct Net {
  int (*send)(void *ud, const void *buf, int n);
  int (*recv)(void *ud, void *buf, int max);       /* 0 = nada */
  void *ud;
  int role;                                         /* 0 anfitriao (time 1), 1 convidado (time 2) */
  int lobby, timeout, tick, readyT;
  NetPeer me, peer; NetOpts opts;
  int gotJoin, gotStart;
  /* lockstep */
  int delay, stall, desync, quit, started, remoteSeen;
  unsigned cur, localNext, remoteHave, peerAck;     /* quadro atual; proximo local a enfileirar; remotos contiguos; quadros ja recebidos pelo outro */
  unsigned in[2][LS_RING]; unsigned char have[2][LS_RING];
  unsigned myHash[8], myHashF[8], peerHash[8], peerHashF[8]; unsigned char myHas[8], peerHas[8];
  unsigned long sent, recvd, lost;
} Net;

void netInit(Net *n, int role, int (*send)(void *, const void *, int), int (*recv)(void *, void *, int), void *ud);
void nlStart(Net *n, const NetPeer *me, const NetOpts *opts);   /* o convidado ignora opts */
int  nlPoll(Net *n);                                            /* chamar a cada quadro no lobby */
void lsBegin(Net *n, int delay);                                /* apos NL_READY */
/* devolve 1 e preenche in1/in2 quando da para simular o proximo quadro; 0 = esperando o outro console */
int  lsStep(Net *n, unsigned localMask, unsigned simHash, unsigned *in1, unsigned *in2);
void lsQuit(Net *n);
#endif
