#pragma once
#include <pebble.h>

// Everything is drawn straight into the 8-bit frame buffer: backgrounds,
// sprites, shapes. Between gfx_begin() and gfx_end() the GContext
// must not be used; text is drawn after gfx_end().

#define W PBL_DISPLAY_WIDTH
#define H PBL_DISPLAY_HEIGHT
#define CX (W / 2)
#define ROUND PBL_IF_ROUND_ELSE(1, 0)

// A colour is a raw GColor8 byte; each channel is 0..3.
typedef uint8_t col;
#define RGB(r, g, b) ((col)(0xC0 | (r) << 4 | (g) << 2 | (b)))
#define BLACK RGB(0, 0, 0)
#define WHITE RGB(3, 3, 3)
#define NONE 0  // transparent / "no tint"

// A palette bitmap with its own copy of the palette, so scenes can recolour.
typedef struct {
  GBitmap *bmp;
  const uint8_t *data;
  uint16_t stride;
  uint8_t bpp;
  int16_t w, h;
  col pal[16], orig[16];
} Bmp;

void bmp_load(Bmp *b, uint32_t res);
void bmp_free(Bmp *b);

bool gfx_begin(GContext *ctx);
void gfx_end(GContext *ctx);

// Light on a picture is only a change of its palette.
enum { LIGHT_DAY, LIGHT_DIM, LIGHT_NIGHT, LIGHT_ALARM };
col lit(col c, int light);
void bmp_light(Bmp *b, int light);
void blit(const Bmp *b, int x, int y);             // whole 4-bit picture, unscaled
void blit_part(const Bmp *b, int sx, int sw, int x, int y, int y0, int y1);  // columns sx.., only screen rows y0..y1-1

// Letters of our own (fonts.h). Two colours: upper and lower half.
typedef enum { F_SMALL, F_BIG } Font;
int text_w(Font f, const char *s);
void text(Font f, const char *s, int x, int y, col top, col low, col rim);
void text_mid(Font f, const char *s, int cx, int y, col top, col low, col rim);
int chord(int y);                                  // half the width of the screen on this row

void px(int x, int y, col c);
void hline(int x0, int x1, int y, col c);          // both ends included
void hdither(int x0, int x1, int y, col c);        // every other pixel
void rect(int x, int y, int w, int h, col c);
void ell(int cx, int cy, int rx, int ry, col c);
void ell_o(int cx, int cy, int rx, int ry, col c, col outline);  // 2 px outline
void ring(int cx, int cy, int r, int thick, col c);
void poly4(GPoint a, GPoint b, GPoint c, GPoint d, col color);
void star(int cx, int cy, int r, int turn, col c, col rim);
void rrect(int x, int y, int w, int h, int r, col c);
void tri(GPoint a, GPoint b, GPoint c, col color);
void line(int x0, int y0, int x1, int y1, int thick, col c);

// Cell (sx, sy, sw, sh) centred on (cx, cy), scaled by scale/256. A tint paints
// every solid pixel in that colour; flip mirrors left-right.
void spr(const Bmp *b, int sx, int sy, int sw, int sh, int cx, int cy, int scale, bool flip, col tint);
void night(int lamp_x, int lamp_y, int lamp_r);    // moonlight over everything

void darken(int y0, int y1);                       // half as bright

int32_t isqrt(int32_t v);
int rnd(int n);                                    // 0..n-1
int clamp(int v, int lo, int hi);
int sin_s(int32_t angle, int amp);                 // amp * sin(angle)
int cos_s(int32_t angle, int amp);
