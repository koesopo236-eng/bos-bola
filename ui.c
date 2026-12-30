#include "ui.h"
#include "gfx.h"
#include <stdio.h>
#include <string.h>

#define NAVY RGB(6, 16, 40)
#define WHITE RGB(255, 255, 255)
#define GOLD RGB(255, 205, 70)
#define CYAN RGB(110, 205, 255)
#define GREY RGB(165, 180, 195)
#define RED RGB(255, 100, 100)
#define GREEN RGB(100, 225, 135)
#define DARK RGB(8, 18, 40)

static int top_of(int s, int rows, int n) { int t = s - rows / 2; if (t > n - rows) t = n - rows; if (t < 0) t = 0; return t; }
static void panel(int x, int y, int w, int h) { gfx_rrect(x, y, w, h, 5, DARK, 175); }
static void head(const char *t, int bg, const Game *g, int showc) {
  gfx_bg(bg); gfx_rect_a(0, 0, SW, 22, NAVY, 215); gfx_rect_a(0, 22, SW, 1, GOLD, 160);
  if (showc && g) { gfx_crest(6, 3, 16, g->league, g->me); gfx_text(28, 6, GOLD, 1, t); } else gfx_text(8, 6, GOLD, 1, t);
}
static void foot(const Ui *u, const char *keys) { gfx_rect_a(0, 259, SW, 13, NAVY, 230); if (u->msg[0]) gfx_text(8, 261, GOLD, 1, u->msg); else gfx_text(8, 261, GREY, 1, keys); }
static void selbar(int x, int y, int w, int h) { gfx_rrect(x, y, w, h, 4, GOLD, 90); gfx_frame(x, y, w, h, GOLD); }
static int mydiv(const Game *g) { return g->c[g->me].div; }

static void draw_title(const Ui *u, int have_save) {
  static const char *it[3] = { "Lanjutkan", "Permainan baru", "Cara impor pemain" }; int i;
  gfx_bg(0);
  gfx_printf_c(240, 22, WHITE, 5, "BOS BOLA"); gfx_printf_c(240, 76, CYAN, 1, "Manajer sepak bola  -  Liga Inggris dan Liga Spanyol");
  panel(140, 100, 200, 74);
  for (i = 0; i < 3; i++) { int y = 106 + i * 22; if (i == u->sel) selbar(146, y - 3, 188, 20);
    gfx_printf_c(240, y + 2, i == 0 && !have_save ? GREY : i == u->sel ? WHITE : CYAN, 1, "%s", it[i]); }
  panel(60, 184, 360, 60);
  gfx_text(72, 190, GREY, 1, "Pemain diisi dari file pemain.csv di folder game:"); gfx_text(72, 202, WHITE, 1, "nama,posisi,rating,tahun lahir,klub,negara");
  gfx_text(72, 214, GREY, 1, "Klub di luar game = pemain masuk pasar transfer."); gfx_text(72, 226, GREY, 1, "Tanpa file itu, slot diisi pemain \"(kosong)\".");
  foot(u, "Atas/Bawah: pilih    X: oke    HOME: keluar");
}
static void draw_league(const Ui *u) {
  int i; head("PILIH LIGA", 1, 0, 0);
  for (i = 0; i < 2; i++) { int x = 24 + i * 232;
    panel(x, 32, 208, 214); if (i == u->sel) selbar(x - 2, 30, 212, 218);
    gfx_flag(x + 28, 46, 152, 100, i);
    gfx_printf_c(x + 104, 156, i == u->sel ? GOLD : WHITE, 2, "%s", g_league_name(i));
    gfx_printf_c(x + 104, 186, CYAN, 1, "%s", g_div_name(i, 0)); gfx_printf_c(x + 104, 200, GREY, 1, "%s", g_div_name(i, 1));
    gfx_printf_c(x + 104, 218, GREY, 1, "%d klub di dua divisi", g_club_count(i)); }
  foot(u, "Atas/Bawah: pilih    X: oke    O: kembali");
}
static void draw_club(const Ui *u) {
  int vis[50], nv = 0, i, pos = 0, t, r; int n = g_club_count(u->league);
  head("PILIH KLUB", 1, 0, 0);
  for (i = 0; i < n; i++) { if (i == 0) vis[nv++] = -1; if (i == 20) vis[nv++] = -2; if (i == u->sel) pos = nv; vis[nv++] = i; }
  t = top_of(pos, 12, nv); panel(6, 26, 276, 230);
  for (r = 0; r < 12 && t + r < nv; r++) { int v = vis[t + r], y = 29 + r * 18;
    if (v < 0) { gfx_printf(14, y + 4, CYAN, 1, "-- %s --", g_div_name(u->league, v == -2)); continue; }
    if (v == u->sel) selbar(9, y, 270, 17);
    gfx_crest(14, y + 2, 13, u->league, v); gfx_text(34, y + 4, v == u->sel ? WHITE : GREY, 1, g_club_name(u->league, v)); gfx_printf_r(272, y + 4, GOLD, 1, "%d", g_club_rating(u->league, v)); }
  panel(290, 26, 184, 230);
  gfx_crest(346, 38, 72, u->league, u->sel);
  gfx_printf_c(382, 120, WHITE, 1, "%s", g_club_name(u->league, u->sel));
  gfx_printf_c(382, 134, CYAN, 1, "%s", g_div_name(u->league, u->sel >= 20));
  gfx_text(302, 156, GREY, 1, "Rating"); gfx_printf_r(462, 156, GOLD, 1, "%d", g_club_rating(u->league, u->sel)); gfx_bar(302, 168, 160, 6, g_club_rating(u->league, u->sel) - 50, 45, GREEN);
  gfx_text(302, 184, GREY, 1, "Kas awal"); gfx_printf_r(462, 184, WHITE, 1, "%.1f juta", 10.0 + (g_club_rating(u->league, u->sel) - 60) * 1.5);
  gfx_text(302, 202, GREY, 1, "Divisi");
  gfx_printf_r(462, 202, WHITE, 1, "%s", u->sel >= 20 ? "Kedua" : "Utama");
  foot(u, "Atas/Bawah: pilih    X: latih klub ini    O: kembali");
}
static void draw_home(const Ui *u, const Game *g) {
  static const char *it[NHOME] = { "Mainkan pekan", "Klasemen", "Skuad", "Formasi", "Taktik", "Transfer & pinjaman", "Tawaran masuk", "Keuangan", "Piala", "Berita", "Hall of fame", "Hasil pekan lalu", "Impor pemain.csv", "Simpan & menu" };
  int d = mydiv(g), i, idx[24], pos = 0, m; char buf[40];
  head("MARKAS KLUB", 1, 0, 0);
  g_table(g, d, idx); for (i = 0; i < g->nd[d]; i++) if (idx[i] == g->me) pos = i + 1;
  panel(6, 26, 468, 56);
  gfx_crest(12, 30, 48, g->league, g->me);
  gfx_printf(68, 30, WHITE, 2, "%s", g->c[g->me].name);
  gfx_printf(68, 53, CYAN, 1, "Musim %d   Pekan %d/%d   %s", g->season, g->week, g_season_weeks(g), g_div_name(g->league, d));
  gfx_printf(68, 65, GREY, 1, "Poin %d   Kas %.1f juta   Piala: %s", g->c[g->me].pts, g->budget, g_cup_status(g));
  gfx_printf_r(466, 30, GOLD, 3, "%d", pos); gfx_printf_r(466, 62, GREY, 1, "peringkat");
  panel(6, 86, 468, 30);
  if (g_finished(g)) { int t0[24]; g_table(g, d, t0); gfx_printf_c(240, 96, GREEN, 1, "MUSIM SELESAI  -  Juara %s: %s", g_div_name(g->league, d), g->c[t0[0]].name); }
  else if (g->week >= g_weeks(g, d)) gfx_printf_c(240, 96, GREY, 1, "Ligamu sudah selesai; pekan tersisa untuk divisi lain");
  else for (m = 0; m < g->nd[d] / 2; m++) { int h = g->fix[d][g->week][m][0], a = g->fix[d][g->week][m][1];
    if (h == g->me || a == g->me) { gfx_text(14, 96, GREY, 1, "Laga berikut");
      gfx_printf_r(200, 96, WHITE, 1, "%s", g->c[h].name); gfx_crest(206, 91, 22, g->league, h); gfx_printf_c(240, 96, GOLD, 1, "vs"); gfx_crest(252, 91, 22, g->league, a); gfx_printf(280, 96, WHITE, 1, "%s", g->c[a].name); } }
  for (i = 0; i < NHOME; i++) { int col = i / 7, row = i % 7, x = 8 + col * 236, y = 120 + row * 19;
    snprintf(buf, sizeof buf, "%s", it[i]);
    if (i == 0 && g_finished(g)) snprintf(buf, sizeof buf, "Mulai musim baru");
    if (i == 3) snprintf(buf, sizeof buf, "Formasi: %s", g_form_name(g->form));
    if (i == 4) snprintf(buf, sizeof buf, "Taktik: %s", g_tact_name(g->tact));
    if (i == 6) snprintf(buf, sizeof buf, "Tawaran masuk (%d)", g->noff);
    panel(x, y, 228, 17); if (i == u->sel) selbar(x, y, 228, 17);
    gfx_text(x + 10, y + 4, i == u->sel ? WHITE : CYAN, 1, buf); }
  foot(u, "Atas/Bawah: pilih    X: oke");
}
static void draw_table(const Ui *u, const Game *g) {
  int idx[24], i, n = g->nd[u->vdiv], rh = 232 / (n + 1); char t[48]; if (rh > 11) rh = 11;
  snprintf(t, sizeof t, "KLASEMEN  -  %s", g_div_name(g->league, u->vdiv)); head(t, 1, 0, 0);
  g_table(g, u->vdiv, idx); panel(4, 25, 472, 232);
  gfx_text(30, 28, GREY, 1, "Klub"); { static const char *h[7] = { "M", "M", "S", "K", "GM", "GK", "P" }; static const int x[7] = { 250, 278, 306, 334, 372, 410, 450 }; for (i = 0; i < 7; i++) gfx_printf_r(x[i] + 10, 28, GREY, 1, "%s", h[i]); }
  for (i = 0; i < n; i++) { const Club *c = &g->c[idx[i]]; int y = 38 + i * rh; u32 zc = i < 3 ? GREEN : i >= n - 3 ? RED : 0; u32 tc = idx[i] == g->me ? GOLD : WHITE;
    if (idx[i] == g->me) gfx_rect_a(6, y - 1, 468, rh, GOLD, 60);
    if (zc) gfx_rect(7, y - 1, 3, rh - 1, zc);
    gfx_printf_r(26, y + (rh - 10) / 2, GREY, 1, "%d", i + 1); gfx_crest(30, y, rh - 1, g->league, idx[i]); gfx_text(44, y + (rh - 10) / 2, tc, 1, c->name);
    { int ty = y + (rh - 10) / 2; gfx_printf_r(260, ty, tc, 1, "%d", c->pl); gfx_printf_r(288, ty, tc, 1, "%d", c->w); gfx_printf_r(316, ty, tc, 1, "%d", c->d); gfx_printf_r(344, ty, tc, 1, "%d", c->l); gfx_printf_r(382, ty, tc, 1, "%d", c->gf); gfx_printf_r(420, ty, tc, 1, "%d", c->ga); gfx_printf_r(460, ty, GOLD, 1, "%d", c->pts); } }
  foot(u, "L/R: ganti divisi    O: kembali");
}
static u32 grp_col(int gr) { return gr == 0 ? RGB(255, 205, 70) : gr == 1 ? RGB(90, 160, 255) : gr == 2 ? RGB(240, 240, 240) : RGB(255, 100, 100); }
static void draw_squad(const Ui *u, const Game *g) {
  const Club *c = &g->c[g->me]; int xi[11], nx = g_xi_ex(c, g->form, g->manual, xi), i; char t[64];
  snprintf(t, sizeof t, "SKUAD  -  %s  -  susunan %s  -  %d pemain", g_form_name(g->form), g->manual ? "MANUAL" : "otomatis", c->n); head(t, 1, g, 1);
  if (u->sqview) {
    int gr, cnt[4] = { 0, 0, 0, 0 }, ix[4][11], k; gfx_pitch(8, 26, 464, 230);
    for (k = 0; k < nx; k++) { int gg = c->p[xi[k]].grp; ix[gg][cnt[gg]++] = xi[k]; }
    for (gr = 0; gr < 4; gr++) { int j; for (j = 0; j < cnt[gr]; j++) {
      int cx = 8 + (int)(464 * (gr == 0 ? 0.07 : gr == 1 ? 0.28 : gr == 2 ? 0.53 : 0.79)), cy = 26 + 230 * (j + 1) / (cnt[gr] + 1); const Player *p = &c->p[ix[gr][j]];
      gfx_circle(cx, cy, 11, RGB(0, 0, 0), 120); gfx_circle(cx, cy, 10, grp_col(gr), 255);
      gfx_printf_c(cx, cy - 4, gr >= 2 && gr != 3 ? RGB(10, 20, 40) : gr == 0 ? RGB(10, 20, 40) : WHITE, 1, "%d", p->ovr);
      { char nm[10]; snprintf(nm, sizeof nm, "%.9s", p->name); gfx_printf_c(cx + 1, cy + 14, RGB(0, 0, 0), 1, "%s", nm); gfx_printf_c(cx, cy + 13, WHITE, 1, "%s", nm); } } }
    foot(u, "Segitiga: tampilan daftar    O: kembali");
    return;
  }
  panel(4, 25, 472, 232);
  gfx_text(10, 28, GREY, 1, "Pos"); gfx_text(40, 28, GREY, 1, "Nama"); gfx_text(190, 28, GREY, 1, "Rating"); gfx_text(272, 28, GREY, 1, "Umur"); gfx_text(308, 28, GREY, 1, "Kon"); gfx_text(340, 28, GREY, 1, "Gol"); gfx_text(372, 28, GREY, 1, "Status");
  { int top = top_of(u->sel, 19, c->n);
    for (i = top; i < c->n && i < top + 19; i++) { const Player *p = &c->p[i]; int y = 40 + (i - top) * 11, k, in = 0; u32 tc = p->gen ? GREY : p->inj > 0 || p->ban > 0 ? RED : WHITE;
      for (k = 0; k < nx; k++) if (xi[k] == i) in = 1;
      if (i == u->sel) selbar(6, y - 2, 468, 12);
      gfx_circle(12, y + 4, 2, in ? GOLD : RGB(70, 80, 100), 255); gfx_text(20, y, grp_col(p->grp), 1, p->det); gfx_printf(48 - 0, y, tc, 1, "%.24s", p->name);
      gfx_bar(190, y + 2, 40, 5, p->ovr - 40, 57, p->ovr >= 80 ? GREEN : p->ovr >= 70 ? GOLD : GREY); gfx_printf(236, y, tc, 1, "%d", p->ovr);
      gfx_printf_r(296, y, tc, 1, "%d", g->season - p->born); gfx_printf_r(324, y, tc, 1, "%d", p->gen ? 0 : p->ct); gfx_printf_r(352, y, tc, 1, "%d", p->goals);
      gfx_text(372, y, p->inj > 0 || p->ban > 0 ? RED : CYAN, 1, p->inj > 0 ? "cedera" : p->ban > 0 ? "skors" : p->owner ? "pinjam" : p->pin == 1 ? "pilih XI" : p->pin == 2 ? "bangku" : ""); } }
  foot(u, "X: kontrak   Kotak: pilih XI   L: manual/auto   Segitiga: lapangan   O: kembali");
}
static void draw_results(const Ui *u, const Game *g) {
  int m; char t[64]; snprintf(t, sizeof t, "HASIL PEKAN LALU  -  %s", g_div_name(g->league, u->vdiv)); head(t, 1, 0, 0); panel(4, 25, 472, 232);
  if (g->lastweek < 0) gfx_text(16, 40, GREY, 1, "Belum ada pertandingan.");
  else if (g->lastweek >= g_weeks(g, u->vdiv)) gfx_text(16, 40, GREY, 1, "Divisi ini sudah selesai.");
  else { gfx_printf_c(240, 29, GREY, 1, "Pekan %d", g->lastweek + 1);
    for (m = 0; m < g->nd[u->vdiv] / 2; m++) { const Res *r = &g->last[u->vdiv][m]; int y = 42 + m * 17; u32 tc = r->h == g->me || r->a == g->me ? GOLD : WHITE;
      if (tc == GOLD) gfx_rect_a(6, y - 2, 468, 17, GOLD, 55);
      gfx_printf_r(190, y + 3, tc, 1, "%s", g->c[r->h].name); gfx_crest(196, y, 13, g->league, r->h);
      gfx_rrect(214, y - 1, 52, 14, 3, NAVY, 230); gfx_printf_c(240, y + 2, tc, 1, "%d - %d", r->hg, r->ag);
      gfx_crest(271, y, 13, g->league, r->a); gfx_printf(290, y + 3, tc, 1, "%s", g->c[r->a].name); } }
  foot(u, "L/R: ganti divisi    O: kembali");
}
static void draw_transfer(const Ui *u, const Game *g) {
  static const char *tb[4] = { "Beli", "Jual", "Pinjam", "Pinjamkan" };
  const Club *c = &g->c[g->me]; int L[30][2], nl = 0, n, top, i, m = u->tmode;
  if (m == 2) nl = g_loan_list(g, L, 30);
  n = m == 0 ? g->nmk : m == 2 ? nl : c->n; top = top_of(u->sel, 15, n);
  head("TRANSFER & PINJAMAN", 1, g, 1); panel(4, 25, 472, 232);
  for (i = 0; i < 4; i++) { int x = 8 + i * 118; gfx_rrect(x, 28, 114, 14, 4, i == m ? GOLD : NAVY, i == m ? 255 : 200); gfx_printf_c(x + 57, 31, i == m ? DARK : CYAN, 1, "%s", tb[i]); }
  gfx_printf(10, 46, GOLD, 1, "Kas %.1f juta", g->budget); gfx_printf(130, 46, CYAN, 1, "Skuad %d/%d", c->n, MAXP);
  if (m == 0) gfx_printf(230, 46, WHITE, 1, "Tawaran %d%%  (Kotak: ubah)", u->offer); else if (m >= 2) gfx_printf(230, 46, WHITE, 1, "Pinjaman masuk %d/3  (sampai akhir musim)", g_loaned_in(g));
  gfx_text(10, 58, GREY, 1, "Pos"); gfx_text(50, 58, GREY, 1, "Nama"); gfx_text(210, 58, GREY, 1, "Rating"); gfx_text(290, 58, GREY, 1, "Umur"); gfx_text(m == 3 ? 400 : 420, 58, GREY, 1, m >= 2 ? "Biaya" : "Harga");
  if (n == 0) gfx_text(16, 76, GREY, 1, m == 0 ? "Pasar kosong. Impor pemain dengan klub di luar game." : m == 2 ? "Belum ada pemain yang bisa dipinjam." : "Tidak ada pemain.");
  for (i = top; i < n && i < top + 15; i++) {
    const Player *p = m == 0 ? &g->mk[i] : m == 2 ? &g->c[L[i][0]].p[L[i][1]] : &c->p[i]; int y = 70 + (i - top) * 11, x0 = 10; double v;
    u32 tc = p->gen || (m == 3 && p->owner) ? GREY : WHITE;
    v = m == 0 ? g_value(g, p) * 1.1 * u->offer / 100.0 : m == 1 ? g_value(g, p) * 0.8 : m == 2 ? g_value(g, p) * 0.08 : g_value(g, p) * 0.05;
    if (i == u->sel) selbar(6, y - 2, 468, 12);
    if (m == 2) { gfx_crest(10, y, 9, g->league, L[i][0]); x0 = 22; }
    gfx_text(x0, y, grp_col(p->grp), 1, p->det); gfx_printf(50, y, tc, 1, "%.24s", p->name); gfx_bar(210, y + 2, 40, 5, p->ovr - 40, 57, p->ovr >= 80 ? GREEN : p->ovr >= 70 ? GOLD : GREY);
    gfx_printf(256, y, tc, 1, "%d", p->ovr); gfx_printf(290, y, tc, 1, "%d", g->season - p->born);
    if (m == 2) gfx_printf(330, y, GREY, 1, "%.12s", g->c[L[i][0]].name);
    gfx_printf_r(466, y, m == 3 ? GREEN : (m == 0 || m == 2) && v > g->budget ? RED : GOLD, 1, m == 3 ? "+%.1f jt" : "%.1f jt", v); }
  foot(u, m == 0 ? "X: beli  L/R: ganti tab  Kotak: tawaran  O: kembali" : m == 1 ? "X: jual  L/R: ganti tab  O: kembali" : m == 2 ? "X: pinjam  L/R: ganti tab  O: kembali" : "X: pinjamkan ke klub lain (dapat biaya)  L/R: tab  O: kembali");
}
static void draw_offers(const Ui *u, const Game *g) {
  int k; head("TAWARAN MASUK", 1, g, 1); panel(4, 25, 472, 232);
  if (g->noff == 0) { gfx_text(16, 40, GREY, 1, "Belum ada tawaran. Klub lain menawar saat bursa (pekan 8 dan 24)."); }
  for (k = 0; k < g->noff; k++) { const Offer *o = &g->off[k]; int y = 32 + k * 52, j, pj = -1; const Club *c = &g->c[g->me];
    for (j = 0; j < c->n; j++) if (!strcmp(c->p[j].name, o->name)) pj = j;
    gfx_rrect(8, y, 464, 48, 5, k == u->sel ? GOLD : CYAN, k == u->sel ? 80 : 18); if (k == u->sel) gfx_frame(8, y, 464, 48, GOLD);
    gfx_crest(16, y + 6, 36, g->league, o->buyer);
    gfx_printf(62, y + 6, WHITE, 2, "%.22s", g->c[o->buyer].name); gfx_printf(62, y + 28, GREY, 1, "menawar %s", o->name);
    if (pj >= 0) gfx_printf(62, y + 38, GREY, 1, "Rating %d   Nilai %.1f jt", c->p[pj].ovr, g_value(g, &c->p[pj]));
    gfx_printf_r(462, y + 8, GREEN, 2, "%.1f jt", o->fee); }
  foot(u, "X: terima   Kotak: tolak   O: kembali");
}
static void draw_money(const Ui *u, const Game *g) {
  int k; const Club *c = &g->c[g->me]; head("KEUANGAN", 1, g, 1);
  panel(6, 28, 228, 60); gfx_text(16, 34, GREY, 1, "Kas klub"); gfx_printf(16, 48, GREEN, 3, "%.1f", g->budget); gfx_text(16, 76, GREY, 1, "juta");
  panel(244, 28, 230, 60); gfx_text(254, 34, GREY, 1, "Gaji per pekan"); gfx_printf(254, 48, RED, 2, "%.2f jt", g_wage(c));
  gfx_printf(254, 72, GREY, 1, "Pemasukan: %.2f jt/pekan", 0.02 * (c->rating - 35));
  gfx_text(10, 96, CYAN, 1, "Sponsor  (uang satu musim langsung masuk kas)");
  for (k = 0; k < 3; k++) { int y = 110 + k * 44, sg = g->spon & (1 << k); panel(6, y, 468, 40); if (k == u->sel && !sg) selbar(6, y, 468, 40);
    gfx_printf(18, y + 4, sg ? GREY : WHITE, 2, "%s", g_sponsor_name(k)); gfx_printf_r(462, y + 4, sg ? GREY : GOLD, 2, "%.1f jt", g_sponsor_offer(g, k));
    gfx_text(18, y + 28, sg ? GREEN : GREY, 1, sg ? "Sudah ditandatangani musim ini" : "Tekan X untuk menandatangani"); }
  gfx_text(10, 246, GREY, 1, "Hak siar tiap pekan, tiket laga kandang, hadiah piala."); foot(u, "Atas/Bawah: pilih    X: tanda tangan    O: kembali");
}
static void draw_cup(const Ui *u, const Game *g) {
  int i; head("PIALA", 1, g, 1); panel(6, 28, 468, 44);
  gfx_printf(16, 34, GREY, 1, "Status klubmu"); gfx_printf(16, 48, g->cup_state == 2 ? GOLD : g->cup_state == 1 ? RED : GREEN, 2, "%s", g_cup_status(g)); gfx_printf_r(462, 34, GREY, 1, "Klub tersisa"); gfx_printf_r(462, 48, WHITE, 2, "%d", g->cup_n);
  panel(6, 76, 468, 180);
  if (g->cup_nl == 0) gfx_text(16, 90, GREY, 1, "Belum ada ronde (pekan 5, 10, 15, 20, 25, 30).");
  else for (i = 0; i < g->cup_nl; i++) { const Res *r = &g->cup_last[i]; int y = 82 + i * 11; u32 tc = r->h == g->me || r->a == g->me ? GOLD : WHITE;
    gfx_printf_r(200, y, tc, 1, "%s", g->c[r->h].name); gfx_crest(204, y, 10, g->league, r->h); gfx_printf_c(240, y, tc, 1, "%d-%d", r->hg, r->ag); gfx_crest(262, y, 10, g->league, r->a); gfx_printf(278, y, tc, 1, "%s", g->c[r->a].name); }
  foot(u, "O: kembali");
}
static void draw_news(const Ui *u, const Game *g) {
  int i; head("BERITA", 1, g, 1); panel(4, 25, 472, 232);
  if (g->nnews == 0) gfx_text(16, 40, GREY, 1, "Belum ada berita.");
  for (i = 0; i < g->nnews; i++) { int y = 32 + i * 15; gfx_rect_a(8, y - 3, 464, 14, i == 0 ? GOLD : CYAN, i == 0 ? 45 : 14); gfx_printf(14, y, i == 0 ? GOLD : WHITE, 1, "%s", g->news[i]); }
  foot(u, "O: kembali");
}
static void draw_hof(const Ui *u, const Game *g) {
  int i, n = 0; head("HALL OF FAME", 1, g, 1); panel(4, 25, 472, 232);
  if (g->nhof == 0) gfx_text(16, 40, GREY, 1, "Belum ada musim yang selesai.");
  for (i = g->nhof - 1; i >= 0 && n < 6; i--, n++) { const Hof *h = &g->hof[i]; int y = 30 + n * 37;
    gfx_rect_a(8, y - 2, 464, 34, CYAN, 14); gfx_printf(14, y + 2, GOLD, 2, "%d", h->season);
    gfx_crest(80, y, 14, g->league, h->champ0); gfx_printf(98, y + 3, WHITE, 1, "%s", g->c[h->champ0].name);
    gfx_crest(200, y, 14, g->league, h->champ1); gfx_printf(218, y + 3, GREY, 1, "%s", g->c[h->champ1].name);
    if (h->cup >= 0) { gfx_crest(340, y, 14, g->league, h->cup); gfx_printf(358, y + 3, GOLD, 1, "%.16s", g->c[h->cup].name); }
    gfx_printf(80, y + 19, GREY, 1, "%s | %s | Piala", g_div_name(g->league, 0), g_div_name(g->league, 1)); gfx_printf_r(466, y + 19, CYAN, 1, "Kamu: %s, posisi %d", g_div_name(g->league, h->mydiv), h->mypos); }
  foot(u, "O: kembali");
}
void ui_draw(const Ui *u, const Game *g, int have_save) {
  switch (u->state) {
  case ST_TITLE: draw_title(u, have_save); break; case ST_LEAGUE: draw_league(u); break; case ST_CLUB: draw_club(u); break;
  case ST_HOME: draw_home(u, g); break; case ST_TABLE: draw_table(u, g); break; case ST_SQUAD: draw_squad(u, g); break;
  case ST_RESULTS: draw_results(u, g); break; case ST_TRANSFER: draw_transfer(u, g); break; case ST_MONEY: draw_money(u, g); break;
  case ST_CUP: draw_cup(u, g); break; case ST_NEWS: draw_news(u, g); break; case ST_OFFERS: draw_offers(u, g); break; default: draw_hof(u, g); }
}
