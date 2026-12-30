#ifndef GFX_H
#define GFX_H
typedef unsigned int u32;
#define RGB(r, g, b) (0xFF000000u | ((u32)(b) << 16) | ((u32)(g) << 8) | (u32)(r))
#define SW 480
#define SH 272
void gfx_begin(u32 *fb, int stride);
void gfx_bg(int kind);
void gfx_rect(int x, int y, int w, int h, u32 c);
void gfx_rect_a(int x, int y, int w, int h, u32 c, int a);
void gfx_rrect(int x, int y, int w, int h, int r, u32 c, int a);
void gfx_frame(int x, int y, int w, int h, u32 c);
void gfx_circle(int cx, int cy, int r, u32 c, int a);
void gfx_text(int x, int y, u32 col, int scale, const char *s);
void gfx_printf(int x, int y, u32 col, int scale, const char *fmt, ...);
void gfx_printf_r(int xr, int y, u32 col, int scale, const char *fmt, ...);
void gfx_printf_c(int xc, int y, u32 col, int scale, const char *fmt, ...);
int gfx_tw(const char *s, int scale);
void gfx_crest(int x, int y, int s, int league, int idx);
void gfx_bar(int x, int y, int w, int h, int v, int vmax, u32 c);
void gfx_flag(int x, int y, int w, int h, int league);
void gfx_pitch(int x, int y, int w, int h);
#endif
