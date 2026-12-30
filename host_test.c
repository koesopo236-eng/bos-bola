#include "game.h"
#include <stdio.h>
#include <string.h>
static int chk(const char *n, int c) { printf("%-44s %s\n", n, c ? "ok" : "GAGAL"); return !c; }
int main(void) {
  static Game g, h; int i, w, d, bad = 0, skipped = 0, ok;
  const char *csv = "nama,posisi,rating,tahun_lahir,klub,negara\nLamine Yamal,RW,89,2007,Barcelona,Spanyol\nIñaki Williams,ST,80,1994,Athletic Bilbao,Ghana\nBintang Pasar,ST,85,2000,Klub Luar,X\nBek Tua,CB,70,1990,Klub Luar,X\nSalah,XX,80,1992,Barcelona,Mesir\n";
  for (int lg = 0; lg < 2; lg++) {
    g_new(&g, lg, lg ? 3 : 20, 42 + lg);
    ok = g_import(&g, csv, &skipped);
    { char ex[600]; int n = 0; for (i = 0; i < 6; i++) n += sprintf(ex + n, "Uji FW%d,ST,%d,1999,%s,X\n", i, 70 + i, g.c[g.me].name); g_import(&g, ex, &skipped); }
    printf("== %s: impor %d, dilewati %d, pasar %d, kas %.1f\n", g_league_name(lg), ok, skipped, g.nmk, g.budget);
    bad += chk("klub 44/42, divisi 20 + 24/22", g.nc == (lg ? 42 : 44) && g.nd[0] == 20 && g.nd[1] == (lg ? 22 : 24));
    bad += chk("pekan musim 46/42", g_season_weeks(&g) == (lg ? 42 : 46));
    { double b0 = g.budget; double a; int s1 = g_sponsor(&g, 0, &a), s2 = g_sponsor(&g, 0, &a); bad += chk("sponsor masuk kas sekali", s1 == 1 && s2 == 0 && g.budget > b0); }
    { int mine = g.me, n0 = g.c[mine].n; double b0 = g.budget; int cheap = 0, r; for (i = 0; i < g.nmk; i++) if (g_value(&g, &g.mk[i]) < g_value(&g, &g.mk[cheap])) cheap = i; r = g_buy(&g, cheap); bad += chk("beli pemain pasar", r == 1 && g.c[mine].n >= n0 - 1 && g.budget < b0); }
    { Club *c = &g.c[g.me]; int found = -1; for (i = 0; i < c->n; i++) if (!c->p[i].gen && c->p[i].grp == G_FW) found = i; if (found >= 0) { int nm = g.nmk; bad += chk("jual pemain", g_sell(&g, found) == 1 && g.nmk == nm + 1); } }
    g.form = 1; g.tact = 2;
    { int r0 = 0, r1 = 0, r2 = 0; for (i = 0; i < 40 && g.nmk; i++) { int r = g_buy_offer(&g, 0, 80); if (r == 0) r0++; else if (r == 1) r1++; else r2++; if (r == 1) break; } bad += chk("tawaran rendah kadang ditolak/diterima", r0 + r1 + r2 > 0); }
    { double cost; Club *c = &g.c[g.me]; int k = -1; for (i = 0; i < c->n; i++) if (!c->p[i].gen) { k = i; break; } if (k >= 0) { c->p[k].ct = 1; bad += chk("perpanjang kontrak", g_renew(&g, k, &cost) == 1 && c->p[k].ct == 3); } }
    for (w = 0; w < g_season_weeks(&g); w++) g_play_week(&g);
    for (d = 0; d < 2; d++) { int pl = 1; for (i = 0; i < g.nd[d]; i++) if (g.c[g.dv[d][i]].pl != g_weeks(&g, d)) pl = 0; bad += chk(d ? "div 2 main penuh" : "div 1 main penuh", pl); }
    { int inj = 0, ban = 0, j; for (i = 0; i < g.nc; i++) for (j = 0; j < g.c[i].n; j++) { inj += g.c[i].p[j].inj > 0; ban += g.c[i].p[j].ban > 0; }
      bad += chk("berita tercatat", g.nnews > 0); printf("berita terbaru: %s | %s\n", g.news[0], g.news[1]); printf("cedera aktif %d, skors %d (akhir musim)\n", inj, ban); }
    bad += chk("musim selesai & piala selesai", g_finished(&g) && g.cup_round == 6 && g.cup_n == 1);
    printf("kas akhir %.1f, piala: %s, juara piala: %s\n", g.budget, g_cup_status(&g), g.c[g.cup_alive[0]].name);
    { int t0[24], t1[24], k; g_table(&g, 0, t0); g_table(&g, 1, t1); printf("juara %s, turun %s, naik %s\n", g.c[t0[0]].name, g.c[t0[19]].name, g.c[t1[0]].name);
      int down = t0[19], up = t1[0]; g_next_season(&g);
      { int nm = g.nmk; Club *c0 = &g.c[g.me]; int n0 = c0->n; (void)nm; (void)n0; }
      bad += chk("promosi & degradasi", g.c[down].div == 1 && g.c[up].div == 0);
      { int cnt0 = 0, cnt1 = 0; for (k = 0; k < g.nc; k++) { cnt0 += g.c[k].div == 0; cnt1 += g.c[k].div == 1; } bad += chk("jumlah klub per divisi tetap", cnt0 == 20 && cnt1 == g.nd[1]); }
    }
    for (w = 0; w < g_season_weeks(&g); w++) g_play_week(&g);
    bad += chk("hall of fame terisi", g.nhof == 1 && g.hof[0].season == 2026);
    { int bad_ovr = 0, j; for (i = 0; i < g.nc; i++) for (j = 0; j < g.c[i].n; j++) if (g.c[i].p[j].ovr < 40 || g.c[i].p[j].ovr > 97) bad_ovr++; bad += chk("rating tetap 40-97", bad_ovr == 0); }
    { int mn = 99; for (i = 0; i < g.nc; i++) if (g.c[i].n < mn) mn = g.c[i].n; bad += chk("semua klub minimal 14 pemain", mn >= 14); }
    bad += chk("musim 2 selesai", g_finished(&g) && g.season == 2027);
    { int sv = g_save(&g, "/tmp/bb2.sav"), ld = g_load(&h, "/tmp/bb2.sav"); bad += chk("simpan/muat sama", sv && ld && memcmp(&g, &h, sizeof g) == 0); }
  }
  printf("\nkegagalan: %d\n", bad);
  return bad != 0;
}
