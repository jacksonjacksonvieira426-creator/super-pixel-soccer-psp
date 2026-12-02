/* Ad Hoc: lobby + lockstep sobre um link simulado com perda, duplicacao, atraso e desordem */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/net.h"
typedef struct { unsigned char d[LS_MAXPKT]; int n, due; } Pkt;
typedef struct { Pkt q[512]; int cnt; } Chan;
static Chan ch[2];            /* ch[i] = o que chega ao console i */
static int now = 0, lossPct = 25, jitter = 6;
typedef struct { int id; } Ep;
static int sendf(void *ud, const void *b, int n) {
  int to = 1 - ((Ep *)ud)->id; Chan *c = &ch[to];
  for (int dup = 0; dup < 1 + (rand() % 100 < 8); dup++) {
    if (rand() % 100 < lossPct) continue;
    if (c->cnt >= 512) continue;
    Pkt *p = &c->q[c->cnt++]; memcpy(p->d, b, n); p->n = n; p->due = now + 1 + rand() % jitter;
  }
  return n;
}
static int recvf(void *ud, void *b, int max) {
  Chan *c = &ch[((Ep *)ud)->id];
  int best = -1;
  for (int i = 0; i < c->cnt; i++) if (c->q[i].due <= now && (best < 0 || c->q[i].due < c->q[best].due)) best = i;   /* pode chegar fora de ordem */
  if (best < 0) return 0;
  int n = c->q[best].n < max ? c->q[best].n : max; memcpy(b, c->q[best].d, n);
  c->q[best] = c->q[--c->cnt]; return n;
}
static unsigned fakeMask(unsigned *s) { *s = *s * 1664525u + 1013904223u; return (*s >> 6) & 0x3FFFFFF; }
int main(void) {
  int fails = 0; srand(3);
  for (int round = 0; round < 3; round++) {
    lossPct = (round == 0) ? 0 : (round == 1 ? 25 : 40); jitter = (round == 0) ? 1 : 7;
    memset(ch, 0, sizeof ch); now = 0;
    Ep e0 = { 0 }, e1 = { 1 }; Net a, b;
    netInit(&a, 0, sendf, recvf, &e0); netInit(&b, 1, sendf, recvf, &e1);
    NetPeer pa = { 3, 4, { 1, 2, 0, 1 }, 5 }, pb = { 9, 2, { 2, 1, 1, 0 }, 7 };
    NetOpts op = { 3, 1, 1, 2, 0, 0xABCD1234u };
    nlStart(&a, &pa, &op); nlStart(&b, &pb, NULL);
    int guard = 0;
    while (!(a.lobby == NL_READY && b.lobby == NL_READY) && guard++ < 3000) { nlPoll(&a); nlPoll(&b); now++; if (a.lobby == NL_FAIL || b.lobby == NL_FAIL) break; }
    int ok = a.lobby == NL_READY && b.lobby == NL_READY && a.peer.team == 9 && b.peer.team == 3 && b.opts.seed == 0xABCD1234u && b.opts.half == 3 && b.peer.form == 5 && a.peer.form == 7;
    printf("rodada %d (perda %d%%): lobby %s apos %d quadros\n", round, lossPct, ok ? "ok" : "FALHOU", guard);
    if (!ok) { fails++; continue; }
    lsBegin(&a, 4); lsBegin(&b, 4);
    unsigned sa = 11, sb = 99, hA = 5, hB = 5; static unsigned seqA[4000][2], seqB[4000][2];
    unsigned doneA = 0, doneB = 0; int maxStall = 0;
    for (int t = 0; t < 40000 && (doneA < 3000 || doneB < 3000); t++, now++) {
      unsigned i1, i2;
      if (doneA < 3000 && lsStep(&a, fakeMask(&sa), hA, &i1, &i2)) { seqA[doneA][0] = i1; seqA[doneA][1] = i2; doneA++; hA = hA * 31 + i1 + 7 * i2; }
      if (doneB < 3000 && lsStep(&b, fakeMask(&sb), hB, &i1, &i2)) { seqB[doneB][0] = i1; seqB[doneB][1] = i2; doneB++; hB = hB * 31 + i1 + 7 * i2; }
      if (a.stall > maxStall) maxStall = a.stall; if (b.stall > maxStall) maxStall = b.stall;
    }
    int same = doneA >= 3000 && doneB >= 3000 && !memcmp(seqA, seqB, 3000 * sizeof seqA[0]);
    printf("  3000 quadros: A=%u B=%u iguais=%d desync=%d/%d maior espera=%d\n", doneA, doneB, same, a.desync, b.desync, maxStall);
    if (!same || a.desync || b.desync) fails++;
    /* a entrada do anfitriao vira o pad 1 nos dois lados (nao troca de lugar) */
    if (seqA[100][0] != seqB[100][0]) fails++;
  }
  /* dessincronia deliberada e detectada */
  { memset(ch, 0, sizeof ch); now = 0; lossPct = 0; jitter = 1; Ep e0 = { 0 }, e1 = { 1 }; Net a, b;
    netInit(&a, 0, sendf, recvf, &e0); netInit(&b, 1, sendf, recvf, &e1); lsBegin(&a, 4); lsBegin(&b, 4);
    unsigned i1, i2, s = 1;
    for (int t = 0; t < 1000; t++, now++) { lsStep(&a, fakeMask(&s), 111, &i1, &i2); lsStep(&b, fakeMask(&s), 222, &i1, &i2); }
    printf("dessincronia forcada detectada: %d/%d\n", a.desync, b.desync);
    if (!a.desync || !b.desync) fails++; }
  /* sem resposta: o lockstep so espera (o jogo decide desistir) */
  { memset(ch, 0, sizeof ch); lossPct = 100; Ep e0 = { 0 }; Net a; netInit(&a, 0, sendf, recvf, &e0); lsBegin(&a, 4); unsigned i1, i2, ran = 0;
    for (int t = 0; t < 600; t++, now++) ran += lsStep(&a, 1, 0, &i1, &i2);
    printf("sem o outro console: avancou %u quadros (esperado %d), espera=%d\n", ran, 4, a.stall); if (ran != 4) fails++; }
  printf(fails ? "rede: %d FALHAS\n" : "rede ok\n", fails);
  return fails ? 1 : 0;
}
