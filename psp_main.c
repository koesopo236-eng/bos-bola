/* Bos Bola untuk PSP v3: grafis lambang klub (VRAM), taktik rinci, susunan manual,
   kontrak, akademi muda, negosiasi, cedera/kartu, Eropa, berita, dan Hall of Fame. */
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

PSP_MODULE_INFO("BosBola", 0, 3, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define P pspDebugScreenPrintf
#define COL(c) pspDebugScreenSetTextColor(c)
#define WHITE 0xFFFFFFFF
#define YELLOW 0xFF00FFFF
#define CYAN 0xFFFFFF00
#define GREY 0xFF999999
#define RED 0xFF5555FF
#define GREEN 0xFF55FF55
#define ORANGE 0xFF33AAFF

/* Framebuffer PSP 480x272 (stride 512, 32-bit 0xAABBGGRR) */
static unsigned int *vram_ptr(void) { return (unsigned int *)0x44000000; }
static void px(int x, int y, unsigned int col) {
  if (x >= 0 && x < 480 && y >= 0 && y < 272) vram_ptr()[y * 512 + x] = col;
}
static void rect(int x, int y, int w, int h, unsigned int col) {
  int i, j;
  for (j = 0; j < h; j++) for (i = 0; i < w; i++) px(x + i, y + j, col);
}
static void draw_crest(int x, int y, int sz, Crest cr) {
  int i, j;
  for (j = 0; j < sz; j++) {
    int half = sz / 2;
    int inset = (j > half) ? (j - half) : 0;
    for (i = inset; i < sz - inset; i++) {
      unsigned int col = cr.c1;
      if (i == inset || i == sz - inset - 1 || j == 0) col = 0xFFFFFFFF;
      else if (cr.style == 1 && ((i / 3) & 1)) col = cr.c2;
      else if (cr.style == 2 && i >= half) col = cr.c2;
      else if (cr.style == 3 && (i == half || i == half - 1 || j == half - 2 || j == half - 1)) col = cr.c2;
      else if (cr.style == 4 && j > sz / 3 && j < (sz * 2) / 3) col = cr.c2;
      px(x + i, y + j, col);
    }
  }
}
static void draw_mini_pitch(int x, int y, int w, int h) {
  rect(x, y, w, h, 0xFF226622);
  rect(x, y, w, 1, 0xFFEEEEEE);
  rect(x, y + h - 1, w, 1, 0xFFEEEEEE);
  rect(x, y, 1, h, 0xFFEEEEEE);
  rect(x + w - 1, y, 1, h, 0xFFEEEEEE);
  rect(x + w / 2, y, 1, h, 0xFFEEEEEE);
}

static int exit_cb(int a, int b, void *c) { (void)a; (void)b; (void)c; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) { int id = sceKernelCreateCallback("Exit", exit_cb, NULL); (void)args; (void)argp; sceKernelRegisterExitCallback(id); sceKernelSleepThreadCB(); return 0; }
static void setup_callbacks(void) { int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0); if (t >= 0) sceKernelStartThread(t, 0, 0); }

enum {
  ST_TITLE, ST_LEAGUE, ST_CLUB, ST_HOME,
  ST_TABLE, ST_SQUAD, ST_TACTICS, ST_TRANSFER,
  ST_YOUTH, ST_MONEY, ST_CUP, ST_EURO,
  ST_RESULTS, ST_NEWS, ST_HOF
};
#define NHOME 14

static char base[256], msg[96];
static Game G;
static int state = ST_TITLE, sel = 0, scroll = 0, league = 0, have_save = 0, vdiv = 0, tmode = 0;
static double neg_mult = 1.00;

static void path(char *out, const char *name) { snprintf(out, 300, "%s%s", base, name); }
static int file_exists(const char *name) { char p[300]; FILE *f; path(p, name); f = fopen(p, "rb"); if (f) fclose(f); return f != NULL; }

static void do_import(void) {
  char p[300]; FILE *f; long n; char *buf; int ok, bad = 0;
  path(p, "pemain.csv");
  f = fopen(p, "rb");
  if (!f) f = fopen("disc0:/PSP_GAME/USRDIR/pemain.csv", "rb");
  if (!f) { snprintf(msg, sizeof msg, "pemain.csv tidak ada; memakai pemain kosong"); return; }
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  if (n <= 0 || n > 600000) { fclose(f); snprintf(msg, sizeof msg, "pemain.csv kosong/terlalu besar"); return; }
  buf = (char *)malloc((size_t)n + 1);
  if (!buf) { fclose(f); snprintf(msg, sizeof msg, "memori tidak cukup"); return; }
  n = (long)fread(buf, 1, (size_t)n, f); buf[n] = 0; fclose(f);
  ok = g_import(&G, buf, &bad); free(buf);
  snprintf(msg, sizeof msg, "Impor: %d pemain masuk, %d dilewati", ok, bad);
}

static void header(const char *t) {
  pspDebugScreenClear();
  pspDebugScreenSetXY(0, 0);
  COL(CYAN); P(" BOS BOLA v3  -  %s\n", t);
  COL(GREY); P("--------------------------------------------------------------------\n");
  COL(WHITE);
}
static void footer(const char *keys) {
  pspDebugScreenSetXY(0, 32); COL(GREY); P("%s", keys);
  pspDebugScreenSetXY(0, 33); COL(YELLOW); P("%.66s", msg);
  COL(WHITE);
}
static int top_of(int s, int rows, int n) { int t = s - rows / 2; if (t > n - rows) t = n - rows; if (t < 0) t = 0; return t; }
static int mydiv(void) { return G.c[G.me].div; }

static void draw_title(void) {
  static const char *it[3] = { "Lanjutkan", "Permainan baru", "Info pemain.csv" };
  int i;
  header("MENU UTAMA");
  P("\n   Manajer sepak bola PSP: Lambang, Taktik, Akademi, Eropa & HoF\n\n");
  for (i = 0; i < 3; i++) {
    if (i == 0 && !have_save) COL(GREY); else COL(i == sel ? YELLOW : WHITE);
    P("   %c %s\n", i == sel ? '>' : ' ', it[i]);
  }
  draw_crest(360, 48, 36, g_make_crest("Arsenal", 0));
  draw_crest(408, 48, 36, g_make_crest("Barcelona", 3));
  draw_crest(360, 96, 36, g_make_crest("Real Madrid", 15));
  draw_crest(408, 96, 36, g_make_crest("Manchester City", 14));
  footer("Atas/Bawah: pilih   X: oke   HOME: keluar");
}

static void draw_league(void) {
  int i; header("PILIH LIGA");
  P("\n");
  for (i = 0; i < 2; i++) {
    COL(i == sel ? YELLOW : WHITE);
    P("   %c %s (%s & %s)\n", i == sel ? '>' : ' ', g_league_name(i), g_div_name(i, 0), g_div_name(i, 1));
  }
  footer("Atas/Bawah: pilih   X: oke   O: kembali");
}

static void draw_club(void) {
  int n = g_club_count(league), t = top_of(sel, 26, n), i;
  header("PILIH KLUB");
  for (i = t; i < n && i < t + 26; i++) {
    if (i == 0 || i == 20) { COL(CYAN); P("   -- %s --\n", g_div_name(league, i >= 20)); }
    COL(i == sel ? YELLOW : WHITE);
    P(" %c %-22s %d\n", i == sel ? '>' : ' ', g_club_name(league, i), g_club_rating(league, i));
  }
  draw_crest(380, 56, 44, g_make_crest(g_club_name(league, sel), sel));
  footer("Atas/Bawah: pilih   X: latih klub   O: kembali");
}

static void draw_home(void) {
  static const char *it[NHOME] = {
    "Mainkan pekan", "Klasemen", "Skuad & Kontrak", "Taktik & Formasi",
    "Transfer & Negosiasi", "Akademi Muda", "Keuangan & Sponsor", "Piala Domestik",
    "Kompetisi Eropa", "Hasil pekan lalu", "Berita Klub", "Hall of Fame",
    "Impor ulang CSV", "Simpan & keluar"
  };
  int i, idx[24], pos = 0, d = mydiv(), m;
  char buf[48];
  header(G.c[G.me].name);
  g_table(&G, d, idx);
  for (i = 0; i < G.nd[d]; i++) if (idx[i] == G.me) pos = i + 1;
  P("   Musim %d | Pkn %d/%d | %s #%d (%dpt) | Kas %.1fjt\n", G.season, G.week, g_season_weeks(&G), g_div_name(league, d), pos, G.c[G.me].pts, G.budget);
  P("   Formasi %s | Piala: %s | Eropa: %s\n\n", g_form_name(G.form), g_cup_status(&G), g_euro_status(&G));
  if (!g_finished(&G) && G.week < g_weeks(&G, d)) {
    for (m = 0; m < G.nd[d] / 2; m++) {
      if (G.fix[d][G.week][m][0] == G.me || G.fix[d][G.week][m][1] == G.me)
        P("   Laga: %s vs %s\n\n", G.c[G.fix[d][G.week][m][0]].name, G.c[G.fix[d][G.week][m][1]].name);
    }
  } else if (g_finished(&G)) {
    COL(GREEN); P("   MUSIM SELESAI! Pilih Mulai musim baru.\n\n"); COL(WHITE);
  }
  for (i = 0; i < NHOME; i++) {
    snprintf(buf, sizeof buf, "%s", i == 0 && g_finished(&G) ? "Mulai musim baru" : it[i]);
    COL(i == sel ? YELLOW : WHITE);
    P("   %c %s\n", i == sel ? '>' : ' ', buf);
  }
  draw_crest(392, 54, 48, G.c[G.me].crest);
  footer("Atas/Bawah: pilih   X: oke");
}

static void draw_table(void) {
  int i, idx[24]; char t[48];
  snprintf(t, sizeof t, "KLASEMEN %s", g_div_name(league, vdiv));
  header(t);
  COL(GREY); P("  #  Klub                  M  M  S  K  GM  GK   P\n");
  g_table(&G, vdiv, idx);
  for (i = 0; i < G.nd[vdiv]; i++) {
    const Club *c = &G.c[idx[i]];
    COL(idx[i] == G.me ? YELLOW : i < 3 ? GREEN : i >= G.nd[vdiv] - 3 ? RED : WHITE);
    P(" %2d  %-20.20s %2d %2d %2d %2d %3d %3d %3d\n", i + 1, c->name, c->pl, c->w, c->d, c->l, c->gf, c->ga, c->pts);
  }
  footer("L/R: ganti divisi   O: kembali");
}

static void draw_squad(void) {
  const Club *c = &G.c[G.me];
  int xi[11], nx = g_xi(c, G.form, xi), i, t = top_of(sel, 24, c->n);
  char tbuf[48];
  snprintf(tbuf, sizeof tbuf, "SKUAD (%s, %d/%d)", g_form_name(G.form), c->n, MAXP);
  header(tbuf);
  COL(GREY); P("   S Pos Nama                 Rtg Umr Ktk Gaji  Sts\n");
  for (i = t; i < c->n && i < t + 24; i++) {
    const Player *p = &c->p[i];
    int k, in = 0; for (k = 0; k < nx; k++) if (xi[k] == i) in = 1;
    COL(i == sel ? YELLOW : p->inj_wks || p->susp_wks ? RED : p->gen ? GREY : WHITE);
    P("%c%c%c %-3s %-20.20s %3d %3d %2dt %.2f ",
      i == sel ? '>' : ' ', p->starter ? 'M' : (in ? '*' : ' '), ' ',
      p->det, p->name, p->ovr, G.season - p->born, p->contract_yrs, p->wage);
    if (p->inj_wks) P("CED%d", p->inj_wks);
    else if (p->susp_wks) P("SKR%d", p->susp_wks);
    else if (p->yc) P("K%d", p->yc);
    else P("OK");
    P("\n");
  }
  footer("X: toggle manual(M)   R: perpanjang kontrak   O: kembali");
}

static void draw_tactics(void) {
  static const char *LAB[7] = { "Formasi", "Mentalitas", "Pressing", "Tempo", "Passing", "Lebar Serang", "Garis Belakang" };
  int vals[6];
  int i;
  vals[0] = G.tac.mentality; vals[1] = G.tac.pressing; vals[2] = G.tac.tempo;
  vals[3] = G.tac.passing; vals[4] = G.tac.width; vals[5] = G.tac.def_line;
  header("TAKTIK & FORMASI");
  P("\n");
  for (i = 0; i < 7; i++) {
    COL(i == sel ? YELLOW : WHITE);
    if (i == 0) P("   %c %-18s : < %s >\n", i == sel ? '>' : ' ', LAB[i], g_form_name(G.form));
    else P("   %c %-18s : < %s >\n", i == sel ? '>' : ' ', LAB[i], g_tac_label(i - 1, vals[i - 1]));
  }
  draw_mini_pitch(270, 56, 170, 110);
  footer("Atas/Bawah: pilih   Kiri/Kanan/X: ubah   O: kembali");
}

static int list_len(void) { return tmode == 0 ? G.nmk : G.c[G.me].n; }
static void draw_transfer(void) {
  int n = list_len(), t = top_of(sel, 22, n), i;
  const Club *c = &G.c[G.me];
  header(tmode == 0 ? "TRANSFER & NEGOSIASI: BELI" : "TRANSFER: JUAL");
  COL(CYAN);
  P(" Kas %.1fjt | Skuad %d/%d | Tawaran: %d%% (Kiri/Kanan)\n", G.budget, c->n, MAXP, (int)(neg_mult * 100 + 0.5));
  COL(GREY); P("    Pos  Nama                       Rtg Umr  Harga\n");
  if (n == 0) { COL(WHITE); P("\n   %s\n", tmode == 0 ? "Pasar kosong." : "Tidak ada pemain."); }
  for (i = t; i < n && i < t + 22; i++) {
    const Player *p = tmode == 0 ? &G.mk[i] : &c->p[i];
    double v = g_value(&G, p) * (tmode == 0 ? neg_mult : 0.8);
    COL(i == sel ? YELLOW : p->gen ? GREY : WHITE);
    P(" %c %-3s  %-25.25s %3d  %3d %6.1f\n", i == sel ? '>' : ' ', p->det, p->name, p->ovr, G.season - p->born, v);
  }
  footer("L/R: beli/jual   Kiri/Kanan: atur tawaran   X: tawar   O: kembali");
}

static void draw_youth(void) {
  int i;
  header("AKADEMI PEMAIN MUDA");
  COL(GREY); P("    Pos  Nama                      Rtg Pot Umur\n");
  if (G.nyouth == 0) P("\n   Tidak ada pemain muda saat ini.\n");
  for (i = 0; i < G.nyouth; i++) {
    const Player *y = &G.youth[i];
    COL(i == sel ? YELLOW : GREEN);
    P(" %c %-3s  %-24.24s %3d %3d  %3d\n", i == sel ? '>' : ' ', y->det, y->name, y->ovr, y->pot, G.season - y->born);
  }
  footer("X: promosikan ke tim utama   R: cari bakat baru   O: kembali");
}

static void draw_money(void) {
  int k; header("KEUANGAN & SPONSOR");
  P("\n   Kas: %.1f juta\n   Gaji per pekan: %.2f juta\n\n", G.budget, g_wage(&G.c[G.me]));
  COL(CYAN); P("   Sponsor musim ini:\n\n");
  for (k = 0; k < 3; k++) {
    int sg = G.spon & (1 << k);
    COL(sg ? GREY : k == sel ? YELLOW : WHITE);
    P("   %c %-22s %5.1f jt %s\n", k == sel ? '>' : ' ', g_sponsor_name(k), g_sponsor_offer(&G, k), sg ? "(sudah)" : "");
  }
  footer("Atas/Bawah: pilih   X: tanda tangan   O: kembali");
}

static void draw_cup(void) {
  int i; header("PIALA DOMESTIK");
  P("\n   Status: %s  |  Klub tersisa: %d\n\n", g_cup_status(&G), G.cup_n);
  for (i = 0; i < G.cup_nl; i++) {
    const Res *r = &G.cup_last[i];
    COL(r->h == G.me || r->a == G.me ? YELLOW : WHITE);
    P("   %-20.20s %d - %d  %-20.20s\n", G.c[r->h].name, r->hg, r->ag, G.c[r->a].name);
  }
  footer("O: kembali");
}

static void draw_euro(void) {
  int i; header("KOMPETISI EROPA");
  P("\n   Status: %s  |  Tim tersisa: %d\n\n", g_euro_status(&G), G.euro_n);
  if (G.euro_nl == 0) P("   Jadwal ronde: pekan 13, 23, 33.\n");
  else for (i = 0; i < G.euro_nl; i++) {
    const Res *r = &G.euro_last[i];
    COL(WHITE);
    P("   %-20.20s %d - %d  %-20.20s\n", G.euro_teams[r->h].name, r->hg, r->ag, G.euro_teams[r->a].name);
  }
  footer("O: kembali");
}

static void draw_results(void) {
  int m; char t[48];
  snprintf(t, sizeof t, "HASIL PEKAN LALU - %s", g_div_name(league, vdiv));
  header(t);
  if (G.lastweek < 0) P("\n   Belum ada pertandingan.\n");
  else {
    P("\n   Pekan %d\n\n", G.lastweek + 1);
    for (m = 0; m < G.nd[vdiv] / 2; m++) {
      const Res *r = &G.last[vdiv][m];
      COL(r->h == G.me || r->a == G.me ? YELLOW : WHITE);
      P("   %-20.20s %d - %d  %-20.20s\n", G.c[r->h].name, r->hg, r->ag, G.c[r->a].name);
    }
  }
  footer("L/R: ganti divisi   O: kembali");
}

static void draw_news(void) {
  int i; header("BERITA KLUB");
  P("\n");
  if (G.nnews == 0) P("   Belum ada berita.\n");
  for (i = 0; i < G.nnews && i < 20; i++) {
    const NewsItem *ni = g_get_news(&G, i);
    COL(ni->type == 3 ? RED : ni->type == 4 ? CYAN : ni->type == 2 ? GREEN : ni->type == 5 ? YELLOW : WHITE);
    P(" [M%d P%d] %.56s\n", ni->season % 100, ni->week, ni->text);
  }
  footer("O: kembali");
}

static void draw_hof(void) {
  int i; header("HALL OF FAME");
  COL(GREY); P(" Thn  Juara Liga         Juara Piala        Juara Eropa        Posisi\n");
  if (G.nhof == 0) { COL(WHITE); P("\n   Belum ada musim selesai.\n"); }
  for (i = 0; i < G.nhof; i++) {
    const HofEntry *h = &G.hof[i];
    COL(WHITE);
    P(" %4d %-18.18s %-18.18s %-18.18s #%d\n", h->season, h->div1_champ, h->cup_champ, h->euro_champ, h->my_pos);
  }
  footer("O: kembali");
}

static void goto_state(int s) { state = s; sel = 0; scroll = 0; msg[0] = 0; }
static void do_save(void) { char p[300]; int ok; path(p, "save.dat"); ok = g_save(&G, p); if (ok) have_save = 1; snprintf(msg, sizeof msg, ok ? "Tersimpan." : "Gagal menyimpan."); }
static void keep_msg_state(int s) { char k[96]; strcpy(k, msg); goto_state(s); strcpy(msg, k); }

static void on_press(unsigned b) {
  int up = b & PSP_CTRL_UP, dn = b & PSP_CTRL_DOWN;
  int lf = b & PSP_CTRL_LEFT, rt = b & PSP_CTRL_RIGHT;
  int ok = b & PSP_CTRL_CROSS, back = b & PSP_CTRL_CIRCLE;
  int lt = b & PSP_CTRL_LTRIGGER, rtr = b & PSP_CTRL_RTRIGGER;

  switch (state) {
  case ST_TITLE:
    if (up && sel > 0) sel--;
    if (dn && sel < 2) sel++;
    if (ok) {
      if (sel == 0 && have_save) {
        char p[300]; path(p, "save.dat");
        if (g_load(&G, p)) { league = G.league; goto_state(ST_HOME); }
        else snprintf(msg, sizeof msg, "Simpanan rusak atau versi lama.");
      } else if (sel == 1) goto_state(ST_LEAGUE);
      else snprintf(msg, sizeof msg, "Taruh pemain.csv di folder EBOOT.PBP");
    }
    break;
  case ST_LEAGUE:
    if (up && sel > 0) sel--;
    if (dn && sel < 1) sel++;
    if (ok) { league = sel; goto_state(ST_CLUB); }
    if (back) goto_state(ST_TITLE);
    break;
  case ST_CLUB:
    if (up && sel > 0) sel--;
    if (dn && sel < g_club_count(league) - 1) sel++;
    if (ok) { g_new(&G, league, sel, (unsigned)sceKernelGetSystemTimeLow() | 1u); do_import(); keep_msg_state(ST_HOME); }
    if (back) goto_state(ST_LEAGUE);
    break;
  case ST_HOME:
    if (up && sel > 0) sel--;
    if (dn && sel < NHOME - 1) sel++;
    if (ok) {
      if (sel == 0) {
        if (g_finished(&G)) { g_next_season(&G); snprintf(msg, sizeof msg, "Musim %d dimulai!", G.season); }
        else { g_play_week(&G); snprintf(msg, sizeof msg, "Pekan %d selesai.", G.lastweek + 1); }
      }
      else if (sel == 1) { vdiv = mydiv(); goto_state(ST_TABLE); }
      else if (sel == 2) goto_state(ST_SQUAD);
      else if (sel == 3) goto_state(ST_TACTICS);
      else if (sel == 4) { tmode = 0; neg_mult = 1.00; goto_state(ST_TRANSFER); }
      else if (sel == 5) goto_state(ST_YOUTH);
      else if (sel == 6) goto_state(ST_MONEY);
      else if (sel == 7) goto_state(ST_CUP);
      else if (sel == 8) goto_state(ST_EURO);
      else if (sel == 9) { vdiv = mydiv(); goto_state(ST_RESULTS); }
      else if (sel == 10) goto_state(ST_NEWS);
      else if (sel == 11) goto_state(ST_HOF);
      else if (sel == 12) do_import();
      else if (sel == 13) { do_save(); keep_msg_state(ST_TITLE); }
    }
    break;
  case ST_SQUAD:
    if (up && sel > 0) sel--;
    if (dn && sel < G.c[G.me].n - 1) sel++;
    if (ok) {
      int r = g_toggle_starter(&G, sel);
      snprintf(msg, sizeof msg, r == -1 ? "Maksimal 11 starter manual." : "Status starter diubah.");
    }
    if (rtr) { g_renew_contract(&G, sel, 3, 1.05, msg, sizeof msg); }
    if (back) { state = ST_HOME; sel = 2; msg[0] = 0; }
    break;
  case ST_TACTICS:
    if (up && sel > 0) sel--;
    if (dn && sel < 6) sel++;
    if (lf || rt || ok) {
      int d = lf ? -1 : 1;
      if (sel == 0) G.form = (G.form + d + NFORM) % NFORM;
      else if (sel == 1) G.tac.mentality = (unsigned char)((G.tac.mentality + d + 3) % 3);
      else if (sel == 2) G.tac.pressing = (unsigned char)((G.tac.pressing + d + 3) % 3);
      else if (sel == 3) G.tac.tempo = (unsigned char)((G.tac.tempo + d + 3) % 3);
      else if (sel == 4) G.tac.passing = (unsigned char)((G.tac.passing + d + 3) % 3);
      else if (sel == 5) G.tac.width = (unsigned char)((G.tac.width + d + 3) % 3);
      else if (sel == 6) G.tac.def_line = (unsigned char)((G.tac.def_line + d + 3) % 3);
      snprintf(msg, sizeof msg, "Taktik diperbarui.");
    }
    if (back) { state = ST_HOME; sel = 3; msg[0] = 0; }
    break;
  case ST_TRANSFER:
    if (lt || rtr) { tmode = !tmode; sel = 0; msg[0] = 0; }
    if (up && sel > 0) sel--;
    if (dn && sel < list_len() - 1) sel++;
    if (tmode == 0 && lf && neg_mult > 0.80) neg_mult -= 0.05;
    if (tmode == 0 && rt && neg_mult < 1.25) neg_mult += 0.05;
    if (ok && list_len() > 0) {
      if (tmode == 0) g_negotiate_buy(&G, sel, neg_mult, msg, sizeof msg);
      else { int r = g_sell(&G, sel); snprintf(msg, sizeof msg, r == 1 ? "Pemain dijual." : "Tidak bisa dijual."); }
      if (sel >= list_len()) sel = list_len() > 0 ? list_len() - 1 : 0;
    }
    if (back) { state = ST_HOME; sel = 4; msg[0] = 0; }
    break;
  case ST_YOUTH:
    if (up && sel > 0) sel--;
    if (dn && sel < G.nyouth - 1) sel++;
    if (ok && G.nyouth > 0) {
      int r = g_promote_youth(&G, sel);
      snprintf(msg, sizeof msg, r == 1 ? "Dipromosikan ke tim utama!" : "Skuad penuh.");
      if (sel >= G.nyouth && G.nyouth > 0) sel = G.nyouth - 1;
    }
    if (rtr) { g_generate_youth(&G, 2); snprintf(msg, sizeof msg, "Bakat muda baru ditemukan!"); }
    if (back) { state = ST_HOME; sel = 5; msg[0] = 0; }
    break;
  case ST_MONEY:
    if (up && sel > 0) sel--;
    if (dn && sel < 2) sel++;
    if (ok) { double a; if (g_sponsor(&G, sel, &a)) snprintf(msg, sizeof msg, "Masuk kas: %.1f juta", a); else snprintf(msg, sizeof msg, "Sudah ditandatangani."); }
    if (back) { state = ST_HOME; sel = 6; msg[0] = 0; }
    break;
  case ST_TABLE: if (lt || rtr) vdiv = !vdiv; if (back) { state = ST_HOME; sel = 1; msg[0] = 0; } break;
  case ST_RESULTS: if (lt || rtr) vdiv = !vdiv; if (back) { state = ST_HOME; sel = 9; msg[0] = 0; } break;
  case ST_CUP: if (back) { state = ST_HOME; sel = 7; msg[0] = 0; } break;
  case ST_EURO: if (back) { state = ST_HOME; sel = 8; msg[0] = 0; } break;
  case ST_NEWS: if (back) { state = ST_HOME; sel = 10; msg[0] = 0; } break;
  case ST_HOF: if (back) { state = ST_HOME; sel = 11; msg[0] = 0; } break;
  }
}

int main(int argc, char **argv) {
  SceCtrlData pad; unsigned prev = 0; int dirty = 1, hold = 0; char *s;
  setup_callbacks();
  pspDebugScreenInit();
  sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
  if (argc > 0 && argv[0] && strncmp(argv[0], "disc0:", 6) != 0 && (s = strrchr(argv[0], '/')) != NULL) {
    size_t n = (size_t)(s - argv[0]) + 1; if (n > 250) n = 250; memcpy(base, argv[0], n); base[n] = 0;
  } else {
    strcpy(base, "ms0:/PSP/GAME/BosBola/"); sceIoMkdir("ms0:/PSP/GAME", 0777); sceIoMkdir(base, 0777);
  }
  have_save = file_exists("save.dat");
  for (;;) {
    unsigned now, press;
    sceCtrlReadBufferPositive(&pad, 1);
    now = pad.Buttons; press = now & ~prev;
    if (now & (PSP_CTRL_UP | PSP_CTRL_DOWN)) { if (++hold > 20 && (hold % 3) == 0) press |= now & (PSP_CTRL_UP | PSP_CTRL_DOWN); } else hold = 0;
    if (press) { on_press(press); dirty = 1; }
    prev = now;
    if (dirty) {
      switch (state) {
        case ST_TITLE: draw_title(); break;
        case ST_LEAGUE: draw_league(); break;
        case ST_CLUB: draw_club(); break;
        case ST_HOME: draw_home(); break;
        case ST_TABLE: draw_table(); break;
        case ST_SQUAD: draw_squad(); break;
        case ST_TACTICS: draw_tactics(); break;
        case ST_TRANSFER: draw_transfer(); break;
        case ST_YOUTH: draw_youth(); break;
        case ST_MONEY: draw_money(); break;
        case ST_CUP: draw_cup(); break;
        case ST_EURO: draw_euro(); break;
        case ST_RESULTS: draw_results(); break;
        case ST_NEWS: draw_news(); break;
        default: draw_hof(); break;
      }
      dirty = 0;
    }
    sceDisplayWaitVblankStart();
  }
  return 0;
}
