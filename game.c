#include "game.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *LNAME[2] = { "Liga Inggris", "Liga Spanyol" };
static const char *DNAME[2][2] = { { "Liga Primer", "Championship" }, { "LaLiga", "Segunda Division" } };
#include "data.inc"
static const int CUPWK[6] = { 4, 9, 14, 19, 24, 29 };
static const int EUROWK[3] = { 12, 22, 32 };
static const int NEED[NFORM][4] = { { 1, 4, 3, 3 }, { 1, 4, 4, 2 }, { 1, 3, 5, 2 }, { 1, 5, 3, 2 } };
static const char *FNAME[NFORM] = { "4-3-3", "4-4-2", "3-5-2", "5-3-2" };
static const char *SPN[3] = { "Sponsor baju", "Sponsor stadion", "Sponsor perlengkapan" };
static const int MINP[4] = { 2, 5, 4, 3 };

static const char *EURO_RIVALS[4][2] = {
  { "Bayern Munchen", "86" },
  { "Paris SG",       "85" },
  { "Inter Milan",    "84" },
  { "Juventus",       "81" }
};

const char *g_league_name(int l) { return LNAME[l & 1]; }
const char *g_div_name(int l, int d) { return DNAME[l & 1][d & 1]; }
int g_club_count(int l) { return 20 + ND2[l & 1]; }
const char *g_club_name(int l, int i) { return LG[l & 1][i].n; }
int g_club_rating(int l, int i) { return LG[l & 1][i].r; }
const char *g_grp_name(int g) { static const char *n[4] = { "GK", "DF", "MF", "FW" }; return n[g & 3]; }
const char *g_form_name(int f) { return FNAME[f % NFORM]; }
const char *g_sponsor_name(int k) { return SPN[k % 3]; }
int g_weeks(const Game *g, int d) { return 2 * (g->nd[d] - 1); }
int g_season_weeks(const Game *g) { int a = g_weeks(g, 0), b = g_weeks(g, 1); return a > b ? a : b; }

static unsigned rnd(Game *g) { unsigned x = g->seed ? g->seed : 2463534242u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; g->seed = x; return x; }
static double rndf(Game *g) { return (rnd(g) >> 8) / 16777216.0; }
static int poisson(Game *g, double l) { double L = exp(-l), p = 1; int k = 0; do { k++; p *= rndf(g); } while (p > L && k < 12); return k - 1; }

/* ---- warna & lambang klub (format 0xAABBGGRR untuk PSP) ---- */
static const unsigned int PALETTE[12] = {
  0xFF2222CC, /* merah */
  0xFFCC4411, /* biru tua */
  0xFFDD8822, /* biru langit */
  0xFF22AA22, /* hijau */
  0xFF11AAEE, /* kuning/emas */
  0xFFEEEEEE, /* putih */
  0xFF222222, /* hitam */
  0xFF882288, /* ungu */
  0xFF2266EE, /* oranye */
  0xFF662288, /* marun */
  0xFFAAAA22, /* toska */
  0xFF555555  /* abu */
};

Crest g_make_crest(const char *name, int idx) {
  Crest cr;
  unsigned h = (unsigned)idx * 2654435761u;
  const char *s = name;
  while (*s) { h = h * 31u + (unsigned char)*s++; }
  cr.c1 = PALETTE[h % 12];
  cr.c2 = PALETTE[(h / 12 + 1 + (h % 5)) % 12];
  if (cr.c2 == cr.c1) cr.c2 = 0xFFEEEEEE;
  cr.style = (unsigned char)((h >> 8) % 5);
  /* warna khas beberapa klub besar */
  if (strstr(name, "Arsenal") || strstr(name, "Liverpool") || (strstr(name, "Man") && strstr(name, "United"))) { cr.c1 = 0xFF2222CC; cr.c2 = 0xFFEEEEEE; cr.style = 4; }
  else if (strstr(name, "Barcelona")) { cr.c1 = 0xFFAA2222; cr.c2 = 0xFF2222AA; cr.style = 1; }
  else if (strstr(name, "Real Madrid")) { cr.c1 = 0xFFF5F5F5; cr.c2 = 0xFF22BBEE; cr.style = 3; }
  else if (strstr(name, "Chelsea") || strstr(name, "Inter")) { cr.c1 = 0xFFBB3311; cr.c2 = 0xFFEEEEEE; cr.style = 2; }
  else if (strstr(name, "City")) { cr.c1 = 0xFFDD9944; cr.c2 = 0xFFEEEEEE; cr.style = 0; }
  else if (strstr(name, "Atletico")) { cr.c1 = 0xFF2222CC; cr.c2 = 0xFFEEEEEE; cr.style = 1; }
  return cr;
}

/* ---- berita ---- */
void g_add_news(Game *g, unsigned char type, const char *text) {
  NewsItem *ni = &g->news[g->news_head];
  strncpy(ni->text, text, sizeof(ni->text) - 1);
  ni->text[sizeof(ni->text) - 1] = 0;
  ni->week = (short)(g->week + 1);
  ni->season = (short)g->season;
  ni->type = type;
  g->news_head = (g->news_head + 1) % MAXNEWS;
  if (g->nnews < MAXNEWS) g->nnews++;
}

const NewsItem *g_get_news(const Game *g, int rev_idx) {
  int pos;
  if (rev_idx < 0 || rev_idx >= g->nnews) return NULL;
  pos = (g->news_head - 1 - rev_idx + MAXNEWS * 2) % MAXNEWS;
  return &g->news[pos];
}

/* ---- taktik ---- */
const char *g_tac_label(int field, int val) {
  static const char *T[6][3] = {
    { "Bertahan", "Seimbang", "Menyerang" },
    { "Rendah",   "Sedang",   "Tinggi" },
    { "Lambat",   "Sedang",   "Cepat" },
    { "Pendek",   "Campuran", "Langsung" },
    { "Sempit",   "Normal",   "Lebar" },
    { "Rendah",   "Normal",   "Tinggi" }
  };
  if (field < 0 || field >= 6) return "";
  if (val < 0) val = 0;
  if (val > 2) val = 2;
  return T[field][val];
}

static void make_fixtures(Game *g, int d) {
  int n = g->nd[d], t[24], r, m, i;
  for (i = 0; i < n; i++) t[i] = g->dv[d][i];
  for (r = 0; r < n - 1; r++) {
    for (m = 0; m < n / 2; m++) {
      int a = t[m], b = t[n - 1 - m];
      if ((r + m) % 2) { int x = a; a = b; b = x; }
      g->fix[d][r][m][0] = (short)a; g->fix[d][r][m][1] = (short)b;
      g->fix[d][r + n - 1][m][0] = (short)b; g->fix[d][r + n - 1][m][1] = (short)a;
    }
    { int last = t[n - 1]; for (i = n - 1; i > 1; i--) t[i] = t[i - 1]; t[1] = last; }
  }
}

static void calc_player_wage(Player *p) {
  float w = (p->ovr > 55) ? (float)(p->ovr - 55) * 0.0045f : 0.01f;
  if (w < 0.01f) w = 0.01f;
  p->wage = w;
}

static void mk_blank(Club *c) {
  static const int cnt[4] = { 2, 6, 6, 4 };
  static const char *det[4][6] = {{"GK","GK"},{"CB","CB","LB","RB","CB","RB"},{"CM","CM","DM","AM","CM","LM"},{"ST","LW","RW","ST"}};
  int gr, j;
  c->n = 0;
  for (gr = 0; gr < 4; gr++) for (j = 0; j < cnt[gr]; j++) {
    Player *p = &c->p[c->n++];
    int o = c->rating - 8 - j;
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "(kosong) %s%d", g_grp_name(gr), j + 1);
    strncpy(p->det, det[gr][j], 3);
    p->grp = (unsigned char)gr; p->gen = 1; p->born = 2000;
    p->ovr = (unsigned char)(o < 45 ? 45 : o);
    p->pot = (unsigned char)(p->ovr + 4 > 95 ? 95 : p->ovr + 4);
    p->contract_yrs = (unsigned char)(2 + (j % 3));
    calc_player_wage(p);
  }
}

static void cup_reset(Game *g) {
  int i;
  g->cup_n = g->nc; g->cup_round = 0; g->cup_nl = 0; g->cup_state = 0;
  for (i = 0; i < g->nc; i++) g->cup_alive[i] = (short)i;
}

/* ---- kompetisi eropa ---- */
static void euro_reset(Game *g) {
  int t0[24], i, idx = 0;
  g_table(g, 0, t0);
  g->euro_round = 0; g->euro_n = 8; g->euro_nl = 0; g->euro_active = 0; g->euro_state = 0;
  /* 4 tim teratas divisi 1 + 4 raksasa Eropa */
  for (i = 0; i < 4; i++) {
    int ci = t0[i];
    if (g->week == 0 && g->season == 2026) ci = i; /* musim pertama: 4 teratas awal */
    strncpy(g->euro_teams[idx].name, g->c[ci].name, 23);
    g->euro_teams[idx].rating = g->c[ci].rating;
    g->euro_teams[idx].crest = g->c[ci].crest;
    if (ci == g->me) g->euro_active = 1;
    g->euro_alive[idx] = (short)idx;
    idx++;
  }
  for (i = 0; i < 4; i++) {
    strncpy(g->euro_teams[idx].name, EURO_RIVALS[i][0], 23);
    g->euro_teams[idx].rating = (unsigned char)atoi(EURO_RIVALS[i][1]);
    g->euro_teams[idx].crest = g_make_crest(EURO_RIVALS[i][0], 100 + i);
    g->euro_alive[idx] = (short)idx;
    idx++;
  }
}

/* ---- akademi pemain muda ---- */
void g_generate_youth(Game *g, int count) {
  static const char *FIRST[12] = { "Raka","Dito","Budi","Arif","Gilang","Luka","Hugo","Marco","Noah","Enzo","Kai","Leo" };
  static const char *LAST[12]  = { "Pratama","Saputra","Santoso","Silva","Reyes","Costa","Bauer","Rossi","Vargas","Kato","Diaz","Hadi" };
  static const char *DPOS[4][3] = { {"GK","GK","GK"}, {"CB","LB","RB"}, {"DM","CM","AM"}, {"LW","RW","ST"} };
  int i;
  for (i = 0; i < count && g->nyouth < MAXYOUTH; i++) {
    Player *y = &g->youth[g->nyouth++];
    int gr = (int)(rnd(g) % 4);
    int age = 16 + (int)(rnd(g) % 4); /* 16-19 */
    int ovr = 52 + (int)(rnd(g) % 15);
    int pot = ovr + 12 + (int)(rnd(g) % 18);
    if (pot > 96) pot = 96;
    memset(y, 0, sizeof *y);
    snprintf(y->name, sizeof(y->name), "%s %s", FIRST[rnd(g) % 12], LAST[rnd(g) % 12]);
    strcpy(y->det, DPOS[gr][rnd(g) % 3]);
    y->grp = (unsigned char)gr;
    y->ovr = (unsigned char)ovr;
    y->pot = (unsigned char)pot;
    y->born = (short)(g->season - age);
    y->contract_yrs = 3;
    calc_player_wage(y);
  }
}

int g_promote_youth(Game *g, int y_idx) {
  Club *c = &g->c[g->me];
  char nb[68];
  if (y_idx < 0 || y_idx >= g->nyouth) return 0;
  if (c->n >= MAXP) return -1;
  c->p[c->n++] = g->youth[y_idx];
  snprintf(nb, sizeof nb, "Akademi: %s (%s %d) promosi ke tim utama!", g->youth[y_idx].name, g->youth[y_idx].det, g->youth[y_idx].ovr);
  g_add_news(g, 0, nb);
  memmove(&g->youth[y_idx], &g->youth[y_idx + 1], (size_t)(g->nyouth - y_idx - 1) * sizeof(Player));
  g->nyouth--;
  return 1;
}

void g_new(Game *g, int league, int me, unsigned seed) {
  int i, d;
  memset(g, 0, sizeof *g);
  g->magic = SAVE_MAGIC; g->league = league & 1; g->me = me; g->season = 2026; g->seed = seed ? seed : 12345u; g->lastweek = -1;
  g->tac.mentality = 1; g->tac.pressing = 1; g->tac.tempo = 1; g->tac.passing = 1; g->tac.width = 1; g->tac.def_line = 1;
  g->nd[0] = 20; g->nd[1] = ND2[g->league]; g->nc = g->nd[0] + g->nd[1];
  for (i = 0; i < g->nc; i++) {
    Club *c = &g->c[i];
    strncpy(c->name, LG[g->league][i].n, 23);
    c->rating = (unsigned char)LG[g->league][i].r;
    c->div = (unsigned char)(i >= 20);
    c->crest = g_make_crest(c->name, i);
    mk_blank(c);
    g->dv[i >= 20][i >= 20 ? i - 20 : i] = (short)i;
  }
  for (d = 0; d < 2; d++) make_fixtures(g, d);
  g->budget = 15.0 + (g->c[me].rating - 60) * 1.5;
  cup_reset(g);
  euro_reset(g);
  g_generate_youth(g, 4);
  g_add_news(g, 0, "Musim 2026 dimulai! Selamat melatih di Bos Bola v3.");
}

/* ---- pemain: nilai & gaji ---- */
double g_value(const Game *g, const Player *p) {
  double v = (p->ovr - 50) * (p->ovr - 50) * 0.04; int age = g->season - p->born;
  if (p->ovr <= 50) v = 0.2;
  if (age <= 23) v *= 1.3; else if (age >= 32) v *= 0.5; else if (age >= 30) v *= 0.8;
  return v < 0.2 ? 0.2 : v;
}
double g_wage(const Club *c) {
  double s = 0; int j;
  for (j = 0; j < c->n; j++) s += c->p[j].wage;
  return s;
}

static void fold(const char *in, char *out, int cap) {
  static const char *LO = "aaaaaaaceeeeiiiidnooooo?ouuuuyty", *UP = "AAAAAAACEEEEIIIIDNOOOOO?OUUUUYTs";
  int o = 0;
  while (*in && o < cap - 1) {
    unsigned char c = (unsigned char)*in++;
    if (c < 0x80) { if (c >= 32 || c == '\t') out[o++] = (char)c; }
    else if (c == 0xC3 && *in) { unsigned char d = (unsigned char)*in++; out[o++] = d >= 0xA0 ? LO[d - 0xA0] : d >= 0x80 ? UP[d - 0x80] : '?'; }
    else if ((c == 0xC4 || c == 0xC5) && *in) { unsigned char d = (unsigned char)*in++; out[o++] = c == 0xC5 && (d == 0xA1 || d == 0xA0) ? (d == 0xA1 ? 's' : 'S') : c == 0xC5 && (d == 0xBE || d == 0xBD) ? (d == 0xBE ? 'z' : 'Z') : c == 0xC4 && (d == 0x8D || d == 0x87) ? 'c' : '?'; }
    else if (c >= 0xC0) { while (((unsigned char)*in & 0xC0) == 0x80) in++; out[o++] = '?'; }
  }
  out[o] = 0;
}
static int ieq(const char *a, const char *b) { for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0; return *a == *b; }
static int pos_group(const char *s, char det[4]) {
  static const struct { const char *p; int g; } M[] = {{"GK",0},{"CB",1},{"LB",1},{"RB",1},{"LWB",1},{"RWB",1},{"DF",1},{"DM",2},{"CM",2},{"AM",2},{"LM",2},{"RM",2},{"MF",2},{"LW",3},{"RW",3},{"ST",3},{"CF",3},{"SS",3},{"FW",3}};
  unsigned i;
  for (i = 0; i < sizeof M / sizeof M[0]; i++) if (ieq(s, M[i].p)) {
    const char *d = ieq(s, "CF") ? "ST" : s;
    if (!strcmp(d, "DF")) d = "CB"; else if (!strcmp(d, "MF")) d = "CM"; else if (!strcmp(d, "FW")) d = "ST";
    { int k; for (k = 0; k < 3 && d[k]; k++) det[k] = (char)toupper((unsigned char)d[k]); det[k] = 0; }
    return M[i].g;
  }
  return -1;
}

static void trim_gen(Club *c) {
  int gr, j;
  for (gr = 0; gr < 4; gr++) { int real = 0, keep, seen = 0;
    for (j = 0; j < c->n; j++) if (c->p[j].grp == gr && !c->p[j].gen) real++;
    keep = MINP[gr] - real; if (keep < 0) keep = 0;
    for (j = 0; j < c->n; ) { if (c->p[j].grp == gr && c->p[j].gen && ++seen > keep) { memmove(&c->p[j], &c->p[j + 1], (size_t)(c->n - j - 1) * sizeof(Player)); c->n--; } else j++; }
  }
}

int g_import(Game *g, const char *text, int *skipped) {
  char line[256], buf[256], *f[7];
  const char *p = text;
  int ok = 0, bad = 0, ci;
  while (*p) {
    int n = 0, k;
    while (*p && *p != '\n' && n < 255) line[n++] = *p++;
    while (*p && *p != '\n') p++;
    if (*p == '\n') p++;
    line[n] = 0;
    fold(line, buf, sizeof buf);
    { char *q = buf; int nf = 0; for (k = 0; k < 7; k++) f[k] = (char *)"";
      f[nf++] = q;
      for (; *q && nf < 7; q++) if (*q == ',' || *q == ';' || *q == '\t') { *q = 0; f[nf++] = q + 1; }
      for (k = 0; k < 7; k++) { char *s = f[k]; while (*s == ' ') s++; f[k] = s; { char *e = s + strlen(s); while (e > s && (e[-1] == ' ' || e[-1] == '\r')) *--e = 0; } }
    }
    if (!f[0][0] || ieq(f[0], "nama")) continue;
    { int grp, ci2 = -1, ovr = atoi(f[2]), born = atoi(f[3]); char det[4] = {0};
      grp = pos_group(f[1], det);
      for (k = 0; k < g->nc; k++) if (ieq(f[4], g->c[k].name)) ci2 = k;
      if (grp < 0 || ovr < 40 || ovr > 99) { bad++; continue; }
      if (ci2 < 0) {
        if (!f[4][0] || g->nmk >= MAXMK) { bad++; continue; }
        { Player *pl = &g->mk[g->nmk++]; memset(pl, 0, sizeof *pl); strncpy(pl->name, f[0], 23); strcpy(pl->det, det);
          pl->grp = (unsigned char)grp; pl->ovr = (unsigned char)ovr; pl->pot = (unsigned char)(ovr + 5 > 98 ? 98 : ovr + 5);
          pl->born = (short)(born > 1970 ? born : 2000); pl->contract_yrs = 3; calc_player_wage(pl); }
        ok++; continue;
      }
      { Club *c = &g->c[ci2]; int j, slot = -1, same = -1;
        for (j = 0; j < c->n; j++) if (ieq(c->p[j].name, f[0])) same = j;
        if (same >= 0) slot = same;
        else { int low = 999; for (j = 0; j < c->n; j++) if (c->p[j].gen && c->p[j].grp == grp && c->p[j].ovr < low) { low = c->p[j].ovr; slot = j; } }
        if (slot < 0) { if (c->n >= MAXP) { bad++; continue; } slot = c->n++; }
        { Player *pl = &c->p[slot]; memset(pl, 0, sizeof *pl); strncpy(pl->name, f[0], 23); strcpy(pl->det, det);
          pl->grp = (unsigned char)grp; pl->ovr = (unsigned char)ovr; pl->pot = (unsigned char)(ovr + 5 > 98 ? 98 : ovr + 5);
          pl->born = (short)(born > 1970 ? born : 2000); pl->contract_yrs = 3; calc_player_wage(pl); }
        ok++;
      }
    }
  }
  for (ci = 0; ci < g->nc; ci++) trim_gen(&g->c[ci]);
  if (skipped) *skipped = bad;
  return ok;
}

/* ---- susunan manual & otomatis ---- */
int g_toggle_starter(Game *g, int idx) {
  Club *c = &g->c[g->me];
  int i, cnt = 0;
  if (idx < 0 || idx >= c->n) return 0;
  if (c->p[idx].starter) { c->p[idx].starter = 0; return 1; }
  for (i = 0; i < c->n; i++) if (c->p[i].starter) cnt++;
  if (cnt >= 11) return -1;
  c->p[idx].starter = 1;
  return 1;
}

static int avail(const Player *p) { return p->inj_wks == 0 && p->susp_wks == 0; }

int g_xi(const Club *c, int form, int out[11]) {
  const int *need = NEED[form % NFORM];
  int n = 0, gr, k, j;
  /* 1. Masukkan pemain pilihan manual (starter=1) yang tersedia */
  for (j = 0; j < c->n && n < 11; j++) {
    if (c->p[j].starter && avail(&c->p[j])) out[n++] = j;
  }
  /* 2. Lengkapi sisanya berdasarkan formasi & rating tertinggi */
  for (gr = 0; gr < 4 && n < 11; gr++) {
    int have = 0;
    for (k = 0; k < n; k++) if (c->p[out[k]].grp == gr) have++;
    for (k = have; k < need[gr] && n < 11; k++) {
      int best = -1;
      for (j = 0; j < c->n; j++) {
        int u = 0, m;
        if (c->p[j].grp != gr || !avail(&c->p[j])) continue;
        for (m = 0; m < n; m++) if (out[m] == j) u = 1;
        if (!u && (best < 0 || c->p[j].ovr > c->p[best].ovr)) best = j;
      }
      if (best >= 0) out[n++] = best;
    }
  }
  /* 3. Fallback darurat jika ada cedera/skorsing massal */
  for (j = 0; j < c->n && n < 11; j++) {
    int u = 0, m;
    for (m = 0; m < n; m++) if (out[m] == j) u = 1;
    if (!u) out[n++] = j;
  }
  return n;
}

static void strength(const Game *g, int ci, double *att, double *def) {
  const Club *c = &g->c[ci];
  int xi[11], n = g_xi(c, ci == g->me ? g->form : 0, xi), j;
  double s[4] = {0, 0, 0, 0}; int k[4] = {0, 0, 0, 0};
  for (j = 0; j < n; j++) { s[c->p[xi[j]].grp] += c->p[xi[j]].ovr; k[c->p[xi[j]].grp]++; }
  for (j = 0; j < 4; j++) s[j] = k[j] ? s[j] / k[j] : 40;
  *att = 0.6 * s[G_FW] + 0.4 * s[G_MF];
  *def = 0.3 * s[G_GK] + 0.5 * s[G_DF] + 0.2 * s[G_MF];
  /* Pengaruh taktik rinci untuk klub pemain */
  if (ci == g->me) {
    if (g->tac.mentality == 0) { *att -= 3.0; *def += 3.5; }
    else if (g->tac.mentality == 2) { *att += 3.5; *def -= 2.5; }
    if (g->tac.pressing == 2) { *def += 1.5; *att += 1.0; }
    else if (g->tac.pressing == 0) { *def += 0.5; }
    if (g->tac.tempo == 2) { *att += 1.2; *def -= 0.8; }
    if (g->tac.passing == 2 && g->tac.width == 2) *att += 1.0;
    if (g->tac.def_line == 2) { *att += 1.0; *def -= 1.2; }
    else if (g->tac.def_line == 0) { *def += 1.5; *att -= 1.0; }
  }
}

static void score_and_events(Game *g, int ci, int goals) {
  Club *c = &g->c[ci]; int xi[11], n = g_xi(c, ci == g->me ? g->form : 0, xi), j;
  static const double w[4] = { 0, 0.7, 2.0, 5.0 };
  char nb[68];
  for (j = 0; j < n; j++) c->p[xi[j]].apps++;
  while (goals-- > 0 && n > 0) {
    double tot = 0, r; for (j = 0; j < n; j++) tot += w[c->p[xi[j]].grp] * c->p[xi[j]].ovr / 70.0;
    r = rndf(g) * tot;
    for (j = 0; j < n; j++) { r -= w[c->p[xi[j]].grp] * c->p[xi[j]].ovr / 70.0; if (r <= 0) break; }
    if (j >= n) j = n - 1;
    c->p[xi[j]].goals++;
  }
  /* Peluang cedera & kartu */
  if (n > 0) {
    double inj_p = (ci == g->me && g->tac.pressing == 2) ? 0.08 : 0.04;
    double card_p = (ci == g->me && g->tac.pressing == 2) ? 0.25 : 0.14;
    if (rndf(g) < inj_p) {
      int pi = xi[rnd(g) % n];
      if (!c->p[pi].inj_wks && !c->p[pi].gen) {
        c->p[pi].inj_wks = (unsigned char)(1 + (rnd(g) % 4));
        if (ci == g->me) {
          snprintf(nb, sizeof nb, "Cedera: %s absen %d pekan.", c->p[pi].name, c->p[pi].inj_wks);
          g_add_news(g, 3, nb);
        }
      }
    }
    if (rndf(g) < card_p) {
      int pi = xi[rnd(g) % n];
      if (!c->p[pi].gen) {
        if (rndf(g) < 0.08) {
          c->p[pi].susp_wks = 2;
          if (ci == g->me) {
            snprintf(nb, sizeof nb, "Kartu merah: %s skorsing 2 pekan!", c->p[pi].name);
            g_add_news(g, 3, nb);
          }
        } else {
          c->p[pi].yc++;
          if (c->p[pi].yc >= 5) {
            c->p[pi].yc = 0; c->p[pi].susp_wks = 1;
            if (ci == g->me) {
              snprintf(nb, sizeof nb, "Akumulasi 5 kuning: %s absen 1 pekan.", c->p[pi].name);
              g_add_news(g, 3, nb);
            }
          }
        }
      }
    }
  }
}

static void sim_goals(Game *g, int h, int a, int *hg, int *ag) {
  double ah, dh, aa, da, lh, la;
  strength(g, h, &ah, &dh); strength(g, a, &aa, &da);
  lh = 1.45 * exp((ah - da) / 28.0); la = 1.15 * exp((aa - dh) / 28.0);
  lh = lh < 0.15 ? 0.15 : lh > 4.5 ? 4.5 : lh;
  la = la < 0.15 ? 0.15 : la > 4.5 ? 4.5 : la;
  *hg = poisson(g, lh); *ag = poisson(g, la);
}

static void play(Game *g, int h, int a, Res *out) {
  Club *H = &g->c[h], *A = &g->c[a]; int hg, ag;
  sim_goals(g, h, a, &hg, &ag);
  H->pl++; A->pl++; H->gf += hg; H->ga += ag; A->gf += ag; A->ga += hg;
  if (hg > ag) { H->w++; A->l++; H->pts += 3; } else if (hg < ag) { A->w++; H->l++; A->pts += 3; } else { H->d++; A->d++; H->pts++; A->pts++; }
  score_and_events(g, h, hg); score_and_events(g, a, ag);
  out->h = (short)h; out->a = (short)a; out->hg = (short)hg; out->ag = (short)ag;
  if (h == g->me || a == g->me) {
    char nb[68];
    snprintf(nb, sizeof nb, "Hasil: %s %d-%d %s", H->name, hg, ag, A->name);
    g_add_news(g, 1, nb);
  }
}

/* ---- piala domestik ---- */
static int cup_match(Game *g, int h, int a, Res *r) {
  int hg, ag; double ah, dh, aa, da;
  sim_goals(g, h, a, &hg, &ag);
  r->h = (short)h; r->a = (short)a; r->hg = (short)hg; r->ag = (short)ag;
  if (hg != ag) return hg > ag ? h : a;
  strength(g, h, &ah, &dh); strength(g, a, &aa, &da);
  return rndf(g) < (ah + dh) / (ah + dh + aa + da) ? h : a;
}
static void cup_round(Game *g) {
  short pool[MAXC]; int n = g->cup_n, i, play_n, keep = 0; short next[MAXC];
  for (i = 0; i < n; i++) pool[i] = g->cup_alive[i];
  for (i = n - 1; i > 0; i--) { int j = (int)(rnd(g) % (unsigned)(i + 1)); short t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  play_n = n > 32 ? 2 * (n - 32) : n;
  g->cup_nl = 0;
  for (i = play_n; i < n; i++) next[keep++] = pool[i];
  for (i = 0; i + 1 < play_n; i += 2) {
    Res r; int w = cup_match(g, pool[i], pool[i + 1], &r);
    if (g->cup_nl < 16) g->cup_last[g->cup_nl++] = r;
    next[keep++] = (short)w;
    if (pool[i] == g->me || pool[i + 1] == g->me) {
      if (w != g->me) { g->cup_state = 1; g_add_news(g, 5, "Klubmu tersingkir dari Piala Domestik."); }
      else if (n == 2) { g->cup_state = 2; g_add_news(g, 5, "JUARA! Klubmu memenangkan Piala Domestik!"); }
      if (w == g->me) g->budget += n == 2 ? 6.0 : 0.8;
    }
  }
  for (i = 0; i < keep; i++) g->cup_alive[i] = next[i];
  g->cup_n = keep; g->cup_round++;
}

static void euro_play_round(Game *g) {
  int i, keep = 0; short next[8];
  if (g->euro_round >= 3 || g->euro_n < 2) return;
  g->euro_nl = 0;
  for (i = 0; i + 1 < g->euro_n; i += 2) {
    int a = g->euro_alive[i], b = g->euro_alive[i + 1];
    double la = 1.4 * exp((g->euro_teams[a].rating - g->euro_teams[b].rating) / 22.0);
    double lb = 1.2 * exp((g->euro_teams[b].rating - g->euro_teams[a].rating) / 22.0);
    int ga = poisson(g, la < 0.2 ? 0.2 : la > 4.0 ? 4.0 : la);
    int gb = poisson(g, lb < 0.2 ? 0.2 : lb > 4.0 ? 4.0 : lb);
    int w = (ga > gb) ? a : (gb > ga) ? b : (rndf(g) < 0.5 ? a : b);
    Res r; r.h = (short)a; r.a = (short)b; r.hg = (short)ga; r.ag = (short)gb;
    if (g->euro_nl < 4) g->euro_last[g->euro_nl++] = r;
    next[keep++] = (short)w;
    if (strcmp(g->euro_teams[a].name, g->c[g->me].name) == 0 || strcmp(g->euro_teams[b].name, g->c[g->me].name) == 0) {
      if (w == a ? strcmp(g->euro_teams[a].name, g->c[g->me].name) == 0 : strcmp(g->euro_teams[b].name, g->c[g->me].name) == 0) {
        g->budget += (g->euro_n == 2) ? 15.0 : 3.0;
        if (g->euro_n == 2) { g->euro_state = 2; g_add_news(g, 4, "SEJARAH! Klubmu JUARA Kompetisi Eropa!"); }
        else g_add_news(g, 4, "Eropa: Klubmu lolos ke babak berikutnya!");
      } else {
        g->euro_state = 1; g_add_news(g, 4, "Eropa: Klubmu tersingkir dari turnamen.");
      }
    }
  }
  for (i = 0; i < keep; i++) g->euro_alive[i] = next[i];
  g->euro_n = keep; g->euro_round++;
}

const char *g_cup_status(const Game *g) {
  static const char *rn[6] = { "babak pendahuluan", "32 besar", "16 besar", "perempat final", "semifinal", "final" };
  if (g->cup_state == 1) return "Tersingkir";
  if (g->cup_state == 2) return "JUARA PIALA!";
  return g->cup_round < 6 ? rn[g->cup_round] : "selesai";
}

const char *g_euro_status(const Game *g) {
  static const char *rn[4] = { "Perempat Final", "Semifinal", "Final", "Selesai" };
  if (!g->euro_active) return "Tidak lolos";
  if (g->euro_state == 1) return "Tersingkir";
  if (g->euro_state == 2) return "JUARA EROPA!";
  return g->euro_round < 4 ? rn[g->euro_round] : "Selesai";
}

void g_play_week(Game *g) {
  int d, m, i, j, w = g->week;
  if (w >= g_season_weeks(g)) return;
  /* Kurangi cedera dan skorsing */
  for (i = 0; i < g->nc; i++) {
    for (j = 0; j < g->c[i].n; j++) {
      if (g->c[i].p[j].inj_wks > 0) g->c[i].p[j].inj_wks--;
      if (g->c[i].p[j].susp_wks > 0) g->c[i].p[j].susp_wks--;
    }
  }
  for (d = 0; d < 2; d++) {
    if (w >= g_weeks(g, d)) continue;
    for (m = 0; m < g->nd[d] / 2; m++) play(g, g->fix[d][w][m][0], g->fix[d][w][m][1], &g->last[d][m]);
  }
  { Club *me = &g->c[g->me]; int md = me->div;
    if (w < g_weeks(g, md)) {
      int home = 0; for (m = 0; m < g->nd[md] / 2; m++) if (g->fix[md][w][m][0] == g->me) home = 1;
      g->budget += 0.02 * (me->rating - 35) + (home ? 0.015 * (me->rating - 30) : 0.0) - g_wage(me);
    } }
  if (w == CUPWK[g->cup_round < 6 ? g->cup_round : 5] && g->cup_round < 6 && g->cup_n > 1) cup_round(g);
  if (g->euro_round < 3 && w == EUROWK[g->euro_round]) euro_play_round(g);
  g->lastweek = w; g->week++;
}

void g_table(const Game *g, int d, int idx[24]) {
  int i, j, n = g->nd[d];
  for (i = 0; i < n; i++) idx[i] = g->dv[d][i];
  for (i = 1; i < n; i++) { int v = idx[i]; j = i - 1;
    while (j >= 0) { const Club *x = &g->c[idx[j]], *y = &g->c[v];
      int sx = x->pts * 10000 + (x->gf - x->ga + 500) * 10 + x->gf / 100, sy = y->pts * 10000 + (y->gf - y->ga + 500) * 10 + y->gf / 100;
      if (sx >= sy) break;
      idx[j + 1] = idx[j]; j--; }
    idx[j + 1] = v; }
}
int g_finished(const Game *g) { return g->week >= g_season_weeks(g); }

void g_next_season(Game *g) {
  int t0[24], t1[24], i, j, d, k;
  g_table(g, 0, t0); g_table(g, 1, t1);

  /* Catat Hall of Fame */
  if (g->nhof < MAXHOF) {
    HofEntry *h = &g->hof[g->nhof++];
    int best_g = -1, my_pos = 1, md = g->c[g->me].div;
    int tme[24]; g_table(g, md, tme);
    for (i = 0; i < g->nd[md]; i++) if (tme[i] == g->me) my_pos = i + 1;
    h->season = (short)g->season;
    strncpy(h->div1_champ, g->c[t0[0]].name, 23);
    strncpy(h->cup_champ, g->c[g->cup_alive[0]].name, 23);
    strncpy(h->euro_champ, g->euro_teams[g->euro_alive[0]].name, 23);
    strcpy(h->top_scorer, "-"); h->top_goals = 0;
    for (i = 0; i < g->nc; i++) for (j = 0; j < g->c[i].n; j++) {
      if (g->c[i].p[j].goals > best_g) {
        best_g = g->c[i].p[j].goals;
        strncpy(h->top_scorer, g->c[i].p[j].name, 23);
        h->top_goals = (short)best_g;
      }
    }
    h->my_pos = (short)my_pos;
  }

  /* Promosi / degradasi */
  for (k = 0; k < 3; k++) {
    int down = t0[g->nd[0] - 1 - k], up = t1[k];
    for (i = 0; i < g->nd[0]; i++) if (g->dv[0][i] == down) g->dv[0][i] = (short)up;
    for (i = 0; i < g->nd[1]; i++) if (g->dv[1][i] == up) g->dv[1][i] = (short)down;
  }
  for (d = 0; d < 2; d++) for (i = 0; i < g->nd[d]; i++) g->c[g->dv[d][i]].div = (unsigned char)d;

  g->season++; g->week = 0; g->lastweek = -1; g->spon = 0;
  for (i = 0; i < g->nc; i++) {
    Club *c = &g->c[i]; c->pts = c->pl = c->w = c->d = c->l = c->gf = c->ga = 0;
    for (j = 0; j < c->n; j++) {
      Player *p = &c->p[j];
      int age = g->season - p->born;
      p->goals = 0; p->apps = 0; p->yc = 0; p->inj_wks = 0; p->susp_wks = 0;
      if (p->contract_yrs > 1) p->contract_yrs--;
      /* Perkembangan pemain muda / penurunan usia tua */
      if (!p->gen && age <= 22 && p->ovr < p->pot) p->ovr++;
      else if (!p->gen && age >= 33 && p->ovr > 48) p->ovr--;
      calc_player_wage(p);
    }
  }
  for (d = 0; d < 2; d++) make_fixtures(g, d);
  cup_reset(g);
  euro_reset(g);
  g_generate_youth(g, 3);
  { char nb[68]; snprintf(nb, sizeof nb, "Musim %d dimulai! Akademi menambah bakat baru.", g->season); g_add_news(g, 0, nb); }
}

/* ---- transfer, negosiasi & kontrak ---- */
int g_buy(Game *g, int k) {
  char r[64];
  return g_negotiate_buy(g, k, 1.1, r, sizeof r);
}

int g_negotiate_buy(Game *g, int k, double offer_mult, char *reply, int rcap) {
  Club *c = &g->c[g->me]; Player p; double base, price, chance;
  if (k < 0 || k >= g->nmk) { snprintf(reply, rcap, "Pemain tidak ditemukan."); return 0; }
  p = g->mk[k]; base = g_value(g, &p); price = base * offer_mult;
  if (g->budget < price) { snprintf(reply, rcap, "Kas tidak cukup (butuh %.1f jt).", price); return -1; }
  if (c->n >= MAXP) { snprintf(reply, rcap, "Skuad penuh (maks %d).", MAXP); return -2; }
  chance = (offer_mult - 0.78) / 0.35; /* 0.8 -> ~6%, 1.0 -> ~63%, 1.1+ -> ~91%+ */
  if (offer_mult >= 1.1) chance = 1.0;
  if (chance < 0.05) chance = 0.05;
  if (rndf(g) > chance) {
    snprintf(reply, rcap, "Tawaran ditolak! Minta min %.1f jt.", base * 1.1);
    return -3;
  }
  g->budget -= price;
  p.contract_yrs = 3;
  calc_player_wage(&p);
  c->p[c->n++] = p;
  { char nb[68]; snprintf(nb, sizeof nb, "Transfer: %s bergabung (%.1f jt).", p.name, price); g_add_news(g, 2, nb); }
  memmove(&g->mk[k], &g->mk[k + 1], (size_t)(g->nmk - k - 1) * sizeof(Player)); g->nmk--;
  trim_gen(c);
  snprintf(reply, rcap, "Diterima! %s masuk skuad.", p.name);
  return 1;
}

int g_sell(Game *g, int k) {
  Club *c = &g->c[g->me]; Player p; int j, cnt = 0; double val;
  if (k < 0 || k >= c->n || c->p[k].gen) return 0;
  if (c->n <= 15 || g->nmk >= MAXMK) return -1;
  for (j = 0; j < c->n; j++) if (c->p[j].grp == c->p[k].grp) cnt++;
  if (cnt <= MINP[c->p[k].grp]) return -2;
  p = c->p[k]; val = g_value(g, &p) * 0.8;
  g->budget += val;
  { char nb[68]; snprintf(nb, sizeof nb, "Transfer: %s dijual (%.1f jt).", p.name, val); g_add_news(g, 2, nb); }
  memmove(&c->p[k], &c->p[k + 1], (size_t)(c->n - k - 1) * sizeof(Player)); c->n--;
  g->mk[g->nmk++] = p;
  return 1;
}

int g_renew_contract(Game *g, int k, int years, double wage_mult, char *reply, int rcap) {
  Club *c = &g->c[g->me]; Player *p;
  if (k < 0 || k >= c->n || c->p[k].gen) { snprintf(reply, rcap, "Tidak bisa diperpanjang."); return 0; }
  p = &c->p[k];
  if (wage_mult < 0.95 && rndf(g) > 0.35) { snprintf(reply, rcap, "Agen menolak tawaran gaji."); return -1; }
  p->contract_yrs = (unsigned char)(years > 5 ? 5 : years < 1 ? 1 : years);
  p->wage = (float)(p->wage * wage_mult);
  if (p->wage < 0.01f) p->wage = 0.01f;
  snprintf(reply, rcap, "Kontrak %s: %d thn, %.2f jt/mgg.", p->name, p->contract_yrs, p->wage);
  return 1;
}

double g_sponsor_offer(const Game *g, int k) { static const double f[3] = { 0.35, 0.25, 0.15 }; return (g->c[g->me].rating - 40) * f[k % 3]; }
int g_sponsor(Game *g, int k, double *amount) {
  if (g->spon & (1 << k)) return 0;
  *amount = g_sponsor_offer(g, k); g->budget += *amount; g->spon |= 1 << k; return 1;
}

int g_save(const Game *g, const char *path) { FILE *f = fopen(path, "wb"); size_t n; if (!f) return 0; n = fwrite(g, sizeof *g, 1, f); fclose(f); return n == 1; }
int g_load(Game *g, const char *path) {
  FILE *f = fopen(path, "rb"); size_t n; Game *t; if (!f) return 0;
  t = (Game *)malloc(sizeof *t); if (!t) { fclose(f); return 0; }
  n = fread(t, sizeof *t, 1, f); fclose(f);
  if (n == 1 && t->magic == SAVE_MAGIC) { memcpy(g, t, sizeof *g); free(t); return 1; }
  free(t); return 0;
}
