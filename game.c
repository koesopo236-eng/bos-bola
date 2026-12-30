#include "game.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

static const char *LNAME[2] = { "Liga Inggris", "Liga Spanyol" };
static const char *DNAME[2][2] = { { "Liga Primer", "Championship" }, { "LaLiga", "Segunda Division" } };
#include "data.inc"
static const int CUPWK[6] = { 4, 9, 14, 19, 24, 29 };
static const int NEED[NFORM][4] = { { 1, 4, 3, 3 }, { 1, 4, 4, 2 }, { 1, 3, 5, 2 }, { 1, 5, 3, 2 } };
static const char *FNAME[NFORM] = { "4-3-3", "4-4-2", "3-5-2", "5-3-2" };
static const char *SPN[3] = { "Sponsor baju", "Sponsor stadion", "Sponsor perlengkapan" };
static const int MINP[4] = { 2, 5, 4, 3 };

const char *g_league_name(int l) { return LNAME[l & 1]; }
const char *g_div_name(int l, int d) { return DNAME[l & 1][d & 1]; }
int g_club_count(int l) { return 20 + ND2[l & 1]; }
const char *g_club_name(int l, int i) { return LG[l & 1][i].n; }
int g_club_rating(int l, int i) { return LG[l & 1][i].r; }
const char *g_grp_name(int g) { static const char *n[4] = { "GK", "DF", "MF", "FW" }; return n[g & 3]; }
const char *g_tact_name(int t) { static const char *n[3] = { "Bertahan", "Seimbang", "Menyerang" }; return n[t % 3]; }
void g_news(Game *g, const char *fmt, ...) {
  va_list ap; memmove(g->news[1], g->news[0], (NNEWS - 1) * 64);
  va_start(ap, fmt); vsnprintf(g->news[0], 64, fmt, ap); va_end(ap);
  if (g->nnews < NNEWS) g->nnews++;
}
int g_form_need(int f, int grp) { return NEED[f % NFORM][grp & 3]; }
const char *g_form_name(int f) { return FNAME[f % NFORM]; }
const char *g_sponsor_name(int k) { return SPN[k % 3]; }
int g_weeks(const Game *g, int d) { return 2 * (g->nd[d] - 1); }
int g_season_weeks(const Game *g) { int a = g_weeks(g, 0), b = g_weeks(g, 1); return a > b ? a : b; }

static unsigned rnd(Game *g) { unsigned x = g->seed ? g->seed : 2463534242u; x ^= x << 13; x ^= x >> 17; x ^= x << 5; g->seed = x; return x; }
static double rndf(Game *g) { return (rnd(g) >> 8) / 16777216.0; }
static int poisson(Game *g, double l) { double L = exp(-l), p = 1; int k = 0; do { k++; p *= rndf(g); } while (p > L && k < 12); return k - 1; }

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
    p->grp = (unsigned char)gr; p->gen = 1; p->born = 2000; p->ct = 3; p->ovr = (unsigned char)(o < 45 ? 45 : o);
  }
}

static void cup_reset(Game *g) {
  int i;
  g->cup_n = g->nc; g->cup_round = 0; g->cup_nl = 0; g->cup_state = 0;
  for (i = 0; i < g->nc; i++) g->cup_alive[i] = (short)i;
}

void g_new(Game *g, int league, int me, unsigned seed) {
  int i, d;
  memset(g, 0, sizeof *g);
  g->tact = 1; g->magic = SAVE_MAGIC; g->league = league & 1; g->me = me; g->season = 2026; g->seed = seed ? seed : 12345u; g->lastweek = -1;
  g->nd[0] = 20; g->nd[1] = ND2[g->league]; g->nc = g->nd[0] + g->nd[1];
  for (i = 0; i < g->nc; i++) {
    Club *c = &g->c[i];
    strncpy(c->name, LG[g->league][i].n, 23); c->rating = (unsigned char)LG[g->league][i].r; c->div = (unsigned char)(i >= 20);
    mk_blank(c);
    g->dv[i >= 20][i >= 20 ? i - 20 : i] = (short)i;
  }
  for (d = 0; d < 2; d++) make_fixtures(g, d);
  g->budget = 10.0 + (g->c[me].rating - 60) * 1.5;
  for (i = 0; i < g->nc; i++) g->c[i].cash = 30.0 + (g->c[i].rating - 60) * 1.5;
  cup_reset(g);
}

/* ---- pemain: nilai & umur ---- */
double g_value(const Game *g, const Player *p) {
  double v = (p->ovr - 50) * (p->ovr - 50) * 0.04; int age = g->season - p->born;
  if (p->ovr <= 50) v = 0.2;
  if (age <= 23) v *= 1.3; else if (age >= 32) v *= 0.5; else if (age >= 30) v *= 0.8;
  return v < 0.2 ? 0.2 : v;
}
double g_wage(const Club *c) { double s = 0; int j; for (j = 0; j < c->n; j++) if (c->p[j].ovr > 55) s += c->p[j].ovr - 55; return s * 0.0033; }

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
        { Player *pl = &g->mk[g->nmk++]; memset(pl, 0, sizeof *pl); strncpy(pl->name, f[0], 23); strcpy(pl->det, det); pl->grp = (unsigned char)grp; pl->ovr = (unsigned char)ovr; pl->born = (short)(born > 1970 ? born : 2000); pl->ct = (signed char)(2 + (int)(rnd(g) % 3)); }
        ok++; continue;
      }
      { Club *c = &g->c[ci2]; int j, slot = -1, same = -1;
        for (j = 0; j < c->n; j++) if (ieq(c->p[j].name, f[0])) same = j;
        if (same >= 0) slot = same;
        else { int low = 999; for (j = 0; j < c->n; j++) if (c->p[j].gen && c->p[j].grp == grp && c->p[j].ovr < low) { low = c->p[j].ovr; slot = j; } }
        if (slot < 0) { if (c->n >= MAXP) { bad++; continue; } slot = c->n++; }
        { Player *pl = &c->p[slot]; memset(pl, 0, sizeof *pl); strncpy(pl->name, f[0], 23); strcpy(pl->det, det); pl->grp = (unsigned char)grp; pl->ovr = (unsigned char)ovr; pl->born = (short)(born > 1970 ? born : 2000); pl->ct = (signed char)(2 + (int)(rnd(g) % 3)); }
        ok++;
      }
    }
  }
  for (ci = 0; ci < g->nc; ci++) trim_gen(&g->c[ci]);
  if (skipped) *skipped = bad;
  return ok;
}

/* ---- susunan & kekuatan ---- */
int g_xi(const Club *c, int form, int out[11]) {
  const int *need = NEED[form % NFORM];
  int n = 0, gr, k;
  for (gr = 0; gr < 4; gr++) for (k = 0; k < need[gr]; k++) {
    int best = -1, j, pass;
    for (pass = 0; pass < 2 && best < 0; pass++)
      for (j = 0; j < c->n; j++) { int u = 0, m; if (c->p[j].grp != gr) continue; if (pass == 0 && (c->p[j].inj > 0 || c->p[j].ban > 0)) continue; for (m = 0; m < n; m++) if (out[m] == j) u = 1; if (!u && (best < 0 || c->p[j].ovr > c->p[best].ovr)) best = j; }
    if (best >= 0) out[n++] = best;
  }
  return n;
}
int g_xi_ex(const Club *c, int form, int manual, int out[11]) {
  int n = 0, j, gr;
  const int *need = NEED[form % NFORM];
  if (!manual) return g_xi(c, form, out);
  for (j = 0; j < c->n && n < 11; j++) if (c->p[j].pin == 1 && c->p[j].inj <= 0 && c->p[j].ban <= 0) out[n++] = j;
  while (n < 11) {
    int have[4] = { 0, 0, 0, 0 }, best = -1, bg = -1, bd = 0, k, pass;
    for (k = 0; k < n; k++) have[c->p[out[k]].grp]++;
    for (gr = 0; gr < 4; gr++) if (need[gr] - have[gr] > bd) { bd = need[gr] - have[gr]; bg = gr; }
    for (pass = 0; pass < 2 && best < 0; pass++)
      for (j = 0; j < c->n; j++) { int u = 0; const Player *p = &c->p[j];
        if (bg >= 0 ? p->grp != bg : p->grp == G_GK) continue;
        if (p->pin == 2 || (pass == 0 && (p->inj > 0 || p->ban > 0))) continue;
        for (k = 0; k < n; k++) if (out[k] == j) u = 1;
        if (!u && (best < 0 || p->ovr > c->p[best].ovr)) best = j; }
    if (best < 0) break;
    out[n++] = best;
  }
  return n;
}
int g_pin(Game *g, int k) {
  Club *c = &g->c[g->me]; int j, st = 0;
  if (k < 0 || k >= c->n) return -1;
  for (j = 0; j < c->n; j++) if (c->p[j].pin == 1) st++;
  if (c->p[k].pin == 0) c->p[k].pin = (signed char)(st < 11 ? 1 : 2);
  else if (c->p[k].pin == 1) c->p[k].pin = 2; else c->p[k].pin = 0;
  return c->p[k].pin;
}
static void strength(const Game *g, int ci, double *att, double *def) {
  const Club *c = &g->c[ci]; int xi[11], n = ci == g->me ? g_xi_ex(c, g->form, g->manual, xi) : g_xi(c, 0, xi), j; double s[4] = {0, 0, 0, 0}; int k[4] = {0, 0, 0, 0};
  for (j = 0; j < n; j++) { s[c->p[xi[j]].grp] += c->p[xi[j]].ovr; k[c->p[xi[j]].grp]++; }
  for (j = 0; j < 4; j++) s[j] = k[j] ? s[j] / k[j] : 40;
  *att = 0.6 * s[G_FW] + 0.4 * s[G_MF];
  *def = 0.3 * s[G_GK] + 0.5 * s[G_DF] + 0.2 * s[G_MF];
}
static void score(Game *g, int ci, int goals) {
  Club *c = &g->c[ci]; int xi[11], n = ci == g->me ? g_xi_ex(c, g->form, g->manual, xi) : g_xi(c, 0, xi), j;
  static const double w[4] = { 0, 0.7, 2.0, 5.0 };
  while (goals-- > 0 && n > 0) {
    double tot = 0, r; for (j = 0; j < n; j++) tot += w[c->p[xi[j]].grp] * c->p[xi[j]].ovr / 70.0;
    r = rndf(g) * tot;
    for (j = 0; j < n; j++) { r -= w[c->p[xi[j]].grp] * c->p[xi[j]].ovr / 70.0; if (r <= 0) break; }
    if (j >= n) j = n - 1;
    c->p[xi[j]].goals++;
  }
}
static void sim_goals(Game *g, int h, int a, int *hg, int *ag) {
  double ah, dh, aa, da, lh, la;
  strength(g, h, &ah, &dh); strength(g, a, &aa, &da);
  lh = 1.45 * exp((ah - da) / 28.0); la = 1.15 * exp((aa - dh) / 28.0);
  if (h == g->me) { lh *= 1.0 + 0.08 * (g->tact - 1); la *= 1.0 + 0.06 * (g->tact - 1); }
  if (a == g->me) { la *= 1.0 + 0.08 * (g->tact - 1); lh *= 1.0 + 0.06 * (g->tact - 1); }
  lh = lh < 0.15 ? 0.15 : lh > 4.5 ? 4.5 : lh;
  la = la < 0.15 ? 0.15 : la > 4.5 ? 4.5 : la;
  *hg = poisson(g, lh); *ag = poisson(g, la);
}
static void events(Game *g, int ci) {
  Club *c = &g->c[ci]; int xi[11], n = ci == g->me ? g_xi_ex(c, g->form, g->manual, xi) : g_xi(c, 0, xi), j;
  for (j = 0; j < n; j++) {
    Player *p = &c->p[xi[j]];
    if (p->gen) continue;
    if (rndf(g) < 0.012) { p->inj = (signed char)(2 + (int)(rnd(g) % 8)); if (ci == g->me) g_news(g, "Cedera: %s (%d pekan)", p->name, p->inj - 1); }
    if (rndf(g) < 0.10) { if (++p->yel >= 5) { p->yel = 0; p->ban = 2; if (ci == g->me) g_news(g, "Skorsing: %s (kartu kuning)", p->name); } }
    if (rndf(g) < 0.008) { p->ban = (signed char)(2 + (int)(rnd(g) % 3)); if (ci == g->me) g_news(g, "Kartu merah: %s (skors %d laga)", p->name, p->ban - 1); }
  }
}
static void play(Game *g, int h, int a, Res *out) {
  Club *H = &g->c[h], *A = &g->c[a]; int hg, ag;
  sim_goals(g, h, a, &hg, &ag);
  H->pl++; A->pl++; H->gf += hg; H->ga += ag; A->gf += ag; A->ga += hg;
  if (hg > ag) { H->w++; A->l++; H->pts += 3; } else if (hg < ag) { A->w++; H->l++; A->pts += 3; } else { H->d++; A->d++; H->pts++; A->pts++; }
  score(g, h, hg); score(g, a, ag);
  events(g, h); events(g, a);
  out->h = (short)h; out->a = (short)a; out->hg = (short)hg; out->ag = (short)ag;
}

/* ---- piala ---- */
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
      if (w != g->me) g->cup_state = 1;
      else if (n == 2) g->cup_state = 2;
      if (w == g->me) g->budget += n == 2 ? 6.0 : 0.8;
    }
  }
  for (i = 0; i < keep; i++) g->cup_alive[i] = next[i];
  g->cup_n = keep; g->cup_round++;
}
const char *g_cup_status(const Game *g) {
  static const char *rn[6] = { "babak pendahuluan", "32 besar", "16 besar", "perempat final", "semifinal", "final" };
  if (g->cup_state == 1) return "Tersingkir";
  if (g->cup_state == 2) return "JUARA PIALA!";
  return g->cup_round < 6 ? rn[g->cup_round] : "selesai";
}

static void window(Game *g);
void g_play_week(Game *g) {
  int d, m, w = g->week;
  if (w >= g_season_weeks(g)) return;
  for (d = 0; d < 2; d++) {
    if (w >= g_weeks(g, d)) continue;
    for (m = 0; m < g->nd[d] / 2; m++) play(g, g->fix[d][w][m][0], g->fix[d][w][m][1], &g->last[d][m]);
  }
  { Club *me = &g->c[g->me]; int md = me->div;
    if (w < g_weeks(g, md)) {
      int home = 0; for (m = 0; m < g->nd[md] / 2; m++) if (g->fix[md][w][m][0] == g->me) home = 1;
      g->budget += 0.02 * (me->rating - 35) + (home ? 0.015 * (me->rating - 30) : 0.0) - g_wage(me);
    } }
  for (d = 0; d < g->nc; d++) { Club *c = &g->c[d]; for (m = 0; m < c->n; m++) { if (c->p[m].inj > 0) c->p[m].inj--; if (c->p[m].ban > 0) c->p[m].ban--; } }
  { int md = g->c[g->me].div; if (w < g_weeks(g, md)) for (m = 0; m < g->nd[md] / 2; m++) { const Res *r = &g->last[md][m]; if (r->h == g->me || r->a == g->me) g_news(g, "Pekan %d: %s %d-%d %s", w + 1, g->c[r->h].name, r->hg, r->ag, g->c[r->a].name); } }
  if (w == CUPWK[g->cup_round < 6 ? g->cup_round : 5] && g->cup_round < 6 && g->cup_n > 1) cup_round(g);
  if (w == 7 || w == 23) window(g);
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

static void fill_min(Club *c) {
  int gr, j;
  for (gr = 0; gr < 4; gr++) { int cnt = 0; for (j = 0; j < c->n; j++) if (c->p[j].grp == gr) cnt++;
    while (cnt < MINP[gr] && c->n < MAXP) { Player *p = &c->p[c->n++]; memset(p, 0, sizeof *p); snprintf(p->name, sizeof p->name, "(kosong) %s%d", g_grp_name(gr), cnt + 1); strcpy(p->det, gr == 0 ? "GK" : gr == 1 ? "CB" : gr == 2 ? "CM" : "ST"); p->grp = (unsigned char)gr; p->gen = 1; p->born = 2000; p->ct = 3; p->ovr = (unsigned char)(c->rating > 53 ? c->rating - 8 : 45); cnt++; } }
}

/* ---- pinjaman, transfer antar-klub AI, tawaran masuk ---- */
static void remove_player(Club *c, int k) { memmove(&c->p[k], &c->p[k + 1], (size_t)(c->n - k - 1) * sizeof(Player)); c->n--; }
static void room_for(Club *c) {   /* kosongkan satu slot kalau skuad penuh */
  int j, w = -1;
  if (c->n < MAXP) return;
  for (j = 0; j < c->n; j++) if (c->p[j].gen) { remove_player(c, j); return; }
  for (j = 0; j < c->n; j++) if (!c->p[j].owner && (w < 0 || c->p[j].ovr < c->p[w].ovr)) w = j;
  if (w >= 0) remove_player(c, w);
}
int g_loaned_in(const Game *g) { int j, n = 0; const Club *c = &g->c[g->me]; for (j = 0; j < c->n; j++) if (c->p[j].owner) n++; return n; }
int g_loan_list(const Game *g, int out[][2], int max) {
  int n = 0, ci, j, k, i;
  for (ci = 0; ci < g->nc; ci++) {
    const Club *c = &g->c[ci]; int xi[11], nx;
    if (ci == g->me) continue;
    nx = g_xi(c, 0, xi);
    for (j = 0; j < c->n; j++) {
      const Player *p = &c->p[j]; int inx = 0, cnt = 0;
      if (p->gen || p->owner || g->season - p->born > 33) continue;
      for (k = 0; k < nx; k++) if (xi[k] == j) inx = 1;
      if (inx) continue;
      for (k = 0; k < c->n; k++) if (c->p[k].grp == p->grp) cnt++;
      if (cnt <= MINP[p->grp]) continue;
      if (n >= max && p->ovr <= g->c[out[max - 1][0]].p[out[max - 1][1]].ovr) continue;
      i = n < max ? n : max - 1; if (n < max) n++;
      while (i > 0 && g->c[out[i - 1][0]].p[out[i - 1][1]].ovr < p->ovr) { out[i][0] = out[i - 1][0]; out[i][1] = out[i - 1][1]; i--; }
      out[i][0] = ci; out[i][1] = j;
    }
  }
  return n;
}
int g_loan_in(Game *g, int ci, int k, double *fee) {
  Club *me = &g->c[g->me], *o; Player p;
  if (ci < 0 || ci >= g->nc || ci == g->me) return 0;
  o = &g->c[ci]; if (k < 0 || k >= o->n || o->p[k].gen || o->p[k].owner) return 0;
  if (g_loaned_in(g) >= 3 || me->n >= MAXP) return -2;
  p = o->p[k]; *fee = g_value(g, &p) * 0.08;
  if (g->budget < *fee) return -1;
  g->budget -= *fee; o->cash += *fee;
  p.owner = (unsigned char)(ci + 1); p.pin = 0; me->p[me->n++] = p;
  remove_player(o, k); fill_min(o);
  g_news(g, "Pinjaman masuk: %s dari %s", p.name, o->name);
  return 1;
}
int g_loan_out(Game *g, int k, double *fee) {
  Club *me = &g->c[g->me], *to; Player p; int tries, ci = -1, j, cnt = 0;
  if (k < 0 || k >= me->n || me->p[k].gen || me->p[k].owner) return 0;
  if (me->n <= 15) return -1;
  for (j = 0; j < me->n; j++) if (me->p[j].grp == me->p[k].grp) cnt++;
  if (cnt <= MINP[me->p[k].grp]) return -1;
  for (tries = 0; tries < 30; tries++) { int c = (int)(rnd(g) % (unsigned)g->nc); if (c != g->me && g->c[c].n < MAXP - 1) { ci = c; break; } }
  if (ci < 0) return -2;
  to = &g->c[ci]; p = me->p[k]; *fee = g_value(g, &p) * 0.05;
  g->budget += *fee; p.owner = (unsigned char)(g->me + 1); p.pin = 0; to->p[to->n++] = p;
  remove_player(me, k);
  g_news(g, "Dipinjamkan: %s ke %s", p.name, to->name);
  return 1;
}
static void loans_return(Game *g) {
  int ci, j;
  for (ci = 0; ci < g->nc; ci++) for (j = 0; j < g->c[ci].n; ) {
    Player p = g->c[ci].p[j];
    if (p.owner > 0 && p.owner - 1 < g->nc) {
      int dest = p.owner - 1;
      remove_player(&g->c[ci], j); p.owner = 0; p.pin = 0;
      if (ci != g->me && dest == g->me && g->season - p.born <= 23 && p.ovr < 97) p.ovr++;
      room_for(&g->c[dest]); g->c[dest].p[g->c[dest].n++] = p;
      if (dest == g->me || ci == g->me) g_news(g, "Kembali dari pinjaman: %s", p.name);
    } else j++;
  }
}
static void window(Game *g) {
  int ci, gr, j, k;
  const int *need = NEED[0];
  g->noff = 0;
  for (ci = 0; ci < g->nc; ci++) {
    Club *b = &g->c[ci]; double avg[4]; int weak = 1, bm = -1, bs = -1, bk = -1;
    if (ci == g->me || rndf(g) > 0.4) continue;
    for (gr = 0; gr < 4; gr++) { int cnt = 0, tot = 0, used[MAXP] = { 0 }, t;
      for (t = 0; t < need[gr]; t++) { int best = -1; for (j = 0; j < b->n; j++) if (b->p[j].grp == gr && !used[j] && (best < 0 || b->p[j].ovr > b->p[best].ovr)) best = j; if (best >= 0) { used[best] = 1; tot += b->p[best].ovr; cnt++; } }
      avg[gr] = cnt ? (double)tot / cnt : 40; }
    for (gr = 1; gr < 4; gr++) if (avg[gr] < avg[weak]) weak = gr;
    gr = weak;
    for (k = 0; k < g->nmk; k++) { const Player *p = &g->mk[k]; if (p->grp != gr || p->ovr <= avg[gr] || g_value(g, p) * 1.1 > b->cash * 0.6) continue; if (bm < 0 || p->ovr > g->mk[bm].ovr) bm = k; }
    if (bm >= 0) {
      Player p = g->mk[bm]; double fee = g_value(g, &p) * 1.1;
      b->cash -= fee; p.ct = 3; p.owner = 0; p.pin = 0; room_for(b); b->p[b->n++] = p;
      memmove(&g->mk[bm], &g->mk[bm + 1], (size_t)(g->nmk - bm - 1) * sizeof(Player)); g->nmk--; trim_gen(b); continue;
    }
    for (k = 0; k < g->nc; k++) {
      Club *s2 = &g->c[k]; int xi[11], nx, cnt = 0; if (k == ci || k == g->me || s2->n <= 16) continue;
      nx = g_xi(s2, 0, xi);
      for (j = 0; j < s2->n; j++) if (s2->p[j].grp == gr) cnt++;
      if (cnt <= MINP[gr] + 1) continue;
      for (j = 0; j < s2->n; j++) { const Player *p = &s2->p[j]; int inx = 0, t;
        if (p->gen || p->owner || p->grp != gr || p->ovr <= avg[gr] + 1 || p->ovr > avg[gr] + 8 || g_value(g, p) * 1.1 > b->cash * 0.7) continue;
        for (t = 0; t < nx; t++) if (xi[t] == j) inx = 1;
        if (inx) continue;
        if (bs < 0 || p->ovr > g->c[bs].p[bk].ovr) { bs = k; bk = j; } }
    }
    if (bs >= 0) {
      Club *s2 = &g->c[bs]; Player p = s2->p[bk]; double fee = g_value(g, &p) * 1.1;
      b->cash -= fee; s2->cash += fee; p.ct = 3; p.pin = 0; remove_player(s2, bk); fill_min(s2); room_for(b); b->p[b->n++] = p; trim_gen(b);
      if (fee >= 20.0) g_news(g, "Transfer: %s, %s ke %s (%.0f jt)", p.name, s2->name, b->name, fee);
    }
  }
  for (k = 0; k < 3 && g->noff < 4; k++) {
    Club *me = &g->c[g->me]; int pj, tries, bi = -1, dup = 0; double fee;
    if (rndf(g) > 0.25 || me->n <= 16) continue;
    pj = (int)(rnd(g) % (unsigned)me->n);
    if (me->p[pj].gen || me->p[pj].owner) continue;
    for (j = 0; j < g->noff; j++) if (!strcmp(g->off[j].name, me->p[pj].name)) dup = 1;
    if (dup) continue;
    fee = g_value(g, &me->p[pj]) * (0.95 + 0.35 * rndf(g));
    for (tries = 0; tries < 30; tries++) { int c = (int)(rnd(g) % (unsigned)g->nc); if (c != g->me && g->c[c].n < MAXP && g->c[c].cash >= fee) { bi = c; break; } }
    if (bi < 0) continue;
    g->off[g->noff].buyer = (short)bi; strncpy(g->off[g->noff].name, me->p[pj].name, 23); g->off[g->noff].fee = (float)fee; g->noff++;
    g_news(g, "Tawaran: %s menawar %s %.1f jt", g->c[bi].name, me->p[pj].name, fee);
  }
}
void g_offer_reject(Game *g, int k) {
  if (k < 0 || k >= g->noff) return;
  memmove(&g->off[k], &g->off[k + 1], (size_t)(g->noff - k - 1) * sizeof(Offer)); g->noff--;
}
int g_offer_accept(Game *g, int k) {
  Club *me = &g->c[g->me], *b; Offer o; int j, pj = -1, cnt = 0; Player p;
  if (k < 0 || k >= g->noff) return 0;
  o = g->off[k]; b = &g->c[o.buyer];
  for (j = 0; j < me->n; j++) if (!strcmp(me->p[j].name, o.name) && !me->p[j].gen) pj = j;
  if (pj < 0) { g_offer_reject(g, k); return 0; }
  for (j = 0; j < me->n; j++) if (me->p[j].grp == me->p[pj].grp) cnt++;
  if (me->n <= 15 || cnt <= MINP[me->p[pj].grp]) return -1;
  if (b->cash < o.fee) { g_offer_reject(g, k); return -2; }
  p = me->p[pj]; p.pin = 0; p.ct = 3; remove_player(me, pj);
  g->budget += o.fee; b->cash -= o.fee; room_for(b); b->p[b->n++] = p; trim_gen(b);
  g_news(g, "Dijual ke %s: %s (%.1f juta)", b->name, p.name, o.fee);
  g_offer_reject(g, k);
  return 1;
}
static void window(Game *g);
static void season_turnover(Game *g) {
  int i, j;
  loans_return(g);
  for (i = 0; i < g->nc; i++) g->c[i].cash += (g->c[i].rating - 35) * 0.5;
  for (i = 0; i < g->nc; i++) {
    Club *c = &g->c[i];
    for (j = 0; j < c->n; ) {
      Player *p = &c->p[j]; int age = g->season - p->born, dlt;
      p->inj = p->ban = p->yel = 0;
      if (!p->gen) {
        if (age <= 21) dlt = 1 + (int)(rnd(g) % 3); else if (age <= 25) dlt = (int)(rnd(g) % 3); else if (age <= 29) dlt = (int)(rnd(g) % 3) - 1; else if (age <= 32) dlt = -(int)(rnd(g) % 3); else dlt = -1 - (int)(rnd(g) % 3);
        { int o = p->ovr + dlt; p->ovr = (unsigned char)(o < 40 ? 40 : o > 97 ? 97 : o); }
        if (age >= 36 && c->n > 15) { if (i == g->me) g_news(g, "Pensiun: %s (%d tahun)", p->name, age); memmove(p, p + 1, (size_t)(c->n - j - 1) * sizeof(Player)); c->n--; continue; }
        if (--p->ct <= 0) {
          if (i == g->me && g->nmk < MAXMK && c->n > 15) { Player lv = *p; lv.ct = 3; g_news(g, "Kontrak habis, pergi: %s", p->name); g->mk[g->nmk++] = lv; memmove(p, p + 1, (size_t)(c->n - j - 1) * sizeof(Player)); c->n--; continue; }
          p->ct = (signed char)(2 + (int)(rnd(g) % 3));
        }
      }
      j++;
    }
    fill_min(c);
  }
  { Club *c = &g->c[g->me]; int y, ny = 1 + (int)(rnd(g) % 2);
    for (y = 0; y < ny && c->n < MAXP; y++) { Player *p = &c->p[c->n++]; static const char *dd[4] = { "GK", "CB", "CM", "ST" }; int gr = (int)(rnd(g) % 4);
      memset(p, 0, sizeof *p); snprintf(p->name, sizeof p->name, "Akademi %d", ++g->acad); strcpy(p->det, dd[gr]); p->grp = (unsigned char)gr;
      p->born = (short)(g->season - 16); p->ovr = (unsigned char)(42 + (int)(rnd(g) % 10) + (c->rating - 60) / 6); p->ct = 3;
      g_news(g, "Pemain akademi: %s (%s)", p->name, p->det); }
    trim_gen(c); }
}
void g_next_season(Game *g) {
  int t0[24], t1[24], i, j, d, k;
  g_table(g, 0, t0); g_table(g, 1, t1);
  { Hof *hf = &g->hof[g->nhof < NHOF ? g->nhof : NHOF - 1]; int md = g->c[g->me].div, pos = 0, tt[24];
    g_table(g, md, tt); for (i = 0; i < g->nd[md]; i++) if (tt[i] == g->me) pos = i + 1;
    hf->season = (short)g->season; hf->champ0 = (short)t0[0]; hf->champ1 = (short)t1[0]; hf->cup = (short)(g->cup_n == 1 ? g->cup_alive[0] : -1); hf->mydiv = (short)md; hf->mypos = (short)pos;
    if (g->nhof < NHOF) g->nhof++; else memmove(g->hof, g->hof + 1, (NHOF - 1) * sizeof(Hof)); }
  for (k = 0; k < 3; k++) {   /* 3 turun, 3 naik */
    int down = t0[g->nd[0] - 1 - k], up = t1[k];
    for (i = 0; i < g->nd[0]; i++) if (g->dv[0][i] == down) g->dv[0][i] = (short)up;
    for (i = 0; i < g->nd[1]; i++) if (g->dv[1][i] == up) g->dv[1][i] = (short)down;
  }
  for (d = 0; d < 2; d++) for (i = 0; i < g->nd[d]; i++) g->c[g->dv[d][i]].div = (unsigned char)d;
  g->season++; g->week = 0; g->lastweek = -1; g->spon = 0; g->noff = 0;
  for (i = 0; i < g->nc; i++) { Club *c = &g->c[i]; c->pts = c->pl = c->w = c->d = c->l = c->gf = c->ga = 0; for (j = 0; j < c->n; j++) c->p[j].goals = 0; }
  for (d = 0; d < 2; d++) make_fixtures(g, d);
  cup_reset(g);
  season_turnover(g);
  g_news(g, "Musim %d dimulai. Kamu di %s.", g->season, g_div_name(g->league, g->c[g->me].div));
}

/* ---- transfer & sponsor ---- */
int g_buy_offer(Game *g, int k, int pct) {
  Club *c = &g->c[g->me]; Player p; double price;
  if (k < 0 || k >= g->nmk) return 0;
  p = g->mk[k]; price = g_value(g, &p) * 1.1 * pct / 100.0;
  if (g->budget < price) return -1;
  if (c->n >= MAXP) return -2;
  if (pct < 100 && rndf(g) >= (pct - 80) / 20.0) { g_news(g, "Tawaran %d%% untuk %s ditolak", pct, p.name); return 0; }
  g->budget -= price; p.ct = 3; c->p[c->n++] = p;
  memmove(&g->mk[k], &g->mk[k + 1], (size_t)(g->nmk - k - 1) * sizeof(Player)); g->nmk--;
  trim_gen(c);
  g_news(g, "Transfer masuk: %s (%.1f juta)", p.name, price);
  return 1;
}
int g_buy(Game *g, int k) { return g_buy_offer(g, k, 100); }
int g_renew(Game *g, int k, double *cost) {
  Player *p; Club *c = &g->c[g->me];
  if (k < 0 || k >= c->n || c->p[k].gen) return 0;
  p = &c->p[k]; if (p->ct > 1) return -2;
  *cost = g_value(g, p) * 0.1; if (g->budget < *cost) return -1;
  g->budget -= *cost; p->ct = 3; g_news(g, "Kontrak diperpanjang: %s", p->name);
  return 1;
}
int g_sell(Game *g, int k) {
  Club *c = &g->c[g->me]; Player p; int j, cnt = 0;
  if (k < 0 || k >= c->n || c->p[k].gen) return 0;
  if (c->p[k].owner) return -3;
  if (c->n <= 15 || g->nmk >= MAXMK) return -1;
  for (j = 0; j < c->n; j++) if (c->p[j].grp == c->p[k].grp) cnt++;
  if (cnt <= MINP[c->p[k].grp]) return -2;
  p = c->p[k]; g->budget += g_value(g, &p) * 0.8; g_news(g, "Dijual: %s (%.1f juta)", p.name, g_value(g, &p) * 0.8);
  memmove(&c->p[k], &c->p[k + 1], (size_t)(c->n - k - 1) * sizeof(Player)); c->n--;
  g->mk[g->nmk++] = p;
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
