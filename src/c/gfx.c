#include "gfx.h"
#include "fonts.h"

static GBitmap *s_fb;
static uint8_t *s_row[H];
static int16_t s_min[H], s_max[H];

int32_t isqrt(int32_t v) {
  if (v <= 0) return 0;
  int32_t r = 0, bit = 1 << 28;
  while (bit > v) bit >>= 2;
  while (bit) {
    if (v >= r + bit) {
      v -= r + bit;
      r = (r >> 1) + bit;
    } else {
      r >>= 1;
    }
    bit >>= 2;
  }
  return r;
}

int rnd(int n) { return n > 0 ? rand() % n : 0; }
int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
int sin_s(int32_t a, int amp) { return sin_lookup(a & 0xFFFF) * amp / TRIG_MAX_RATIO; }
int cos_s(int32_t a, int amp) { return cos_lookup(a & 0xFFFF) * amp / TRIG_MAX_RATIO; }

// ---------------------------------------------------------------------------
// Bitmaps
// ---------------------------------------------------------------------------
void bmp_load(Bmp *b, uint32_t res) {
  bmp_free(b);
  b->bmp = gbitmap_create_with_resource(res);
  if (!b->bmp) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "NO ROOM for picture %d, heap free %d", (int)res, (int)heap_bytes_free());
    return;
  }
  b->data = gbitmap_get_data(b->bmp);
  b->stride = gbitmap_get_bytes_per_row(b->bmp);
  GRect r = gbitmap_get_bounds(b->bmp);
  b->w = r.size.w;
  b->h = r.size.h;
  switch (gbitmap_get_format(b->bmp)) {
    case GBitmapFormat1BitPalette: b->bpp = 1; break;
    case GBitmapFormat2BitPalette: b->bpp = 2; break;
    case GBitmapFormat4BitPalette: b->bpp = 4; break;
    default: b->bpp = 8; break;
  }
  if (b->bpp < 8) {
    GColor *p = gbitmap_get_palette(b->bmp);
    for (int i = 0; i < 1 << b->bpp; i++) b->pal[i] = b->orig[i] = p[i].argb;
  }
}

void bmp_free(Bmp *b) {
  if (b->bmp) gbitmap_destroy(b->bmp);
  memset(b, 0, sizeof(*b));
}

static inline col bmp_px(const Bmp *b, int x, int y) {
  const uint8_t *r = b->data + y * b->stride;
  switch (b->bpp) {
    case 4: return b->pal[(r[x >> 1] >> (x & 1 ? 0 : 4)) & 15];
    case 2: return b->pal[(r[x >> 2] >> (6 - 2 * (x & 3))) & 3];
    case 1: return b->pal[(r[x >> 3] >> (7 - (x & 7))) & 1];
    default: return r[x];
  }
}

// ---------------------------------------------------------------------------
// Frame buffer
// ---------------------------------------------------------------------------
bool gfx_begin(GContext *ctx) {
  s_fb = graphics_capture_frame_buffer(ctx);
  if (!s_fb) return false;
  for (int y = 0; y < H; y++) {
    GBitmapDataRowInfo r = gbitmap_get_data_row_info(s_fb, y);
    s_row[y] = r.data;
    s_min[y] = r.min_x;
    s_max[y] = r.max_x;
  }
  return true;
}

void gfx_end(GContext *ctx) {
  graphics_release_frame_buffer(ctx, s_fb);
  s_fb = NULL;
}

void px(int x, int y, col c) {
  if (y >= 0 && y < H && x >= s_min[y] && x <= s_max[y]) s_row[y][x] = c;
}

void hline(int x0, int x1, int y, col c) {
  if (y < 0 || y >= H) return;
  if (x0 < s_min[y]) x0 = s_min[y];
  if (x1 > s_max[y]) x1 = s_max[y];
  if (x1 >= x0) memset(s_row[y] + x0, c, x1 - x0 + 1);
}

void hdither(int x0, int x1, int y, col c) {
  if (y < 0 || y >= H) return;
  if (x0 < s_min[y]) x0 = s_min[y];
  if (x1 > s_max[y]) x1 = s_max[y];
  for (int x = x0 + ((x0 + y) & 1); x <= x1; x += 2) s_row[y][x] = c;
}

void rect(int x, int y, int w, int h, col c) {
  for (int i = 0; i < h; i++) hline(x, x + w - 1, y + i, c);
}

void ell(int cx, int cy, int rx, int ry, col c) {
  if (rx <= 0 || ry <= 0) return;
  for (int y = -ry; y <= ry; y++) {
    int w = isqrt((int32_t)(ry * ry - y * y) * 64) * rx / (ry * 8);
    hline(cx - w, cx + w, cy + y, c);
  }
}

void ell_o(int cx, int cy, int rx, int ry, col c, col outline) {
  ell(cx, cy, rx, ry, outline);
  ell(cx, cy, rx - 2, ry - 2, c);
}

void tri(GPoint a, GPoint b, GPoint c, col color) {
  GPoint t;
  if (b.y < a.y) { t = a; a = b; b = t; }
  if (c.y < a.y) { t = a; a = c; c = t; }
  if (c.y < b.y) { t = b; b = c; c = t; }
  for (int y = a.y; y <= c.y; y++) {
    int xl = c.y == a.y ? a.x : a.x + (c.x - a.x) * (y - a.y) / (c.y - a.y);
    int xr = y < b.y ? a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y)
           : c.y == b.y ? b.x : b.x + (c.x - b.x) * (y - b.y) / (c.y - b.y);
    if (xl > xr) { int s = xl; xl = xr; xr = s; }
    hline(xl, xr, y, color);
  }
}

void line(int x0, int y0, int x1, int y1, int thick, col c) {
  int dx = abs(x1 - x0), dy = abs(y1 - y0), n = dx > dy ? dx : dy;
  for (int i = 0; i <= n; i++) {
    int x = n ? x0 + (x1 - x0) * i / n : x0, y = n ? y0 + (y1 - y0) * i / n : y0;
    rect(x - thick / 2, y - thick / 2, thick, thick, c);
  }
}

void spr(const Bmp *b, int sx, int sy, int sw, int sh, int cx, int cy, int scale, bool flip, col tint) {
  if (!b->data || scale < 16) return;
  int dw = sw * scale / 256, dh = sh * scale / 256;
  int x0 = cx - dw / 2, y0 = cy - dh / 2;
  for (int j = 0; j < dh; j++) {
    int y = y0 + j;
    if (y < 0 || y >= H) continue;
    int v = sy + j * 256 / scale;
    if (v >= sy + sh) v = sy + sh - 1;
    for (int i = 0; i < dw; i++) {
      int x = x0 + i;
      if (x < s_min[y] || x > s_max[y]) continue;
      int u = sx + i * 256 / scale;
      if (u >= sx + sw) u = sx + sw - 1;
      if (flip) u = 2 * sx + sw - 1 - u;
      col c = bmp_px(b, u, v);
      if (c & 0xC0) s_row[y][x] = tint ? tint : c;
    }
  }
}

// ---------------------------------------------------------------------------
// Full-screen effects
// ---------------------------------------------------------------------------
void night(int lx, int ly, int lr) {
  col lut[64];
  for (int i = 0; i < 64; i++) {
    int r = i >> 4 & 3, g = i >> 2 & 3, b = i & 3;
    int l = r + g + b;  // 0..9
    lut[i] = l >= 8 ? RGB(1, 1, 3) : l >= 6 ? RGB(1, 1, 2) : l >= 3 ? RGB(0, 0, 2)
           : l >= 1 ? RGB(0, 0, 1) : BLACK;
  }
  for (int y = 0; y < H; y++) {
    // inside the lamp circle the colours stay
    int dy = y - ly, half = lr > 0 && abs(dy) < lr ? isqrt(lr * lr - dy * dy) : -1;
    uint8_t *d = s_row[y];
    for (int x = s_min[y]; x <= s_max[y]; x++) {
      if (half >= 0 && x >= lx - half && x <= lx + half) continue;
      d[x] = lut[d[x] & 63];
    }
  }
}

col lit(col c, int light) {
  if (!(c & 0xC0) || light == LIGHT_DAY) return c;
  int r = c >> 4 & 3, g = c >> 2 & 3, b = c & 3, l = r + g + b;
  if (light == LIGHT_ALARM) return RGB(l >= 6 ? 3 : l >= 3 ? 2 : l ? 1 : 0, l >= 8, l >= 9);
  if (light == LIGHT_DIM) return RGB(r / 2, g / 2, (b + 1) / 2);
  return l >= 8 ? RGB(0, 1, 2) : l >= 6 ? RGB(0, 0, 2) : l >= 3 ? RGB(0, 0, 1) : BLACK;
}

void bmp_light(Bmp *b, int light) {
  for (int i = 0; i < 16; i++) b->pal[i] = lit(b->orig[i], light);
}

void blit_part(const Bmp *b, int sx, int sw, int x0, int y0, int top, int bottom) {
  if (!b->data || b->bpp != 4) return;
  for (int v = 0; v < b->h; v++) {
    int y = y0 + v;
    if (y < 0 || y < top) continue;
    if (y >= H || y >= bottom) break;
    const uint8_t *r = b->data + v * b->stride;
    uint8_t *d = s_row[y] + x0 - sx;
    int i = s_min[y] - x0 + sx, e = s_max[y] - x0 + sx;
    if (i < sx) i = sx;
    if (e > sx + sw - 1) e = sx + sw - 1;
    if (i > e) continue;
    if (i & 1) { col c = b->pal[r[i >> 1] & 15]; if (c) d[i] = c; i++; }
    for (; i < e; i += 2) {
      uint8_t w = r[i >> 1];
      col c = b->pal[w >> 4], c2 = b->pal[w & 15];
      if (c & 0xC0) d[i] = c;
      if (c2 & 0xC0) d[i + 1] = c2;
    }
    if (i == e) { col c = b->pal[r[i >> 1] >> 4]; if (c & 0xC0) d[i] = c; }
  }
}
void blit(const Bmp *b, int x, int y) { blit_part(b, 0, b->w, x, y, 0, H); }

// ---------------------------------------------------------------------------
// More shapes
// ---------------------------------------------------------------------------
void ring(int cx, int cy, int r, int thick, col c) {
  int in = r - thick;
  for (int y = -r; y <= r; y++) {
    int w = isqrt(r * r - y * y), v = abs(y) < in ? isqrt(in * in - y * y) : -1;
    if (v < 0) { hline(cx - w, cx + w, cy + y, c); continue; }
    hline(cx - w, cx - v - 1, cy + y, c);
    hline(cx + v + 1, cx + w, cy + y, c);
  }
}
void poly4(GPoint a, GPoint b, GPoint c, GPoint d, col color) { tri(a, b, c, color); tri(a, c, d, color); }

static void star_fill(int cx, int cy, int r, int turn, col c) {
  GPoint p[10];
  for (int i = 0; i < 10; i++) {
    int32_t a = turn + i * 0x10000 / 10;
    int k = i & 1 ? r * 52 / 100 : r;
    p[i] = GPoint(cx + sin_s(a, k), cy - cos_s(a, k));
  }
  for (int i = 0; i < 10; i += 2) tri(p[i], p[(i + 1) % 10], p[(i + 9) % 10], c);
  for (int i = 1; i < 10; i += 2) tri(GPoint(cx, cy), p[i], p[(i + 2) % 10], c);
}
void star(int cx, int cy, int r, int turn, col c, col rim) {
  star_fill(cx, cy, r + 3, turn, rim);
  star_fill(cx, cy, r, turn, c);
}
void rrect(int x, int y, int w, int h, int r, col c) {
  for (int i = 0; i < h; i++) {
    int k = i < r ? r - i : i >= h - r ? i - (h - r) + 1 : 0, cut = k ? r - isqrt(r * r - (k - 1) * (k - 1)) : 0;
    hline(x + cut, x + w - 1 - cut, y + i, c);
  }
}

int chord(int y) {
#if PBL_ROUND
  int d = abs(y - H / 2);
  return d >= H / 2 ? 0 : isqrt(H / 2 * (H / 2) - d * d);
#else
  (void)y;
  return W / 2;
#endif
}

// ---------------------------------------------------------------------------
// Letters
// ---------------------------------------------------------------------------
static int glyph(char c) {
  const char *p = c > ' ' ? strchr(FONT_CHARS, c) : NULL;
  return p ? p - FONT_CHARS : -1;
}
int text_w(Font f, const char *s) {
  int w = 0;
  for (; *s; s++) {
    int g = glyph(*s);
    w += g < 0 ? (f ? 9 : 5) : (f ? BIG_W[g] + 1 : SMALL_W[g] + 1);
  }
  return w ? w - 1 : 0;
}
static uint64_t glyph_row(Font f, int g, int r) {
  if (r < 0 || r >= (f ? BIG_H : SMALL_H)) return 0;
  return f ? BIG_ROW[g][r] : SMALL_ROW[g][r];
}
static void run_bits(uint64_t b, int x, int y, col c) {
  if (y < 0 || y >= H) return;
  for (; b; b >>= 1, x++) if ((b & 1) && x >= s_min[y] && x <= s_max[y]) s_row[y][x] = c;
}
void text(Font f, const char *s, int x0, int y, col top, col low, col rim) {
  int h = f ? BIG_H : SMALL_H, t = f ? 2 : 1;
  for (int pass = rim ? 0 : 1; pass < 2; pass++) {
    int x = x0;
    for (const char *p = s; *p; p++) {
      int g = glyph(*p);
      if (g < 0) { x += f ? 9 : 5; continue; }
      if (!pass) {
        for (int r = -t; r < h + t; r++) {
          uint64_t b = 0;
          for (int k = -t; k <= t; k++) b |= glyph_row(f, g, r + k);
          uint64_t wide = 0;
          for (int k = 0; k <= 2 * t; k++) wide |= b << k;
          run_bits(wide, x - t, y + r, rim);
        }
      } else {
        for (int r = 0; r < h; r++) run_bits(glyph_row(f, g, r), x, y + r, r * 9 < h * 4 ? top : low);
      }
      x += (f ? BIG_W[g] : SMALL_W[g]) + 1;
    }
  }
}
void text_mid(Font f, const char *s, int cx, int y, col top, col low, col rim) {
  int w = text_w(f, s);
#ifdef GAME_TEST
  int room = chord(y) < chord(y + (f ? 21 : 11)) ? chord(y) : chord(y + (f ? 21 : 11));
  if (cx - w / 2 < CX - room || cx + w / 2 > CX + room) APP_LOG(APP_LOG_LEVEL_WARNING, "TEXT TOO WIDE '%s' %d px at %d", s, w, y);
#endif
  text(f, s, cx - w / 2, y, top, low, rim);
}

void darken(int y0, int y1) {
  for (int y = y0 < 0 ? 0 : y0; y < y1 && y < H; y++) {
    uint8_t *d = s_row[y];
    for (int x = s_min[y]; x <= s_max[y]; x++) d[x] = 0xC0 | ((d[x] >> 1) & 0x15);
  }
}
