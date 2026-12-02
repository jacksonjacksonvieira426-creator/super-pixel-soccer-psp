/* Sem Ad Hoc neste build (ADHOC=0) e no teste do PC */
#include "plat.h"
int plat_net_open(void) { return 0; }
int plat_net_status(void) { return 0; }
int plat_net_send(const void *b, int n) { (void)b; return n; }
int plat_net_recv(void *b, int m) { (void)b; (void)m; return 0; }
void plat_net_close(void) {}
