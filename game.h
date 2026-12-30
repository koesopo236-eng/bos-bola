#ifndef GAME_H
#define GAME_H
#define MAXC 44
#define MAXP 34
#define MAXW 46
#define MAXMK 250
#define NFORM 4
#define SAVE_MAGIC 0x42423034
#define NNEWS 14
#define NHOF 30
enum { G_GK, G_DF, G_MF, G_FW };
typedef struct { char name[24]; char det[4]; unsigned char grp, ovr, gen; short born, goals; signed char ct, inj, ban, yel; unsigned char owner; signed char pin; } Player;
typedef struct { char name[24]; unsigned char rating, n, div; short pts, pl, w, d, l, gf, ga; double cash; Player p[MAXP]; } Club;
typedef struct { short h, a, hg, ag; } Res;
typedef struct { short buyer; char name[24]; float fee; } Offer;
typedef struct { short season, champ0, champ1, cup, mydiv, mypos; } Hof;
typedef struct {
  int magic, league, me, season, week, form, spon, lastweek;
  unsigned seed;
  double budget;
  int nc, nd[2];
  short dv[2][24];
  short fix[2][MAXW][12][2];
  Res last[2][12];
  short cup_alive[MAXC]; int cup_n, cup_round, cup_nl, cup_state; Res cup_last[16];
  int nmk; Player mk[MAXMK];
  int tact, nnews, nhof, acad, manual, noff;
  Offer off[4];
  char news[NNEWS][64];
  Hof hof[NHOF];
  Club c[MAXC];
} Game;

void g_new(Game *g, int league, int me, unsigned seed);
const char *g_league_name(int league);
int g_club_count(int league);
const char *g_club_name(int league, int i);
int g_club_rating(int league, int i);
const char *g_div_name(int league, int d);
int g_import(Game *g, const char *text, int *skipped);
void g_play_week(Game *g);
int g_weeks(const Game *g, int d);
int g_season_weeks(const Game *g);
void g_table(const Game *g, int d, int idx[24]);
int g_xi(const Club *c, int form, int out[11]);
int g_xi_ex(const Club *c, int form, int manual, int out[11]);
int g_pin(Game *g, int player_index);
int g_loan_list(const Game *g, int out[][2], int max);
int g_loan_in(Game *g, int club, int pidx, double *fee);
int g_loan_out(Game *g, int pidx, double *fee);
int g_offer_accept(Game *g, int k);
void g_offer_reject(Game *g, int k);
int g_loaned_in(const Game *g);
const char *g_form_name(int f);
int g_form_need(int f, int grp);
int g_finished(const Game *g);
void g_next_season(Game *g);
int g_save(const Game *g, const char *path);
int g_load(Game *g, const char *path);
const char *g_grp_name(int grp);
double g_value(const Game *g, const Player *p);
int g_buy(Game *g, int mk_index);
int g_buy_offer(Game *g, int mk_index, int pct);
int g_renew(Game *g, int player_index, double *cost);
const char *g_tact_name(int t);
void g_news(Game *g, const char *fmt, ...);
int g_sell(Game *g, int player_index);
int g_sponsor(Game *g, int k, double *amount);
double g_sponsor_offer(const Game *g, int k);
const char *g_sponsor_name(int k);
double g_wage(const Club *c);
const char *g_cup_status(const Game *g);
#endif
