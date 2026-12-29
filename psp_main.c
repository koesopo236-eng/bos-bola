/* Bos Bola untuk PSP v2: tampilan teks memakai pspDebugScreen (tanpa library grafis). */
#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"

PSP_MODULE_INFO("BosBola", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

#define P pspDebugScreenPrintf
#define COL(c) pspDebugScreenSetTextColor(c)
#define WHITE 0xFFFFFFFF
#define YELLOW 0xFF00FFFF
#define CYAN 0xFFFFFF00
#define GREY 0xFF999999
#define RED 0xFF5555FF
#define GREEN 0xFF55FF55

static int exit_cb(int a, int b, void *c) { (void)a; (void)b; (void)c; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) { int id = sceKernelCreateCallback("Exit", exit_cb, NULL); (void)args; (void)argp; sceKernelRegisterExitCallback(id); sceKernelSleepThreadCB(); return 0; }
static void setup_callbacks(void) { int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0); if (t >= 0) sceKernelStartThread(t, 0, 0); }

enum { ST_TITLE, ST_LEAGUE, ST_CLUB, ST_HOME, ST_TABLE, ST_SQUAD, ST_RESULTS, ST_TRANSFER, ST_MONEY, ST_CUP };
#define NHOME 10
static char base[256], msg[96];
static Game G;
static int state = ST_TITLE, sel = 0, scroll = 0, league = 0, have_save = 0, vdiv = 0, tmode = 0;

static void path(char *out, const char *name) { snprintf(out, 300, "%s%s", base, name); }
static int file_exists(const char *name) { char p[300]; FILE *f; path(p, name); f = fopen(p, "rb"); if (f) fclose(f); return f != NULL; }

static void do_import(void) {
  char p[300]; FILE *f; long n; char *buf; int ok, bad = 0;
  path(p, "pemain.csv");
  f = fopen(p, "rb");
  if (!f) f = fopen("disc0:/PSP_GAME/USRDIR/pemain.csv", "rb");
  if (!f) { snprintf(msg, sizeof msg, "pemain.csv tidak ditemukan; memakai pemain kosong"); return; }
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  if (n <= 0 || n > 600000) { fclose(f); snprintf(msg, sizeof msg, "pemain.csv kosong atau terlalu besar"); return; }
  buf = (char *)malloc((size_t)n + 1);
  if (!buf) { fclose(f); snprintf(msg, sizeof msg, "memori tidak cukup"); return; }
  n = (long)fread(buf, 1, (size_t)n, f); buf[n] = 0; fclose(f);
  ok = g_import(&G, buf, &bad); free(buf);
  snprintf(msg, sizeof msg, "Impor: %d pemain masuk, %d baris dilewati", ok, bad);
}

static void header(const char *t) { pspDebugScreenClear(); pspDebugScreenSetXY(0, 0); COL(CYAN); P(" BOS BOLA  -  %s\n", t); COL(GREY); P("--------------------------------------------------------------------\n"); COL(WHITE); }
static void footer(const char *keys) { pspDebugScreenSetXY(0, 32); COL(GREY); P("%s", keys); pspDebugScreenSetXY(0, 33); COL(YELLOW); P("%.66s", msg); COL(WHITE); }
static int top_of(int s, int rows, int n) { int t = s - rows / 2; if (t > n - rows) t = n - rows; if (t < 0) t = 0; return t; }
static int mydiv(void) { return G.c[G.me].div; }

static void draw_title(void) {
  static const char *it[3] = { "Lanjutkan", "Permainan baru", "Cara impor pemain" };
  int i;
  header("MENU UTAMA");
  P("\n   Manajer sepak bola: Liga Inggris dan Liga Spanyol\n\n");
  for (i = 0; i < 3; i++) { if (i == 0 && !have_save) COL(GREY); else COL(i == sel ? YELLOW : WHITE); P("   %c %s\n", i == sel ? '>' : ' ', it[i]); }
  COL(GREY);
  P("\n   Pemain diisi dari file pemain.csv di folder game:\n   nama,posisi,rating,tahun lahir,klub,negara\n   Klub yang tidak ada di game = pemain masuk pasar transfer.\n   Tanpa file itu, semua slot diisi pemain \"(kosong)\".\n");
  footer("Atas/Bawah: pilih   X: oke   HOME: keluar");
}
static void draw_league(void) {
  int i; header("PILIH LIGA");
  P("\n"); for (i = 0; i < 2; i++) { COL(i == sel ? YELLOW : WHITE); P("   %c %s (%s dan %s)\n", i == sel ? '>' : ' ', g_league_name(i), g_div_name(i, 0), g_div_name(i, 1)); }
  footer("Atas/Bawah: pilih   X: oke   O: kembali");
}
static void draw_club(void) {
  int n = g_club_count(league), t = top_of(sel, 28, n), i; header("PILIH KLUB");
  for (i = t; i < n && i < t + 28; i++) {
    if (i == 0 || i == 20) { COL(CYAN); P("   -- %s --\n", g_div_name(league, i >= 20)); }
    COL(i == sel ? YELLOW : WHITE); P(" %c %-22s %d\n", i == sel ? '>' : ' ', g_club_name(league, i), g_club_rating(league, i));
  }
  footer("Atas/Bawah: pilih   X: latih klub ini   O: kembali");
}
static void draw_home(void) {
  static const char *it[NHOME] = { "Mainkan pekan", "Klasemen", "Skuad", "Formasi", "Transfer", "Keuangan", "Piala", "Hasil pekan lalu", "Impor ulang pemain.csv", "Simpan dan menu utama" };
  int i, idx[24], pos = 0, d = mydiv(), m; char buf[48];
  header(G.c[G.me].name);
  g_table(&G, d, idx); for (i = 0; i < G.nd[d]; i++) if (idx[i] == G.me) pos = i + 1;
  P("\n   Musim %d   Pekan %d/%d   %s   Peringkat %d   Poin %d\n   Kas: %.1f juta   Formasi %s   Piala: %s\n\n", G.season, G.week, g_season_weeks(&G), g_div_name(league, d), pos, G.c[G.me].pts, G.budget, g_form_name(G.form), g_cup_status(&G));
  if (!g_finished(&G)) {
    if (G.week < g_weeks(&G, d)) { for (m = 0; m < G.nd[d] / 2; m++) if (G.fix[d][G.week][m][0] == G.me || G.fix[d][G.week][m][1] == G.me) P("   Laga berikut: %s vs %s\n\n", G.c[G.fix[d][G.week][m][0]].name, G.c[G.fix[d][G.week][m][1]].name); }
    else P("   Ligamu sudah selesai; pekan tersisa untuk divisi lain.\n\n");
  } else { int t0[24]; g_table(&G, d, t0); COL(GREEN); P("   MUSIM SELESAI. Juara %s: %s\n\n", g_div_name(league, d), G.c[t0[0]].name); COL(WHITE); }
  for (i = 0; i < NHOME; i++) { snprintf(buf, sizeof buf, "%s", i == 0 && g_finished(&G) ? "Mulai musim baru" : it[i]); COL(i == sel ? YELLOW : WHITE); P("   %c %s\n", i == sel ? '>' : ' ', buf); }
  footer("Atas/Bawah: pilih   X: oke");
}
static void draw_table(void) {
  int i, idx[24]; char t[48]; snprintf(t, sizeof t, "KLASEMEN %s", g_div_name(league, vdiv)); header(t);
  COL(GREY); P("  #  Klub                  M  M  S  K  GM  GK   P\n"); g_table(&G, vdiv, idx);
  for (i = 0; i < G.nd[vdiv]; i++) { const Club *c = &G.c[idx[i]]; COL(idx[i] == G.me ? YELLOW : i < 3 ? GREEN : i >= G.nd[vdiv] - 3 ? RED : WHITE);
    P(" %2d  %-20.20s %2d %2d %2d %2d %3d %3d %3d\n", i + 1, c->name, c->pl, c->w, c->d, c->l, c->gf, c->ga, c->pts); }
  footer("L/R: ganti divisi   O: kembali");
}
static void draw_squad(void) {
  const Club *c = &G.c[G.me]; int xi[11], nx = g_xi(c, G.form, xi), i, r = 0; char t[48]; snprintf(t, sizeof t, "SKUAD  (%s, %d pemain)", g_form_name(G.form), c->n); header(t);
  COL(GREY); P("    Pos  Nama                        Rtg Umur Gol   (* = susunan utama)\n");
  for (i = scroll; i < c->n && r < 26; i++, r++) { int k, in = 0; for (k = 0; k < nx; k++) if (xi[k] == i) in = 1;
    COL(c->p[i].gen ? GREY : in ? YELLOW : WHITE);
    P("  %c %-3s  %-26.26s %3d  %3d %3d\n", in ? '*' : ' ', c->p[i].det, c->p[i].name, c->p[i].ovr, G.season - c->p[i].born, c->p[i].goals); }
  footer("Atas/Bawah: gulir   O: kembali");
}
static void draw_results(void) {
  int m; char t[48]; snprintf(t, sizeof t, "HASIL PEKAN LALU - %s", g_div_name(league, vdiv)); header(t);
  if (G.lastweek < 0) { P("\n   Belum ada pertandingan.\n"); }
  else { P("\n   Pekan %d\n\n", G.lastweek + 1);
    if (G.lastweek >= g_weeks(&G, vdiv)) P("   Divisi ini sudah selesai.\n");
    else for (m = 0; m < G.nd[vdiv] / 2; m++) { const Res *r = &G.last[vdiv][m]; COL(r->h == G.me || r->a == G.me ? YELLOW : WHITE);
      P("   %-20.20s %d - %d  %-20.20s\n", G.c[r->h].name, r->hg, r->ag, G.c[r->a].name); } }
  footer("L/R: ganti divisi   O: kembali");
}
static int list_len(void) { return tmode == 0 ? G.nmk : G.c[G.me].n; }
static void draw_transfer(void) {
  int n = list_len(), t = top_of(sel, 24, n), i; const Club *c = &G.c[G.me];
  header(tmode == 0 ? "TRANSFER: BELI" : "TRANSFER: JUAL");
  COL(CYAN); P(" Kas %.1f juta   Skuad %d/%d      [L/R: ganti beli/jual]\n", G.budget, c->n, MAXP);
  COL(GREY); P("    Pos  Nama                       Rtg Umur  Harga\n");
  if (n == 0) { COL(WHITE); P("\n   %s\n", tmode == 0 ? "Pasar kosong. Impor pemain dengan klub di luar game." : "Tidak ada pemain."); }
  for (i = t; i < n && i < t + 24; i++) { const Player *p = tmode == 0 ? &G.mk[i] : &c->p[i]; double v = g_value(&G, p) * (tmode == 0 ? 1.1 : 0.8);
    COL(i == sel ? YELLOW : p->gen ? GREY : WHITE);
    P(" %c %-3s  %-25.25s %3d  %3d %6.1f\n", i == sel ? '>' : ' ', p->det, p->name, p->ovr, G.season - p->born, v); }
  footer("Atas/Bawah: pilih   X: beli/jual   O: kembali");
}
static void draw_money(void) {
  int k; header("KEUANGAN");
  P("\n   Kas: %.1f juta\n   Gaji per pekan: %.2f juta\n\n", G.budget, g_wage(&G.c[G.me]));
  COL(CYAN); P("   Sponsor (uang satu musim langsung masuk kas):\n\n");
  for (k = 0; k < 3; k++) { int signed_ = G.spon & (1 << k); COL(signed_ ? GREY : k == sel ? YELLOW : WHITE);
    P("   %c %-22s %5.1f juta  %s\n", k == sel ? '>' : ' ', g_sponsor_name(k), g_sponsor_offer(&G, k), signed_ ? "(sudah)" : ""); }
  COL(GREY); P("\n   Pemasukan tiap pekan: hak siar + tiket laga kandang.\n   Piala: hadiah kecil tiap menang, besar untuk juara.\n");
  footer("Atas/Bawah: pilih   X: tanda tangan   O: kembali");
}
static void draw_cup(void) {
  int i; header("PIALA");
  P("\n   Status klubmu: %s\n   Klub tersisa: %d\n\n", g_cup_status(&G), G.cup_n);
  if (G.cup_nl == 0) P("   Belum ada ronde dimainkan (ronde: pekan 5, 10, 15, 20, 25, 30).\n");
  else { COL(CYAN); P("   Ronde terakhir:\n"); for (i = 0; i < G.cup_nl; i++) { const Res *r = &G.cup_last[i]; COL(r->h == G.me || r->a == G.me ? YELLOW : WHITE); P("   %-20.20s %d - %d  %-20.20s\n", G.c[r->h].name, r->hg, r->ag, G.c[r->a].name); } }
  footer("O: kembali");
}

static void goto_state(int s) { state = s; sel = 0; scroll = 0; msg[0] = 0; }
static void do_save(void) {
  char p[300]; int ok;
  path(p, "save.dat"); ok = g_save(&G, p);
  if (ok) have_save = 1;
  snprintf(msg, sizeof msg, ok ? "Tersimpan." : "Gagal menyimpan.");
}
static void keep_msg_state(int s) { char keep[96]; strcpy(keep, msg); goto_state(s); strcpy(msg, keep); }

static void on_press(unsigned b) {
  int up = b & PSP_CTRL_UP, dn = b & PSP_CTRL_DOWN, ok = b & PSP_CTRL_CROSS, back = b & PSP_CTRL_CIRCLE, lr = b & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER);
  switch (state) {
  case ST_TITLE:
    if (up && sel > 0) sel--;
    if (dn && sel < 2) sel++;
    if (ok) {
      if (sel == 0 && have_save) { char p[300]; path(p, "save.dat"); if (g_load(&G, p)) { league = G.league; goto_state(ST_HOME); } else snprintf(msg, sizeof msg, "Simpanan rusak atau dari versi lama."); }
      else if (sel == 1) goto_state(ST_LEAGUE);
      else if (sel == 2) snprintf(msg, sizeof msg, "Taruh pemain.csv di folder yang sama dengan EBOOT.PBP");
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
      if (sel == 0) { if (g_finished(&G)) { g_next_season(&G); snprintf(msg, sizeof msg, "Musim %d dimulai. Promosi dan degradasi sudah diproses.", G.season); } else { g_play_week(&G); snprintf(msg, sizeof msg, "Pekan %d dimainkan.", G.lastweek + 1); } }
      else if (sel == 1) { vdiv = mydiv(); goto_state(ST_TABLE); }
      else if (sel == 2) goto_state(ST_SQUAD);
      else if (sel == 3) { G.form = (G.form + 1) % NFORM; snprintf(msg, sizeof msg, "Formasi: %s", g_form_name(G.form)); }
      else if (sel == 4) { tmode = 0; goto_state(ST_TRANSFER); }
      else if (sel == 5) goto_state(ST_MONEY);
      else if (sel == 6) goto_state(ST_CUP);
      else if (sel == 7) { vdiv = mydiv(); goto_state(ST_RESULTS); }
      else if (sel == 8) do_import();
      else if (sel == 9) { do_save(); keep_msg_state(ST_TITLE); }
    }
    break;
  case ST_SQUAD:
    if (up && scroll > 0) scroll--;
    if (dn && scroll < G.c[G.me].n - 1) scroll++;
    if (back) { state = ST_HOME; sel = 2; msg[0] = 0; }
    break;
  case ST_TABLE: if (lr) vdiv = !vdiv; if (back) { state = ST_HOME; sel = 1; msg[0] = 0; } break;
  case ST_RESULTS: if (lr) vdiv = !vdiv; if (back) { state = ST_HOME; sel = 7; msg[0] = 0; } break;
  case ST_TRANSFER:
    if (lr) { tmode = !tmode; sel = 0; msg[0] = 0; }
    if (up && sel > 0) sel--;
    if (dn && sel < list_len() - 1) sel++;
    if (ok && list_len() > 0) {
      int r = tmode == 0 ? g_buy(&G, sel) : g_sell(&G, sel);
      if (r == 1) snprintf(msg, sizeof msg, tmode == 0 ? "Pemain dibeli." : "Pemain dijual.");
      else if (r == -1 && tmode == 0) snprintf(msg, sizeof msg, "Kas tidak cukup.");
      else if (r == -2 && tmode == 0) snprintf(msg, sizeof msg, "Skuad penuh (maks %d).", MAXP);
      else if (tmode == 1) snprintf(msg, sizeof msg, r == 0 ? "Pemain kosong tidak bisa dijual." : r == -1 ? "Skuad minimal 15 pemain." : "Posisi itu sudah di batas minimum.");
      if (sel >= list_len()) sel = list_len() > 0 ? list_len() - 1 : 0;
    }
    if (back) { state = ST_HOME; sel = 4; msg[0] = 0; }
    break;
  case ST_MONEY:
    if (up && sel > 0) sel--;
    if (dn && sel < 2) sel++;
    if (ok) { double a; if (g_sponsor(&G, sel, &a)) snprintf(msg, sizeof msg, "Masuk kas: %.1f juta", a); else snprintf(msg, sizeof msg, "Sponsor ini sudah ditandatangani musim ini."); }
    if (back) { state = ST_HOME; sel = 5; msg[0] = 0; }
    break;
  case ST_CUP: if (back) { state = ST_HOME; sel = 6; msg[0] = 0; } break;
  }
}

int main(int argc, char **argv) {
  SceCtrlData pad; unsigned prev = 0; int dirty = 1, hold = 0; char *s;
  setup_callbacks();
  pspDebugScreenInit();
  sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
  /* Dari ISO/UMD (disc0:) folder game hanya-baca, jadi simpanan dan pemain.csv ada di memory stick. */
  if (argc > 0 && argv[0] && strncmp(argv[0], "disc0:", 6) != 0 && (s = strrchr(argv[0], '/')) != NULL) { size_t n = (size_t)(s - argv[0]) + 1; if (n > 250) n = 250; memcpy(base, argv[0], n); base[n] = 0; }
  else { strcpy(base, "ms0:/PSP/GAME/BosBola/"); sceIoMkdir("ms0:/PSP/GAME", 0777); sceIoMkdir(base, 0777); }
  have_save = file_exists("save.dat");
  for (;;) {
    unsigned now, press;
    sceCtrlReadBufferPositive(&pad, 1);
    now = pad.Buttons; press = now & ~prev;
    if (now & (PSP_CTRL_UP | PSP_CTRL_DOWN)) { if (++hold > 20 && (hold % 3) == 0) press |= now & (PSP_CTRL_UP | PSP_CTRL_DOWN); } else hold = 0;
    if (press) { on_press(press); dirty = 1; }
    prev = now;
    if (dirty) {
      switch (state) { case ST_TITLE: draw_title(); break; case ST_LEAGUE: draw_league(); break; case ST_CLUB: draw_club(); break;
        case ST_HOME: draw_home(); break; case ST_TABLE: draw_table(); break; case ST_SQUAD: draw_squad(); break; case ST_RESULTS: draw_results(); break;
        case ST_TRANSFER: draw_transfer(); break; case ST_MONEY: draw_money(); break; default: draw_cup(); }
      dirty = 0;
    }
    sceDisplayWaitVblankStart();
  }
  return 0;
}
