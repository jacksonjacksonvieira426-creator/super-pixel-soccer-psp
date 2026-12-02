#ifndef GAME_H
#define GAME_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "plat.h"
#include "frames.h"
#include "teams.h"

#define SW 480
#define SH 272
#define GOAL_H 30.0f
#define GRAV 0.12f
#define MAXP 22
/* campo pequeno fixo usado nos penaltis (perspectiva do fundo) */
#define PFL 800.0f
#define PFW 420.0f
#define PGY1 150.0f
#define PGY2 250.0f
/* geometria da partida atual (varia entre campo pequeno e grande) */
#define FL (M.fl)
#define FW (M.fw)
#define GOAL_Y1 (M.gy1)
#define GOAL_Y2 (M.gy2)
#define SCL (M.sc)

typedef struct { int r, g, b, a; } Col;
#define COL(r, g, b, a) ((Col){ r, g, b, a })
#define C_WHITE  COL(255,255,255,255)
#define C_BLACK  COL(0,0,0,255)
#define C_YELLOW COL(255,230,60,255)
#define C_RED    COL(255,90,90,255)
#define C_GREEN  COL(90,235,130,255)
#define C_GREY   COL(170,170,170,255)
#define C_DIM    COL(0,0,0,150)
#define C_PANEL  COL(10,24,50,215)
#define C_SEL    COL(255,200,40,230)
#define C_ORANGE COL(255,160,40,255)

enum { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_CROSS, B_CIRCLE, B_SQUARE, B_TRIANGLE, B_L, B_R, B_START, B_SELECT };
enum { SC_TITLE, SC_MENU, SC_TEAMSEL, SC_TRAINSEL, SC_OPTS, SC_MATCH, SC_RESULT, SC_PENS, SC_LEAGUE, SC_CUP, SC_TACTICS, SC_MGR, SC_HELP, SC_PREMATCH, SC_CHAL, SC_STATS, SC_NET };
enum { ST_KICK, ST_PLAY, ST_GOAL, ST_HALF, ST_FULL, ST_FOUL, ST_REPLAY };
enum { MODE_FRIENDLY, MODE_LEAGUE, MODE_CUP, MODE_TRAIN };
enum { PM_MAIN, PM_TACTIC, PM_SUBS };

typedef struct { int diff, half, sound, stadium, music, ball, big, replay, offside; } Opt;
typedef struct { int ment, press, width, mark; } Tac;   /* mentalidade, pressao, largura, marcacao */
typedef struct { const char *name, *shortn; int kit; int kits[5]; int nkits; int str; Col col; int gk; } Team;

typedef struct {
  int t, i, gk;
  float x, y, vx, vy, fx, fy;
  int kick, stun, tack, anim, hold, moving, kit;
  int nameIdx, yellow, out, ka, da, roster;
  int skill, skillcd, ha;                 /* gingado (ativo/recarga) e animacao de cabeceio */
  float pace, shot, defn, sta;
} Player;

typedef struct { float x, y, z, vx, vy, vz, spin; Player *owner; int last; Player *lastp; } Ball;

typedef struct {
  int team[3];
  int mode, futsal, training, trainKit, big, mgr;
  int score[3], shots[3], half, hf, dir[3];
  int state, st, np, freeze, halfFrames, scorer, kickTeam, humanShot;
  int paused, pmenu, pkind, active, psel, rule, chal, single;
  float charge;
  int curve;                              /* L segurado durante a carga do chute: chute colocado com efeito */
  int foulT, foulPen, foulKind, reds[3], yellows[3];
  int gn[3][16], gnc[3];
  Player *offQ; int offT, rpos, rtick;
  float foulX, foulY;
  char msg[64];
  const float (*form[3])[2];
  int nform, poss[3], formIdx[3];
  float fl, fw, gy1, gy2, sc, spd, bsp, rs, cx, cy;
  Tac tac[3];
  int subsLeft, goalsBy[MAXP + 2];
  Player pl[MAXP];
  Player *ctrl, *ctrl2;                   /* ctrl2: jogador humano do time 2 (Ad Hoc) */
  int net, localTeam;                     /* partida em rede: 1 = lockstep ativo; time controlado neste console */
  float charge2; int curve2;
  Ball ball;
} Match;

typedef struct { int s1, s2, t1, t2, mode, shots1, shots2, poss1, poss2, chal, stars, minute; } Result;

/* ---- core ---- */
extern Match M;
extern Opt OPT;
extern Team TEAMS[NTEAMS];
extern Tac UserTac;
extern int SCENE, TICK, UserForm, NextRule, NextChal;
extern int T_CRESTS, T_MAINBG, T_TITLEBG[2], T_TRAINBG, T_OFFICE, T_OFFICE_DARK;
extern int LEAGUE_OF[NTEAMS];
extern const char *LEAGUE_NAMES[3];
void initLeagues(void);
void drawCrest(int team, float x, float y, int size);
extern int T_ATLAS3, T_ATLAS4, T_RING;
extern int T_ATLAS, T_ATLAS2, T_BG[14], T_STAND, T_BG_COURT, T_TITLE, T_FONT, T_COACH, T_MENU, T_CROWD[4];
#define T_BG_FIELD T_BG[0]
extern int S_KICK, S_WHISTLE, S_GOAL, S_POST, S_CHEER, S_MUSIC, S_AMB;
int bgTex(void);
int bgForTheme(int theme);
extern const char *THEME_NAMES[14];
void chalSetup(int id);
int chalStars(int id, int s1, int s2, int minute);
void statsRecord(int s1, int s2);
int formKind(int futsal);
int formCount(int kind);
const char *formName(int kind, int i);
const char *playerName(const Player *p);
extern Result RES;

void readPad(void);
int hit(int b);
int held(int b);
void dirInput(float *dx, float *dy);
int hitRaw(int b);
void simSeed(unsigned s);
unsigned rnd32(void);
void netPads(unsigned in1, unsigned in2);
unsigned netPackLocal(void);
void newNetMatch(int t1, int t2, const Tac *tac1, int form1, const Tac *tac2, int form2, unsigned seed, const int str[2]);
void netEndMatch(void);
unsigned stateHash(void);
Player *localCtrl(void);
float clampf(float v, float a, float b);
int clampi(int v, int a, int b);
float rndf(float a, float b);
float prob(void);
float dist(float ax, float ay, float bx, float by);
float normf(float dx, float dy, float *ox, float *oy);
void txt(int x, int y, const char *s, Col c);
void ctxt(int y, const char *s, Col c, int cx);
void box(int x, int y, int w, int h, Col c);
void drawBG(int tex);
void drawFrame(const short *fr, float x, float y);
void drawKit(int kit, int fi, float x, float y);
float spriteScale(float worldY);
float spriteScaleSmall(float worldY);                           /* tamanho do sprite pela distancia (perspectiva) */
void drawFrameS(const short *fr, float x, float y, float s);
void drawKitS(int kit, int fi, float x, float y, float s);   /* 0 parado, 1 corrida, 2 espelhada, 3 chute/defesa */
void toScreen(float x, float y, float *sx, float *sy);
void toScreenSmall(float x, float y, float *sx, float *sy);
void playSnd(int id);
void saveOpt(void);
void loadOpt(void);

extern int dbgFouls, dbgReds, dbgYellows, dbgPens, dbgAllAI, dbgOffside, dbgReplays;
extern int dbgHeaders, dbgSkills, dbgDodges, dbgCurves, dbgCurveGoals, dbgThrough, dbgCrosses;
void matchPenaltyDone(int att, int goal);
void startMatchPenalty(int att);
void newMatch(int t1, int t2, int futsal, int training, int trainKit, int mode);
void setFieldSize(int big);
void sceneMatch(void);
void sceneNet(void);
void netSceneEnter(void);
void netMatchFrame(void);
extern int NetPlayed;
void updateMatch(void);
void onMatchEnd(int s1, int s2);
void drawMatchView(void);
int replayAvailable(void);
void drawHUD(void);
int tacEdit(Tac *t, int *formIdx, int kind, int y0, int *sel);
void doSubstitution(int playerIdx);
void applyFormation(int ti, int idx);
int formRole(int kind, int form, int slot);
Player *nearestField(int ti, float x, float y, const Player *skip);

/* ---- manager ---- */
typedef struct { int name, pos, ovr, age, goals, games, price, fit, inj; } MPl;
typedef struct {
  int magic, active, team, coach, season, money, nsq, sub, sel, sel2;
  MPl sq[26];
  int xi[11];
  Tac tac; int form, train;
  MPl market[8]; int nmarket;
  int injuries, trophies[5], lastPrize, lastIncome, lastWages, boardGoal, scorerBest;
  int league, conf, stadium, sponsor, failed, fired, leagueOf[NTEAMS], seasonsPlayed, news;
  int ct, med;                            /* nivel do Centro de Treinamento e do Departamento Medico (1..5) */
} Mgr;
extern Mgr MGR;
int mgrAssign(int slot, int role, int *nameIdx, float *pace, float *shot, float *defn, int *roster);
void mgrCredit(int roster);
void mgrAfterMatch(int s1, int s2);
void sceneMgr(void);
void mgrNew(int team, int coach);
int mgrSaved(void);
int mgrLoad(void);
void mgrSave(void);
void mgrClear(void);
const char *mgrPosName(int pos);
const char *nameOf(int idx);
void leagueStart(int team);
void leagueSetUseMatch(int v);
int leagueScorers(int *team, int *name, int *goals, int max);
void leaguePlayMatch(void);
int leagueIsDone(void);
int leagueSize(void);
int leagueRoundNo(void);
int leagueUserPos(void);
int leagueGoalDiff(void);
int leagueLosses(void);
int leagueNextOpp(void);
void leagueSimUser(void);
void leagueWrite(FILE *f);
int leagueRead(FILE *f);
int leagueSortedId(int pos);

/* ---- ui ---- */
void game_init(void);
void game_frame(void);

#endif
