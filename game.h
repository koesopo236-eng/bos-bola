#ifndef GAME_H
#define GAME_H

#define MAXC 44
#define MAXP 34
#define MAXW 46
#define MAXMK 250
#define MAXYOUTH 12
#define MAXNEWS 24
#define MAXHOF 20
#define NFORM 4
#define SAVE_MAGIC 0x42423033 /* BB03: versi 3 */

enum { G_GK, G_DF, G_MF, G_FW };

typedef struct {
  unsigned int c1, c2;   /* warna primer & sekunder (0xAABBGGRR untuk PSP) */
  unsigned char style;   /* 0=polos, 1=garis vertikal, 2=belah dua, 3=salib, 4=strip tengah */
} Crest;

typedef struct {
  char name[24];
  char det[4];
  unsigned char grp, ovr, pot, gen;
  unsigned char contract_yrs; /* sisa tahun kontrak */
  unsigned char inj_wks;      /* sisa pekan cedera */
  unsigned char yc;           /* akumulasi kartu kuning */
  unsigned char susp_wks;     /* sisa pekan skorsing */
  unsigned char starter;      /* 1 = pilihan manual starter */
  short born, goals, apps;
  float wage;                 /* gaji per pekan (juta) */
} Player;

typedef struct {
  char name[24];
  unsigned char rating, n, div;
  short pts, pl, w, d, l, gf, ga;
  Crest crest;
  Player p[MAXP];
} Club;

typedef struct {
  short h, a, hg, ag;
} Res;

typedef struct {
  unsigned char mentality; /* 0=Bertahan, 1=Seimbang, 2=Menyerang */
  unsigned char pressing;  /* 0=Rendah, 1=Sedang, 2=Tinggi */
  unsigned char tempo;     /* 0=Lambat, 1=Sedang, 2=Cepat */
  unsigned char passing;   /* 0=Pendek, 1=Campuran, 2=Langsung */
  unsigned char width;     /* 0=Sempit, 1=Normal, 2=Lebar */
  unsigned char def_line;  /* 0=Rendah, 1=Normal, 2=Tinggi */
} Tactics;

typedef struct {
  char text[68];
  short week, season;
  unsigned char type; /* 0=info, 1=laga, 2=transfer, 3=cedera/kartu, 4=eropa, 5=juara */
} NewsItem;

typedef struct {
  short season;
  char div1_champ[24];
  char cup_champ[24];
  char euro_champ[24];
  char top_scorer[24];
  short top_goals;
  short my_pos;
} HofEntry;

typedef struct {
  char name[24];
  unsigned char rating;
  Crest crest;
} EuroClub;

typedef struct {
  int magic, league, me, season, week, form, spon, lastweek;
  unsigned seed;
  double budget;
  Tactics tac;
  int nc, nd[2];
  short dv[2][24];
  short fix[2][MAXW][12][2];
  Res last[2][12];

  /* Piala Domestik */
  short cup_alive[MAXC];
  int cup_n, cup_round, cup_nl, cup_state;
  Res cup_last[16];

  /* Kompetisi Eropa (8 tim: 4 wakil liga ini + 4 raksasa Eropa lain) */
  int euro_active;       /* 1 jika klub pemain ikut */
  int euro_round;        /* 0=QF, 1=SF, 2=Final, 3=selesai */
  int euro_state;        /* 0=aktif, 1=tersingkir, 2=juara */
  int euro_n;
  short euro_alive[8];   /* index 0..7 ke euro_teams */
  EuroClub euro_teams[8];
  int euro_nl;
  Res euro_last[4];

  /* Akademi Pemain Muda */
  int nyouth;
  Player youth[MAXYOUTH];

  /* Berita */
  int nnews, news_head;
  NewsItem news[MAXNEWS];

  /* Hall of Fame */
  int nhof;
  HofEntry hof[MAXHOF];

  /* Pasar Transfer */
  int nmk;
  Player mk[MAXMK];

  Club c[MAXC];
} Game;

/* Info dasar */
void g_new(Game *g, int league, int me, unsigned seed);
const char *g_league_name(int league);
int g_club_count(int league);
const char *g_club_name(int league, int i);
int g_club_rating(int league, int i);
const char *g_div_name(int league, int d);
const char *g_grp_name(int grp);
const char *g_form_name(int f);
const char *g_sponsor_name(int k);
const char *g_cup_status(const Game *g);
const char *g_euro_status(const Game *g);

/* Impor & simulasi */
int g_import(Game *g, const char *text, int *skipped);
void g_play_week(Game *g);
int g_weeks(const Game *g, int d);
int g_season_weeks(const Game *g);
void g_table(const Game *g, int d, int idx[24]);
int g_xi(const Club *c, int form, int out[11]);
int g_finished(const Game *g);
void g_next_season(Game *g);

/* Taktik & susunan manual */
const char *g_tac_label(int field, int val);
int g_toggle_starter(Game *g, int player_idx);

/* Nilai, kontrak, transfer & negosiasi */
double g_value(const Game *g, const Player *p);
double g_wage(const Club *c);
int g_buy(Game *g, int mk_index);
int g_negotiate_buy(Game *g, int mk_index, double offer_mult, char *reply, int rcap);
int g_sell(Game *g, int player_index);
int g_renew_contract(Game *g, int player_index, int years, double wage_mult, char *reply, int rcap);

/* Akademi pemain muda */
void g_generate_youth(Game *g, int count);
int g_promote_youth(Game *g, int y_idx);

/* Sponsor */
int g_sponsor(Game *g, int k, double *amount);
double g_sponsor_offer(const Game *g, int k);

/* Berita */
void g_add_news(Game *g, unsigned char type, const char *text);
const NewsItem *g_get_news(const Game *g, int rev_idx);

/* Simpan / muat */
int g_save(const Game *g, const char *path);
int g_load(Game *g, const char *path);

/* Warna & lambang */
Crest g_make_crest(const char *name, int idx);

#endif
