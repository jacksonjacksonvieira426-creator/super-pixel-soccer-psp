/* Ad Hoc do PSP (PDP em broadcast, grupo "SPSOCCER"). Funciona no PSP real e no PPSSPP.
   ATENCAO: so compila com o PSPSDK; no PC/teste use plat_net_stub.c (ADHOC=0). */
#include <pspkernel.h>
#include <pspsdk.h>
#include <psputility.h>
#include <pspnet.h>
#include <pspnet_adhoc.h>
#include <pspnet_adhocctl.h>
#include <string.h>
#include "plat.h"

#define ADHOC_PORT 0x2B2B
static int inited = 0, pdp = -1, failed = 0, mods = 0;
static unsigned char myMac[6], bcast[6] = { 255, 255, 255, 255, 255, 255 };

int plat_net_open(void) {
  if (inited) return 1;
  failed = 0; pdp = -1;
  if (sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON) < 0) return 0;
  if (sceUtilityLoadNetModule(PSP_NET_MODULE_ADHOC) < 0) return 0;
  mods = 1;
  if (sceNetInit(0x20000, 0x20, 0x1000, 0x20, 0x1000) < 0) return 0;
  if (sceNetAdhocInit() < 0) return 0;
  struct productStruct product;
  memset(&product, 0, sizeof product);
  memcpy(product.product, "ULUS99999", 9);
  if (sceNetAdhocctlInit(0x2000, 0x20, &product) < 0) return 0;
  if (sceNetAdhocctlConnect("SPSOCCER") < 0) return 0;
  inited = 1;
  return 1;
}

int plat_net_status(void) {
  if (!inited) return failed ? -1 : 0;
  int state = 0;
  if (sceNetAdhocctlGetState(&state) < 0) return -1;
  if (state != 1) return 1;                     /* ainda entrando no grupo */
  if (pdp < 0) {
    memset(myMac, 0, sizeof myMac);
    sceNetGetLocalEtherAddr(myMac);
    pdp = sceNetAdhocPdpCreate(myMac, ADHOC_PORT, 0x4000, 0);
    if (pdp < 0) { failed = 1; return -1; }
  }
  return 2;
}

int plat_net_send(const void *buf, int n) {
  if (pdp < 0) return -1;
  return sceNetAdhocPdpSend(pdp, bcast, ADHOC_PORT, (void *)buf, n, 0, 1);
}

int plat_net_recv(void *buf, int max) {
  if (pdp < 0) return 0;
  unsigned char src[6]; unsigned short port = 0; int len = max;
  int r = sceNetAdhocPdpRecv(pdp, src, &port, buf, &len, 0, 1);
  if (r < 0 || len <= 0) return 0;
  return len;
}

void plat_net_close(void) {
  if (pdp >= 0) { sceNetAdhocPdpDelete(pdp, 0); pdp = -1; }
  if (inited) {
    sceNetAdhocctlDisconnect(); sceNetAdhocctlTerm(); sceNetAdhocTerm(); sceNetTerm();
    inited = 0;
  }
  if (mods) { sceUtilityUnloadNetModule(PSP_NET_MODULE_ADHOC); sceUtilityUnloadNetModule(PSP_NET_MODULE_COMMON); mods = 0; }
}
