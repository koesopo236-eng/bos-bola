#include "gfx.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "font.inc"
#include "crest.inc"

static u32 *FB; static int STR = 512;
void gfx_begin(u32 *fb, int stride) { FB = fb; STR = stride; }
static void put(int x, int y, u32 c) { if (x >= 0 && y >= 0 && x < SW && y < SH) FB[y * STR + x] = c; }
static void blend(int x, int y, u32 c, int a) {
  u32 d; int r, g, b;
  if (x < 0 || y < 0 || x >= SW || y >= SH) return;
  d = FB[y * STR + x];
  r = ((int)(d & 255) * (255 - a) + (int)(c & 255) * a) / 255;
  g = ((int)((d >> 8) & 255) * (255 - a) + (int)((c >> 8) & 255) * a) / 255;
  b = ((int)((d >> 16) & 255) * (255 - a) + (int)((c >> 16) & 255) * a) / 255;
  FB[y * STR + x] = RGB(r, g, b);
}
void gfx_rect(int x, int y, int w, int h, u32 c) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) put(i, j, c); }
void gfx_rect_a(int x, int y, int w, int h, u32 c, int a) { int i, j; for (j = y; j < y + h; j++) for (i = x; i < x + w; i++) blend(i, j, c, a); }
void gfx_rrect(int x, int y, int w, int h, int r, u32 c, int a) {
  int i, j;
  for (j = 0; j < h; j++) for (i = 0; i < w; i++) {
    int dx = i < r ? r - 1 - i : i >= w - r ? i - (w - r) : -1, dy = j < r ? r - 1 - j : j >= h - r ? j - (h - r) : -1;
    if (dx >= 0 && dy >= 0 && dx * dx + dy * dy >= r * r) continue;
    blend(x + i, y + j, c, a);
  }
}
void gfx_frame(int x, int y, int w, int h, u32 c) { gfx_rect(x, y, w, 1, c); gfx_rect(x, y + h - 1, w, 1, c); gfx_rect(x, y, 1, h, c); gfx_rect(x + w - 1, y, 1, h, c); }
void gfx_circle(int cx, int cy, int r, u32 c, int a) { int i, j; for (j = -r; j <= r; j++) for (i = -r; i <= r; i++) if (i * i + j * j <= r * r) blend(cx + i, cy + j, c, a); }

static u32 mix(u32 a, u32 b, int t, int tm) {
  int r = ((int)(a & 255) * (tm - t) + (int)(b & 255) * t) / tm, g = ((int)((a >> 8) & 255) * (tm - t) + (int)((b >> 8) & 255) * t) / tm, bl = ((int)((a >> 16) & 255) * (tm - t) + (int)((b >> 16) & 255) * t) / tm;
  return RGB(r, g, bl);
}
void gfx_bg(int kind) {
  int y, x;
  for (y = 0; y < SH; y++) {
    u32 c;
    if (kind == 0) c = y < 120 ? mix(RGB(10, 24, 64), RGB(40, 120, 190), y, 120) : y < 140 ? mix(RGB(40, 120, 190), RGB(14, 46, 90), y - 120, 20) : mix(RGB(16, 90, 48), RGB(8, 44, 24), y - 140, 132);
    else c = mix(RGB(10, 26, 62), RGB(8, 20, 44), y, SH);
    for (x = 0; x < SW; x++) FB[y * STR + x] = c;
  }
  if (kind == 0) { gfx_circle(40, 112, 22, RGB(255, 255, 255), 140); gfx_circle(440, 108, 22, RGB(255, 255, 255), 140); gfx_circle(240, 100, 50, RGB(255, 255, 255), 30); }
  for (y = 0; y < SH; y += 4) gfx_rect_a(0, y, SW, 1, RGB(0, 0, 0), 28);
}

int gfx_tw(const char *s, int scale) { return (int)strlen(s) * 6 * scale; }
void gfx_text(int x, int y, u32 col, int scale, const char *s) {
  for (; *s; s++, x += 6 * scale) {
    unsigned char ch = (unsigned char)*s; int r, c, a, b;
    if (ch < 32 || ch > 126) continue;
    for (r = 0; r < 10; r++) { unsigned bits = FONT[ch - 32][r];
      for (c = 0; c < 6; c++) if (bits & (1u << (5 - c))) for (a = 0; a < scale; a++) for (b = 0; b < scale; b++) put(x + c * scale + a, y + r * scale + b, col); }
  }
}
void gfx_printf(int x, int y, u32 col, int scale, const char *fmt, ...) { char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); gfx_text(x, y, col, scale, b); }
void gfx_printf_r(int xr, int y, u32 col, int scale, const char *fmt, ...) { char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); gfx_text(xr - gfx_tw(b, scale), y, col, scale, b); }
void gfx_printf_c(int xc, int y, u32 col, int scale, const char *fmt, ...) { char b[160]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); gfx_text(xc - gfx_tw(b, scale) / 2, y, col, scale, b); }

static int in_shield(int i, int j, int s) {
  int u2, hw2;  /* skala x100 */
  if (i < 0 || j < 0 || i >= s || j >= s) return 0;
  u2 = ((2 * i + 1) * 100) / s - 100; if (u2 < 0) u2 = -u2;
  if (j * 100 < 55 * s) return 1;
  { int t = ((j * 100 / s) - 55) * 100 / 45; if (t > 100) t = 100; if (t < 0) t = 0; hw2 = 100 - (t * t) / 100 - t / 5; if (hw2 < 0) hw2 = 0; }
  return u2 <= hw2;
}
void gfx_crest(int x, int y, int s, int league, int idx) {
  int i, j; u32 c1 = 0xFF000000u | CRD[league & 1][idx].c1, c2 = 0xFF000000u | CRD[league & 1][idx].c2; int pat = CRD[league & 1][idx].pat;
  for (j = 0; j < s; j++) for (i = 0; i < s; i++) {
    u32 c;
    if (!in_shield(i, j, s)) continue;
    switch (pat) { case 1: c = ((i * 5 / s) & 1) ? c2 : c1; break; case 2: c = i < s / 2 ? c1 : c2; break; case 3: c = j * 100 < 38 * s ? c2 : c1; break; case 4: c = ((j * 4 / s) & 1) ? c2 : c1; break; default: c = c1; }
    if (!in_shield(i - 1, j, s) || !in_shield(i + 1, j, s) || !in_shield(i, j - 1, s) || !in_shield(i, j + 1, s)) c = s >= 14 ? RGB(240, 240, 245) : RGB(20, 24, 40);
    put(x + i, y + j, c);
  }
  if (s >= 20) {
    const char *lb = CRD[league & 1][idx].lb; int sc = s >= 46 ? 2 : 1, w = gfx_tw(lb, sc); u32 mid = pat == 3 ? c1 : pat == 2 ? c1 : c1;
    int lum = (int)((mid & 255) * 30 + ((mid >> 8) & 255) * 59 + ((mid >> 16) & 255) * 11) / 100;
    if (w <= s - 6) {
      int tx = x + (s - w) / 2, ty = y + s * 38 / 100 - 3 * sc;
      if (pat != 0) { gfx_rect_a(tx - 1, ty + 1 * sc, w + 2, 8 * sc, RGB(0, 0, 0), 150); gfx_text(tx, ty, RGB(255, 255, 255), sc, lb); }
      else gfx_text(tx, ty, lum > 140 ? RGB(10, 14, 30) : RGB(255, 255, 255), sc, lb);
    }
  }
}
void gfx_bar(int x, int y, int w, int h, int v, int vmax, u32 c) {
  int f = vmax > 0 ? w * (v < 0 ? 0 : v > vmax ? vmax : v) / vmax : 0;
  gfx_rect_a(x, y, w, h, RGB(0, 0, 0), 120); gfx_rect(x, y, f, h, c);
}
void gfx_flag(int x, int y, int w, int h, int league) {
  if (league == 0) { gfx_rect(x, y, w, h, RGB(255, 255, 255)); gfx_rect(x + w / 2 - h / 10, y, h / 5, h, RGB(206, 17, 36)); gfx_rect(x, y + h / 2 - h / 10, w, h / 5, RGB(206, 17, 36)); }
  else { gfx_rect(x, y, w, h, RGB(200, 16, 46)); gfx_rect(x, y + h / 4, w, h / 2, RGB(255, 196, 0)); }
  gfx_frame(x, y, w, h, RGB(255, 255, 255));
}
void gfx_pitch(int x, int y, int w, int h) {
  int i;
  for (i = 0; i < 10; i++) gfx_rect(x + i * w / 10, y, (i + 1) * w / 10 - i * w / 10, h, i & 1 ? RGB(30, 130, 56) : RGB(36, 144, 62));
  gfx_frame(x, y, w, h, RGB(235, 245, 235)); gfx_rect(x + w / 2, y, 1, h, RGB(235, 245, 235));
  gfx_frame(x, y + h / 4, w / 7, h / 2, RGB(235, 245, 235)); gfx_frame(x + w - w / 7, y + h / 4, w / 7, h / 2, RGB(235, 245, 235));
  { int r = h / 6, cx = x + w / 2, cy = y + h / 2, a, b; for (a = -r; a <= r; a++) for (b = -r; b <= r; b++) { int d = a * a + b * b; if (d <= r * r && d >= (r - 1) * (r - 1)) put(cx + a, cy + b, RGB(235, 245, 235)); } }
}
