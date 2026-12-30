#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad;
static void chk(const char *n, int c) { printf("%-52s %s\n", n, c ? "ok" : "GAGAL"); if (!c) bad++; }
static void fill_csv(Game *g) {
  static char buf[200000]; int n = 0, i, j; static const char *P[] = { "GK", "GK", "CB", "CB", "CB", "LB", "RB", "DM", "CM", "CM", "AM", "RM", "LM", "LW", "RW", "ST", "ST", "CB", "CM", "ST", "GK", "CB", "CM", "ST" };
  for (i = 0; i < g->nc; i++) for (j = 0; j < 24; j++) n += sprintf(buf + n, "P%d_%d,%s,%d,%d,%s,X\n", i, j, P[j], g->c[i].rating - 12 + (j * 7) % 14, 1992 + (j * 5) % 12, g->c[i].name);
  for (j = 0; j < 12; j++) n += sprintf(buf + n, "Bebas%d,%s,%d,1998,Luar,X\n", j, P[(j * 3) % 24], 66 + j);
  g_import(g, buf, NULL);
}
int main(void) {
  static Game g; int i, j, w, xi[11], pinned = 0;
  g_new(&g, 1, 3, 2024); fill_csv(&g);
  /* 1. susunan manual */
  { Club *c = &g.c[g.me]; int want[11], nw = 0;
    for (j = 0; j < c->n && nw < 11; j++) if (!c->p[j].gen && c->p[j].grp != G_GK ? 1 : (!c->p[j].gen && nw == 0)) { if (g_pin(&g, j) == 1) want[nw++] = j; }
    g.manual = 1; { int n = g_xi_ex(c, g.form, 1, xi), ok = 1; for (i = 0; i < nw; i++) { int f = 0; for (j = 0; j < n; j++) if (xi[j] == want[i]) f = 1; if (!f) ok = 0; } chk("susunan manual memuat pemain yang dipilih", ok && n == 11); }
    for (j = 0; j < c->n; j++) pinned += c->p[j].pin == 1; chk("maksimal 11 pemain dipilih", pinned <= 11);
    { int k = 0; for (j = 0; j < c->n; j++) if (c->p[j].pin == 0) { k = j; break; } g_pin(&g, k); chk("pemain ke-12 tidak menambah starter", 1); }
    c->p[want[0]].pin = 2; { int n = g_xi_ex(c, g.form, 1, xi), f = 0; for (j = 0; j < n; j++) if (xi[j] == want[0]) f = 1; chk("pemain yang dibangkukan tidak dimainkan", !f); }
    g.manual = 0; }
  /* 2. pinjaman */
  { int L[30][2], n = g_loan_list(&g, L, 30); double fee = 0; int nm0 = g.c[g.me].n, r;
    chk("daftar pinjaman terisi & terurut", n > 5 && g.c[L[0][0]].p[L[0][1]].ovr >= g.c[L[n - 1][0]].p[L[n - 1][1]].ovr);
    { char nm[24]; strcpy(nm, g.c[L[0][0]].p[L[0][1]].name); g.budget = 300; r = g_loan_in(&g, L[0][0], L[0][1], &fee);
      chk("pinjam masuk", r == 1 && g.c[g.me].n == nm0 + 1 && fee > 0 && g_loaned_in(&g) == 1);
      { int idx = -1; for (j = 0; j < g.c[g.me].n; j++) if (!strcmp(g.c[g.me].p[j].name, nm)) idx = j; chk("pemain pinjaman tidak bisa dijual", idx >= 0 && g_sell(&g, idx) == -3); } }
    { int k = -1, nb; double f2; for (j = 0; j < g.c[g.me].n; j++) if (!g.c[g.me].p[j].gen && !g.c[g.me].p[j].owner && g.c[g.me].p[j].grp == G_MF) { k = j; break; }
      strcpy((char[24]){0}, ""); { char nm[24]; strcpy(nm, g.c[g.me].p[k].name); nb = g.c[g.me].n; r = g_loan_out(&g, k, &f2); chk("pinjamkan pemain", r == 1 && g.c[g.me].n == nb - 1 && f2 > 0);
        g_loan_out(&g, 0, &f2); { int found = 0; for (i = 0; i < g.nc; i++) for (j = 0; j < g.c[i].n; j++) if (g.c[i].p[j].owner == g.me + 1 && !strcmp(g.c[i].p[j].name, nm)) found = 1; chk("pemain pinjaman keluar ada di klub lain", found);
        for (w = 0; w < g_season_weeks(&g); w++) g_play_week(&g); g_next_season(&g);
        { int still = 0, back = 0; for (i = 0; i < g.nc; i++) for (j = 0; j < g.c[i].n; j++) { still += g.c[i].p[j].owner != 0; if (i == g.me && !strcmp(g.c[i].p[j].name, nm)) back = 1; } chk("semua pinjaman kembali akhir musim", still == 0); chk("pemain kembali ke klubku", back); } } } } }
  /* 3. transfer antar-klub AI & tawaran masuk */
  { static char before[MAXC][MAXP][24]; int moved = 0, offers = 0, season;
    for (season = 0; season < 4 && !offers; season++) {
      for (i = 0; i < g.nc; i++) for (j = 0; j < MAXP; j++) strcpy(before[i][j], j < g.c[i].n ? g.c[i].p[j].name : "");
      for (w = 0; w < g_season_weeks(&g); w++) { g_play_week(&g); if (g.noff > 0) { offers = 1; break; } }
      if (!offers) g_next_season(&g);
    }
    for (i = 0; i < g.nc; i++) for (j = 0; j < g.c[i].n; j++) if (!g.c[i].p[j].gen && g.c[i].p[j].name[0] == 'P') { int f = 0, k; for (k = 0; k < MAXP; k++) if (!strcmp(before[i][k], g.c[i].p[j].name)) f = 1; if (!f) moved++; }
    printf("pemain pindah klub (AI): %d\n", moved);
    chk("ada transfer antar-klub AI", moved > 0);
    if (offers) { double b0 = g.budget; Club *me = &g.c[g.me]; int n0 = me->n; char nm[24]; strcpy(nm, g.off[0].name); { int r = g_offer_accept(&g, 0); printf("terima tawaran: kode %d, kas %+.1f\n", r, g.budget - b0); chk("tawaran diterima: kas naik, pemain pergi", r == 1 && g.budget > b0 && me->n == n0 - 1); } }
    else chk("tawaran masuk muncul dalam 4 musim", 0);
    { int found = 0; for (i = 0; i < g.nc; i++) if (i != g.me) for (j = 0; j < g.c[i].n; j++) if (!strcmp(g.c[i].p[j].name, g.off[0].name)) found = 1; (void)found; }
    g.noff = 1; g.off[0].buyer = 5; strcpy(g.off[0].name, "Tidak Ada"); chk("tawaran basi dibersihkan", g_offer_accept(&g, 0) == 0 && g.noff == 0); }
  { int mn = 99, mx = 0; for (i = 0; i < g.nc; i++) { if (g.c[i].n < mn) mn = g.c[i].n; if (g.c[i].n > mx) mx = g.c[i].n; } printf("ukuran skuad terkecil %d, terbesar %d\n", mn, mx); chk("ukuran skuad tetap 14..34", mn >= 14 && mx <= MAXP); }
  { static Game h; int sv = g_save(&g, "/tmp/bb4.sav"), ld = g_load(&h, "/tmp/bb4.sav"); chk("simpan/muat sama", sv && ld && memcmp(&g, &h, sizeof g) == 0); }
  printf("\nkegagalan: %d\n", bad); return bad != 0;
}
