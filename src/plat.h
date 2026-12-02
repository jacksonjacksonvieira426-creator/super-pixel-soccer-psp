/* Camada de plataforma: PSP (SDL2) ou teste no PC (plat_null.c) */
#ifndef PLAT_H
#define PLAT_H

void plat_init(void);
void plat_quit(void);
int  plat_load_tex(const char *path);
int  plat_load_tex_fast(const char *path);      /* fundos opacos: textura de 16 bits (mais leve) */          /* devolve id ou -1 */
void plat_blit(int tex, int sx, int sy, int w, int h, int dx, int dy,
               int r, int g, int b, int a);    /* w=h=0: textura inteira */
void plat_blit_flip(int tex, int sx, int sy, int w, int h, int dx, int dy, int flip);
void plat_blit_scaled(int tex, int sx, int sy, int w, int h, int dx, int dy, int dw, int dh, int flip);
void plat_rect(int x, int y, int w, int h, int r, int g, int b, int a);
void plat_clear(int r, int g, int b);
void plat_present(void);
/* btn: up down left right cross circle square triangle l r start select */
void plat_input(int btn[12], int *ax, int *ay);
int  plat_snd_load(const char *path);          /* devolve id ou -1 */
void plat_snd_play(int id);
void plat_snd_loop(int id, int vol);          /* toca em loop (musica/ambiente), vol 0..128 */
void plat_snd_stop(int id);
unsigned plat_ticks(void);
void plat_delay(unsigned ms);
int  plat_quit_requested(void);
/* Ad Hoc (WLAN do PSP). Em builds sem Ad Hoc, plat_net_open devolve 0. */
int  plat_net_open(void);               /* 1 = iniciou a conexao ao grupo, 0 = indisponivel */
int  plat_net_status(void);             /* 0 fechado, 1 conectando, 2 pronto, -1 erro */
int  plat_net_send(const void *buf, int n);
int  plat_net_recv(void *buf, int max); /* bytes recebidos ou 0 */
void plat_net_close(void);

#endif
