/* Bos Bola untuk PSP v2: tampilan teks memakai pspDebugScreen (tanpa library grafis). */
#include <pspkernel.h>
#include <pspge.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "game.h"
#include "gfx.h"
#include "ui.h"

#ifdef HOST_TEST
#define UNCACHED(p) ((uintptr_t)(p))
#else
#define UNCACHED(p) ((uintptr_t)(p) | 0x40000000u)
#endif
PSP_MODULE_INFO("BosBola", 0, 1, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);


static int exit_cb(int a, int b, void *c) { (void)a; (void)b; (void)c; sceKernelExitGame(); return 0; }
static int cb_thread(SceSize args, void *argp) { int id = sceKernelCreateCallback("Exit", exit_cb, NULL); (void)args; (void)argp; sceKernelRegisterExitCallback(id); sceKernelSleepThreadCB(); return 0; }
static void setup_callbacks(void) { int t = sceKernelCreateThread("cb", cb_thread, 0x11, 0xFA0, 0, 0); if (t >= 0) sceKernelStartThread(t, 0, 0); }

static char base[256];
static Game G;
static Ui U;
static int have_save = 0;
static int list_len(void) { int tmp[30][2]; return U.tmode == 0 ? G.nmk : U.tmode == 2 ? g_loan_list(&G, tmp, 30) : G.c[G.me].n; }
static int mydiv_(void) { return G.c[G.me].div; }

static void path(char *out, const char *name) { snprintf(out, 300, "%s%s", base, name); }
static int file_exists(const char *name) { char p[300]; FILE *f; path(p, name); f = fopen(p, "rb"); if (f) fclose(f); return f != NULL; }

static void do_import(void) {
  char p[300]; FILE *f; long n; char *buf; int ok, bad = 0;
  path(p, "pemain.csv");
  f = fopen(p, "rb");
  if (!f) f = fopen("disc0:/PSP_GAME/USRDIR/pemain.csv", "rb");
  if (!f) { snprintf(U.msg, sizeof U.msg, "pemain.csv tidak ditemukan; memakai pemain kosong"); return; }
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  if (n <= 0 || n > 600000) { fclose(f); snprintf(U.msg, sizeof U.msg, "pemain.csv kosong atau terlalu besar"); return; }
  buf = (char *)malloc((size_t)n + 1);
  if (!buf) { fclose(f); snprintf(U.msg, sizeof U.msg, "memori tidak cukup"); return; }
  n = (long)fread(buf, 1, (size_t)n, f); buf[n] = 0; fclose(f);
  ok = g_import(&G, buf, &bad); free(buf);
  snprintf(U.msg, sizeof U.msg, "Impor: %d pemain masuk, %d baris dilewati", ok, bad);
}

static void goto_state(int s) { U.state = s; U.sel = 0; U.scroll = 0; U.msg[0] = 0; }
static void do_save(void) {
  char p[300]; int ok;
  path(p, "save.dat"); ok = g_save(&G, p);
  if (ok) have_save = 1;
  snprintf(U.msg, sizeof U.msg, ok ? "Tersimpan." : "Gagal menyimpan.");
}
static void keep_msg_state(int s) { char keep[96]; strcpy(keep, U.msg); goto_state(s); strcpy(U.msg, keep); }

static void on_press(unsigned b) {
  int up = b & PSP_CTRL_UP, dn = b & PSP_CTRL_DOWN, ok = b & PSP_CTRL_CROSS, back = b & PSP_CTRL_CIRCLE, lr = b & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER);
  switch (U.state) {
  case ST_TITLE:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < 2) U.sel++;
    if (ok) {
      if (U.sel == 0 && have_save) { char p[300]; path(p, "save.dat"); if (g_load(&G, p)) { U.league = G.league; goto_state(ST_HOME); } else snprintf(U.msg, sizeof U.msg, "Simpanan rusak atau dari versi lama."); }
      else if (U.sel == 1) goto_state(ST_LEAGUE);
      else if (U.sel == 2) snprintf(U.msg, sizeof U.msg, "Taruh pemain.csv di folder yang sama dengan EBOOT.PBP");
    }
    break;
  case ST_LEAGUE:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < 1) U.sel++;
    if (ok) { U.league = U.sel; goto_state(ST_CLUB); }
    if (back) goto_state(ST_TITLE);
    break;
  case ST_CLUB:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < g_club_count(U.league) - 1) U.sel++;
    if (ok) { g_new(&G, U.league, U.sel, (unsigned)sceKernelGetSystemTimeLow() | 1u); do_import(); keep_msg_state(ST_HOME); }
    if (back) goto_state(ST_LEAGUE);
    break;
  case ST_HOME:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < NHOME - 1) U.sel++;
    if (ok) {
      switch (U.sel) {
      case 0: if (g_finished(&G)) { g_next_season(&G); snprintf(U.msg, sizeof U.msg, "Musim %d dimulai. Cek berita, kontrak, dan pinjaman.", G.season); } else { g_play_week(&G); snprintf(U.msg, sizeof U.msg, G.noff > 0 ? "Pekan %d dimainkan. Ada tawaran masuk!" : "Pekan %d dimainkan.", G.lastweek + 1); } break;
      case 1: U.vdiv = mydiv_(); goto_state(ST_TABLE); break;
      case 2: goto_state(ST_SQUAD); break;
      case 3: G.form = (G.form + 1) % NFORM; snprintf(U.msg, sizeof U.msg, "Formasi: %s", g_form_name(G.form)); break;
      case 4: G.tact = (G.tact + 1) % 3; snprintf(U.msg, sizeof U.msg, "Taktik: %s", g_tact_name(G.tact)); break;
      case 5: U.tmode = 0; goto_state(ST_TRANSFER); break;
      case 6: goto_state(ST_OFFERS); break;
      case 7: goto_state(ST_MONEY); break;
      case 8: goto_state(ST_CUP); break;
      case 9: goto_state(ST_NEWS); break;
      case 10: goto_state(ST_HOF); break;
      case 11: U.vdiv = mydiv_(); goto_state(ST_RESULTS); break;
      case 12: do_import(); break;
      default: do_save(); keep_msg_state(ST_TITLE); break;
      }
    }
    break;
  case ST_SQUAD:
    if (b & PSP_CTRL_TRIANGLE) U.sqview = !U.sqview;
    if (b & PSP_CTRL_SQUARE) { int r = g_pin(&G, U.sel); snprintf(U.msg, sizeof U.msg, r == 1 ? "Masuk susunan utama (aktifkan manual dengan L)." : r == 2 ? "Dibangkukan." : "Kembali otomatis."); }
    if (b & PSP_CTRL_LTRIGGER) { G.manual = !G.manual; snprintf(U.msg, sizeof U.msg, "Susunan pemain: %s", G.manual ? "MANUAL" : "OTOMATIS"); }
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < G.c[G.me].n - 1) U.sel++;
    if (ok) { double cost = 0; int r = g_renew(&G, U.sel, &cost);
      if (r == 1) snprintf(U.msg, sizeof U.msg, "Kontrak diperpanjang 3 musim (%.1f juta).", cost);
      else if (r == -1) snprintf(U.msg, sizeof U.msg, "Kas tidak cukup (%.1f juta).", cost);
      else snprintf(U.msg, sizeof U.msg, "Perpanjangan hanya untuk kontrak sisa 1 musim."); }
    if (back) { U.state = ST_HOME; U.sel = 2; U.msg[0] = 0; }
    break;
  case ST_TABLE: if (lr) U.vdiv = !U.vdiv; if (back) { U.state = ST_HOME; U.sel = 1; U.msg[0] = 0; } break;
  case ST_RESULTS: if (lr) U.vdiv = !U.vdiv; if (back) { U.state = ST_HOME; U.sel = 11; U.msg[0] = 0; } break;
  case ST_TRANSFER:
    if (b & PSP_CTRL_LTRIGGER) { U.tmode = (U.tmode + 3) % 4; U.sel = 0; U.msg[0] = 0; }
    if (b & PSP_CTRL_RTRIGGER) { U.tmode = (U.tmode + 1) % 4; U.sel = 0; U.msg[0] = 0; }
    if (b & PSP_CTRL_SQUARE) { U.offer = U.offer == 80 ? 90 : U.offer == 90 ? 100 : 80; }
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < list_len() - 1) U.sel++;
    if (ok && list_len() > 0) {
      int r; double fee = 0;
      if (U.tmode == 0) {
        r = g_buy_offer(&G, U.sel, U.offer);
        snprintf(U.msg, sizeof U.msg, r == 1 ? "Pemain dibeli." : r == 0 ? "Tawaran ditolak. Coba naikkan." : r == -1 ? "Kas tidak cukup." : "Skuad penuh (maks %d).", MAXP);
      } else if (U.tmode == 1) {
        r = g_sell(&G, U.sel);
        snprintf(U.msg, sizeof U.msg, r == 1 ? "Pemain dijual." : r == 0 ? "Pemain kosong tidak bisa dijual." : r == -3 ? "Pemain pinjaman tidak bisa dijual." : r == -1 ? "Skuad minimal 15 pemain." : "Posisi itu sudah di batas minimum.");
      } else if (U.tmode == 2) {
        int L[30][2], n = g_loan_list(&G, L, 30);
        r = U.sel < n ? g_loan_in(&G, L[U.sel][0], L[U.sel][1], &fee) : 0;
        if (r == 1) snprintf(U.msg, sizeof U.msg, "Dipinjam sampai akhir musim (biaya %.1f juta).", fee);
        else snprintf(U.msg, sizeof U.msg, r == -1 ? "Kas tidak cukup." : r == -2 ? "Maks 3 pinjaman atau skuad penuh." : "Tidak bisa dipinjam.");
      } else {
        r = g_loan_out(&G, U.sel, &fee);
        if (r == 1) snprintf(U.msg, sizeof U.msg, "Dipinjamkan sampai akhir musim (+%.1f juta).", fee);
        else snprintf(U.msg, sizeof U.msg, r == -1 ? "Skuad atau posisi sudah di batas minimum." : "Pemain ini tidak bisa dipinjamkan.");
      }
      if (U.sel >= list_len()) U.sel = list_len() > 0 ? list_len() - 1 : 0;
    }
    if (back) { U.state = ST_HOME; U.sel = 5; U.msg[0] = 0; }
    break;
  case ST_OFFERS:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < G.noff - 1) U.sel++;
    if (ok && G.noff > 0) { int r = g_offer_accept(&G, U.sel); snprintf(U.msg, sizeof U.msg, r == 1 ? "Pemain dijual." : r == -1 ? "Tidak bisa dijual: skuad atau posisi di batas minimum." : r == -2 ? "Klub itu tidak punya cukup dana lagi." : "Tawaran sudah tidak berlaku."); }
    if ((b & PSP_CTRL_SQUARE) && G.noff > 0) { g_offer_reject(&G, U.sel); snprintf(U.msg, sizeof U.msg, "Tawaran ditolak."); }
    if (U.sel >= G.noff) U.sel = G.noff > 0 ? G.noff - 1 : 0;
    if (back) { U.state = ST_HOME; U.sel = 6; U.msg[0] = 0; }
    break;
  case ST_MONEY:
    if (up && U.sel > 0) U.sel--;
    if (dn && U.sel < 2) U.sel++;
    if (ok) { double a; if (g_sponsor(&G, U.sel, &a)) snprintf(U.msg, sizeof U.msg, "Masuk kas: %.1f juta", a); else snprintf(U.msg, sizeof U.msg, "Sponsor ini sudah ditandatangani musim ini."); }
    if (back) { U.state = ST_HOME; U.sel = 7; U.msg[0] = 0; }
    break;
  case ST_CUP: if (back) { U.state = ST_HOME; U.sel = 8; U.msg[0] = 0; } break;
  case ST_NEWS: if (back) { U.state = ST_HOME; U.sel = 9; U.msg[0] = 0; } break;
  case ST_HOF: if (back) { U.state = ST_HOME; U.sel = 10; U.msg[0] = 0; } break;
  }
}

int main(int argc, char **argv) {
  SceCtrlData pad; unsigned prev = 0; int dirty = 1, hold = 0, buf = 0; char *s;
  char *vram = (char *)sceGeEdramGetAddr();
  setup_callbacks();
  sceDisplaySetMode(0, 480, 272);
  sceCtrlSetSamplingCycle(0); sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
  memset(&U, 0, sizeof U); U.offer = 100;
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
      char *page = vram + (buf ? 0x88000 : 0);
      gfx_begin((u32 *)UNCACHED(page), 512);
      ui_draw(&U, &G, have_save);
      sceDisplaySetFrameBuf(page, 512, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
      buf ^= 1; dirty = 0;
    }
    sceDisplayWaitVblankStart();
  }
  return 0;
}
