#include "game.h"

// Everything you see. Pictures are made by tools/gen_art.py; the locks, light,
// text and effects are drawn here, frame by frame.

#define SAFE_X (CX - 88)
#define SAFE_Y PBL_IF_ROUND_ELSE(37, 21)
#define MX CX                                     // middle of the lock
#define MY (SAFE_Y + 95)
#define R 59
#define YELLOW RGB(3, 3, 0)
#define GOLD RGB(3, 2, 0)
#define PINK RGB(3, 1, 2)
#define HOT RGB(3, 0, 1)
#define CYAN RGB(0, 3, 3)
#define GREEN RGB(0, 3, 1)
#define NAVY RGB(0, 0, 1)
#define PLUM RGB(1, 0, 1)
#define VIOLET RGB(1, 0, 2)

static Bmp b_room, b_safe, b_metal, b_logo, b_crew[3], b_loot, b_tools, b_locks, b_guard, b_cut;
static int s_heist_loaded;
static bool s_cut_in;

static const uint32_t PLACE_RES[6] = {RESOURCE_ID_PLACE0, RESOURCE_ID_PLACE1, RESOURCE_ID_PLACE2, RESOURCE_ID_PLACE3, RESOURCE_ID_PLACE4, RESOURCE_ID_PLACE5};
static const uint32_t LOOT_RES[6] = {RESOURCE_ID_LOOT0, RESOURCE_ID_LOOT1, RESOURCE_ID_LOOT2, RESOURCE_ID_LOOT3, RESOURCE_ID_LOOT4, RESOURCE_ID_LOOT5};
static const uint32_t CREW_RES[3][3] = {{RESOURCE_ID_VERA0, RESOURCE_ID_VERA1, RESOURCE_ID_VERA2}, {RESOURCE_ID_PIP0, RESOURCE_ID_PIP1, RESOURCE_ID_PIP2}, {RESOURCE_ID_ONYX0, RESOURCE_ID_ONYX1, RESOURCE_ID_ONYX2}};
static const uint32_t CUT_RES[3] = {RESOURCE_ID_CUT0, RESOURCE_ID_CUT1, RESOURCE_ID_CUT2};
#define S(n) RESOURCE_ID_SAFE##n
static const uint32_t SAFE_RES[N_HEISTS] = {S(00), S(01), S(02), S(03), S(04), S(05), S(06), S(07), S(08), S(09), S(10), S(11), S(12), S(13), S(14), S(15), S(16), S(17), S(18), S(19), S(20), S(21), S(22), S(23)};
static const char *const PLACE_NAME[N_PLACES] = {"SWEET SHOP", "MUSEUM", "CASINO", "NIGHT TRAIN", "PENTHOUSE", "MOON BANK"};
static const char *const LOCK_NAME[L_TYPES] = {"DIAL", "KNOCK", "HOT & COLD", "PINS", "LASER", "LIGHTS", "TWO RINGS"};

// Metals: five steps from shadow to shine, then the enamel.
enum { ME_GOLD, ME_CHROME, ME_COPPER, ME_PINK, ME_STEEL, ME_JADE };
static const col METAL[6][5] = {
  {RGB(1, 0, 0), RGB(2, 1, 0), RGB(3, 2, 0), RGB(3, 3, 1), WHITE}, {RGB(1, 1, 1), RGB(1, 1, 2), RGB(2, 2, 2), RGB(2, 2, 3), WHITE},
  {RGB(1, 0, 0), RGB(2, 0, 0), RGB(3, 1, 0), RGB(3, 2, 1), RGB(3, 3, 2)}, {RGB(1, 0, 1), RGB(2, 0, 1), RGB(3, 1, 2), RGB(3, 2, 3), WHITE},
  {RGB(0, 0, 1), RGB(0, 1, 2), RGB(1, 2, 3), RGB(2, 3, 3), WHITE}, {RGB(0, 0, 1), RGB(0, 1, 1), RGB(0, 2, 1), RGB(1, 3, 2), RGB(3, 3, 2)},
};
static const uint8_t MATERIAL[N_HEISTS] = {ME_CHROME, ME_GOLD, ME_CHROME, ME_GOLD, ME_JADE, ME_GOLD, ME_COPPER, ME_GOLD, ME_GOLD, ME_CHROME, ME_JADE, ME_GOLD,
                                           ME_COPPER, ME_STEEL, ME_GOLD, ME_JADE, ME_CHROME, ME_GOLD, ME_STEEL, ME_PINK, ME_CHROME, ME_STEEL, ME_CHROME, ME_GOLD};
static const col ENAMEL[N_HEISTS] = {PLUM, RGB(1, 0, 0), RGB(1, 0, 0), RGB(1, 0, 0), RGB(0, 0, 1), RGB(1, 0, 1), BLACK, RGB(0, 0, 2), VIOLET, RGB(2, 0, 0), BLACK, RGB(1, 0, 0),
                                     NAVY, NAVY, RGB(1, 0, 0), RGB(0, 1, 0), RGB(0, 1, 1), NAVY, NAVY, RGB(1, 0, 0), RGB(0, 0, 2), NAVY, RGB(0, 0, 2), PLUM};

static void metal(int phase, int light) {
  static const uint8_t SHINE[14] = {0, 1, 1, 2, 3, 4, 3, 2, 1, 1, 2, 3, 2, 1};
  const col *m = METAL[MATERIAL[g_run.heist]];
  phase = ((phase % 14) + 14) % 14;
  for (int i = 0; i < 16; i++) {
    col c = b_metal.orig[i];
    int k = c & 63;
    if (!(c & 0xC0) || !k) continue;
    b_metal.pal[i] = lit(k == 15 ? ENAMEL[g_run.heist] : m[SHINE[(k - 1 + phase) % 14]], light);
  }
}

// ---------------------------------------------------------------------------
// Loading: only what the scene needs, the memory is small.
// ---------------------------------------------------------------------------
void view_unload(void) {
  Bmp *all[] = {&b_room, &b_safe, &b_metal, &b_logo, &b_crew[0], &b_crew[1], &b_crew[2], &b_loot, &b_tools, &b_locks, &b_guard, &b_cut};
  for (unsigned i = 0; i < ARRAY_LENGTH(all); i++) bmp_free(all[i]);
  s_heist_loaded = -1;
  s_cut_in = false;
}

static void load_metal(void) {
  if (g_run.state != R_PLAY) return;
  int t = g_run.lock.type;
  bmp_load(&b_metal, t == L_RINGS ? RESOURCE_ID_METAL_RINGS : t == L_DIAL || t == L_HOT ? RESOURCE_ID_METAL_DIAL : RESOURCE_ID_METAL_PLATE);
}

static void load_heist(int h) {                   // room, safe and loot of a heist
  if (h == s_heist_loaded) return;
  if (s_heist_loaded >= 0 && h / 4 != s_heist_loaded / 4) {   // another place: start with an empty heap, the big room does not fit between the rest
    view_load();
    return;
  }
  if (s_heist_loaded < 0) {
    bmp_load(&b_room, PLACE_RES[h / 4]);
    if (g.scene == SC_MAP) bmp_load(&b_loot, LOOT_RES[h / 4]);   // no room for it during play
  }
  bmp_load(&b_safe, SAFE_RES[h]);
  s_heist_loaded = h;
}

void view_load(void) {
  view_unload();
  switch (g.scene) {
    case SC_TITLE:
    case SC_OPTIONS:
      bmp_load(&b_room, RESOURCE_ID_CITY);
      bmp_load(&b_metal, RESOURCE_ID_METAL_DIAL);
      bmp_load(&b_logo, RESOURCE_ID_LOGO);
      for (int i = 0; i < 3; i++) bmp_load(&b_crew[i], CREW_RES[i][0]);
      break;
    case SC_MAP:
      load_heist(g.heist);
      bmp_load(&b_locks, RESOURCE_ID_LOCKS);
      break;
    case SC_BRIEF:
      bmp_load(&b_room, PLACE_RES[g.heist / 4]);
      bmp_load(&b_crew[0], CREW_RES[HEIST[g.heist].who][0]);
      bmp_load(&b_tools, RESOURCE_ID_TOOLS);
      bmp_load(&b_locks, RESOURCE_ID_LOCKS);
      break;
    case SC_SHOP:
      bmp_load(&b_room, RESOURCE_ID_CITY);
      bmp_load(&b_tools, RESOURCE_ID_TOOLS);
      bmp_load(&b_crew[0], CREW_RES[1][1]);
      break;
    case SC_PLAY:
      load_heist(g_run.heist);
      bmp_load(&b_locks, RESOURCE_ID_LOCKS);
      if (g_run.guard_level || g_run.mode == M_ENDLESS) bmp_load(&b_guard, g_run.heist >= 20 ? RESOURCE_ID_GUARD1 : RESOURCE_ID_GUARD0);
      load_metal();
      break;
    case SC_END:
      bmp_load(&b_loot, LOOT_RES[5]);
      for (int i = 0; i < 3; i++) bmp_load(&b_crew[i], CREW_RES[i][1]);
      break;
    case SC_RESULT: {
      bool won = g_run.state == R_WON;
      int who = HEIST[g_run.heist].who;
      bmp_load(&b_room, PLACE_RES[g_run.heist / 4]);
      if (won) bmp_load(&b_loot, LOOT_RES[g_run.heist / 4]);
      bmp_load(&b_crew[0], CREW_RES[who][won || g.best ? 1 : 2]);
      break;
    }
  }
}

// ---------------------------------------------------------------------------
// Effects
// ---------------------------------------------------------------------------
#define N_BITS 36
static struct { int16_t x, y, vx, vy; col c; int8_t life, kind; } s_bit[N_BITS];   // Q3
static int s_shake, s_red, s_hit, s_decoy, s_pulse, s_knock, s_wobble, s_smoke, s_pop_who, s_lamp_t, s_bounce;
static int32_t s_ang, s_ang2;                      // where the dial is drawn, it follows with a little weight
static const char *s_word = "";

static void spark(int x, int y, int n, int speed, col a, col b, int kind) {
  for (int i = 0; i < N_BITS && n; i++) {
    if (s_bit[i].life > 0) continue;
    int32_t dir = rnd(0x10000);
    int v = speed / 2 + rnd(speed);
    s_bit[i].x = x * 8;
    s_bit[i].y = y * 8;
    s_bit[i].vx = sin_s(dir, v);
    s_bit[i].vy = cos_s(dir, v) - (kind ? speed / 2 : 0);
    s_bit[i].c = n & 1 ? a : b;
    s_bit[i].life = 14 + rnd(16) + kind * 14;
    s_bit[i].kind = kind;
    n--;
  }
}

static void bits_draw(void) {
  for (int i = 0; i < N_BITS; i++) {
    if (s_bit[i].life <= 0) continue;
    int x = s_bit[i].x / 8, y = s_bit[i].y / 8, l = s_bit[i].life;
    if (s_bit[i].kind == 2) { ell(x, y, 9 - l / 6, 9 - l / 6, l > 30 ? WHITE : RGB(2, 2, 2)); continue; }
    if (s_bit[i].kind) rect(x, y, 3 + (l & 2), 5 - (l & 2), s_bit[i].c);   // confetti turns as it falls
    else { hline(x - l / 8, x + l / 8, y, s_bit[i].c); for (int k = -l / 8; k <= l / 8; k++) px(x, y + k, s_bit[i].c); }
  }
}

void view_tick(void) {
  int *const DOWN[] = {&s_shake, &s_red, &s_hit, &s_decoy, &s_pulse, &s_knock, &s_wobble, &s_smoke, &s_bounce};
  for (unsigned i = 0; i < ARRAY_LENGTH(DOWN); i++) if (*DOWN[i] > 0) (*DOWN[i])--;
  for (int i = 0; i < N_BITS; i++) {
    if (s_bit[i].life <= 0) continue;
    s_bit[i].life--;
    s_bit[i].x += s_bit[i].vx;
    s_bit[i].y += s_bit[i].vy;
    if (s_bit[i].kind == 1) s_bit[i].vy += 3;
    else { s_bit[i].vx = s_bit[i].vx * 7 / 8; s_bit[i].vy = s_bit[i].vy * 7 / 8; }
  }
  if (g.scene == SC_PLAY) {
    const Lock *l = &g_run.lock;
    int32_t a = l->turned * 0x10000 / (l->n ? l->n : 1), b = l->turned2 * 0x10000 / (l->n ? l->n : 1);
    s_ang += (a - s_ang) / 2;
    s_ang2 += (b - s_ang2) / 2;
    s_lamp_t = g_run.guard == G_LAMP ? s_lamp_t + 1 : 0;
    if (g_run.state == R_POP && !s_cut_in) {     // make room for the big eyes
      static uint8_t n;
      static const char *const WORD[] = {"CLICK!", "GOT IT!", "SMOOTH!", "OPEN UP!", "EASY!", "YES!"};
      s_cut_in = true;
      s_pop_who = ++n % 3;
      s_word = WORD[n % 6];
      bmp_free(&b_metal);
      bmp_load(&b_cut, CUT_RES[s_pop_who]);
    } else if (g_run.state == R_PLAY && s_cut_in) {
      s_cut_in = false;
      bmp_free(&b_cut);
      load_heist(g_run.heist);
      load_metal();
      s_ang = s_ang2 = 0;
    }
  }
  if (g.scene == SC_MAP) load_heist(g.heist);
}

void view_cue(Cue c) {
  bool show = show_cues();
  switch (c) {
    case C_HIT: case C_HIT2:
      if (!show) break;
      s_hit = 12;
      s_wobble = 10;
      spark(MX, MY - R + 6, 7, 26, WHITE, YELLOW, 0);
      break;
    case C_DECOY: if (show) s_decoy = 8; break;
    case C_GEIGER: s_pulse = 4; break;
    case C_KNOCK: case C_TAP: s_knock = 9; break;
    case C_PART: s_bounce = 8; spark(MX, MY, 14, 34, GREEN, WHITE, 0); break;
    case C_BAD: s_shake = 12; s_red = 9; break;
    case C_SEEN: s_shake = 14; s_red = 18; break;
    case C_OPEN: s_bounce = 8; spark(MX, MY, 26, 50, YELLOW, WHITE, 0); break;
    case C_SMOKE: s_smoke = 45; spark(20, MY + 40, 20, 26, WHITE, WHITE, 2); break;
    default: break;
  }
}

// ---------------------------------------------------------------------------
// Pieces that several scenes use
// ---------------------------------------------------------------------------
static void sky(void) {                           // night to neon, dithered
  static const col C[] = {NAVY, PLUM, VIOLET, RGB(2, 0, 2), HOT};
  int step = H * 3 / 4 / 8;
  for (int y = 0; y < H; y++) {
    int k = y / step;
    if (k > 8) k = 8;
    hline(0, W, y, C[k / 2]);
    if (k & 1) hdither(0, W, y, C[(k + 1) / 2]);
  }
}

static void beam(int x, int y, int tilt, int width, col c) {   // a searchlight
  for (int j = 0; j < y; j++) {
    int half = 3 + (y - j) * width / 100, m = x + (y - j) * tilt / 100;
    hdither(m - half, m + half, j, c);
  }
}

static void rays(int cx, int cy, int turn, col a, col b) {     // comic book rays
  for (int y = 0; y < H; y++) hline(0, W, y, a);
  for (int i = 0; i < 12; i++) {
    int32_t t = turn + i * 0x10000 / 12;
    tri(GPoint(cx, cy), GPoint(cx + sin_s(t, 260), cy - cos_s(t, 260)), GPoint(cx + sin_s(t + 2730, 260), cy - cos_s(t + 2730, 260)), b);
  }
}

static void bar(int y, int h, col a, col rim) {   // a slanted velvet ribbon, text goes on top
  for (int j = 0; j < h; j++) {
    int c = chord(y + j) - 6 - (j * 6 / h);
    hline(CX - c, CX + c, y + j, j < 2 || j >= h - 2 ? rim : a);
  }
}

static void label(const char *s, int y, col a, col b) { text_mid(F_SMALL, s, CX, y, a, b, BLACK); }
static void icon(const Bmp *b, int i, int cx, int cy) { blit_part(b, i * b->h, b->h, cx - b->h / 2, cy - b->h / 2, 0, H); }
static void arrow(int x, int y, int r, int dir, col c) {       // dir: 0 up, 1 down, 2 left, 3 right
  for (int k = 0; k < r; k++) {
    if (dir < 2) hline(x - k, x + k, dir ? y + r / 2 - k : y - r / 2 + k, c);
    else for (int q = -k; q <= k; q++) px(dir == 3 ? x + r / 2 - k : x - r / 2 + k, y + q, c);
  }
}
static void stars_row(int cx, int y, int r, int gap, int have, int shown) {
  for (int i = 0; i < 3; i++) {
    int x = cx + (i - 1) * gap;
    if (i >= shown) { star(x, y, r - 1, 0, RGB(1, 1, 1), BLACK); continue; }
    star(x, y, r, 0, have >> i & 1 ? YELLOW : RGB(1, 1, 1), BLACK);
    if (have >> i & 1) ell(x - r / 4, y - r / 4, r / 5, r / 6, WHITE);
  }
}
static void coin(int x, int y) { ell_o(x, y, 7, 7, GOLD, BLACK); rect(x - 1, y - 3, 2, 6, YELLOW); hline(x - 3, x - 2, y - 3, WHITE); }
static void coins(int cx, int y, int n, int plus) {
  char s[16];
  snprintf(s, sizeof(s), plus ? "+%d" : "%d", n);
  int w = text_w(F_SMALL, s) + 18;
  coin(cx - w / 2 + 7, y + 5);
  text(F_SMALL, s, cx - w / 2 + 18, y, WHITE, YELLOW, BLACK);
}
static int ease(int t, int len, int from, int to) {            // quick start, soft landing
  if (t >= len) return to;
  if (t < 0) return from;
  int k = len - t;
  return to + (from - to) * k * k / (len * len);
}

// ---------------------------------------------------------------------------
// Title and options
// ---------------------------------------------------------------------------
static void city(int y, int light) {
  bmp_light(&b_room, light);
  blit(&b_room, 0, y);
  for (int k = y + b_room.h; k < H; k++) hline(0, W, k, BLACK);
}

static void draw_title(void) {
  static const char *const M[N_MENU] = {"HEISTS", "DAILY SAFE", "ENDLESS", "SHOP", "OPTIONS"};
  int t = g.t, cy = PBL_IF_ROUND_ELSE(104, 92);
  sky();
  beam(PBL_IF_ROUND_ELSE(40, 14), H - 40, 40 + sin_s(t * 260, 34), 16, RGB(2, 1, 3));
  beam(W - PBL_IF_ROUND_ELSE(40, 14), H - 40, -40 + sin_s(t * 210 + 9000, 34), 16, RGB(2, 1, 3));
  city(H - PBL_IF_ROUND_ELSE(136, 124), LIGHT_DAY);
  // the vault door turns behind them like a full moon
  int keep = g_run.heist;                          // a daily or endless run may already wait behind the curtain
  g_run.heist = N_HEISTS - 1;
  metal(t / 5, LIGHT_DAY);
  g_run.heist = keep;
  ell(CX, cy, R + 5, R + 5, BLACK);
  ring(CX, cy, R + 4, 2, GOLD);
  blit(&b_metal, CX - 59, cy - 59);
  for (int i = 0; i < 24; i++) {
    int32_t a = i * 0x10000 / 24 + t * 90;
    line(CX + sin_s(a, 47), cy - cos_s(a, 47), CX + sin_s(a, i % 6 ? 42 : 36), cy - cos_s(a, i % 6 ? 42 : 36), 2, i % 6 ? GOLD : WHITE);
  }
  int by = H - PBL_IF_ROUND_ELSE(168, 158), in = ease(t, 16, 110, 0);
  blit(&b_crew[1], CX - PBL_IF_ROUND_ELSE(122, 112) - in, by + 10 + sin_s(t * 900, 2));
  blit(&b_crew[2], CX - PBL_IF_ROUND_ELSE(12, 22) + in, by + 2 + sin_s(t * 800 + 20000, 2));
  blit(&b_crew[0], CX - 64, by + 12 + ease(t - 5, 16, 120, 0) + sin_s(t * 1000 + 40000, 2));
  if (t % 90 < 14) { int k = t % 90; star(CX - 70 + (t / 90 * 53) % 140, PBL_IF_ROUND_ELSE(40, 16) + (t / 90 * 17) % 34, k < 7 ? k : 14 - k, k * 1500, WHITE, NONE | RGB(3, 3, 1)); }
  if (g.scene == SC_OPTIONS) return;
  blit(&b_logo, CX - 92, ease(t, 14, -80, PBL_IF_ROUND_ELSE(20, 1)));
  int y = PBL_IF_ROUND_ELSE(208, 198);
  for (int j = y + 14; j < H; j++) hline(0, W, j, j > y + 34 ? BLACK : NAVY);
  bar(y, 27, HOT, BLACK);
  bar(y + 3, 21, RGB(2, 0, 1), GOLD);
  arrow(CX - 62, y + 13, 6, 0, YELLOW);
  arrow(CX + 62, y + 13, 6, 1, YELLOW);
  const char *s = M[g.menu];
  if (g.menu == MENU_DAILY && g_save.daily_day == today() && g_save.daily_stars) s = "DAILY: DONE";
  text_mid(F_SMALL, s, CX, y + 8 + (s_bounce ? sin_s(s_bounce * 8192, 3) : 0), WHITE, YELLOW, BLACK);
}

static const char *option_text(int row) {
  static const char *const VOL[] = {"SOUND: OFF", "SOUND: 1", "SOUND: 2", "SOUND: 3"}, *const BUZZ[] = {"BUZZ: OFF", "BUZZ: SOFT", "BUZZ: STRONG"};
  static const char *const TILT[] = {"TILT: OFF", "TILT: SOFT", "TILT: NORMAL", "TILT: STRONG"};
  switch (row) {
    case 0: return VOL[g_volume & 3];
    case 1: return BUZZ[g_vibes % 3];
    case 2: return TILT[g_save.tilt & 3];
    default: return g_save.cues == HINTS_ALL ? "HINTS: ALL" : g_save.cues == HINTS_OFF ? "HINTS: OFF" : "HINTS: NORMAL";
  }
}

static void draw_options(void) {
  draw_title();
  darken(0, H);
  int y0 = H / 2 - 62;
  text_mid(F_BIG, "OPTIONS", CX, y0 - 30, WHITE, PINK, BLACK);
  for (int i = 0; i < N_OPTIONS; i++) {
    int y = y0 + i * 33;
    bool on = i == g.row;
    rrect(CX - 76, y, 152, 28, 8, BLACK);
    rrect(CX - 74, y + 2, 148, 24, 7, on ? HOT : VIOLET);
    if (on) rrect(CX - 72, y + 4, 144, 9, 5, RGB(3, 1, 1));
    text_mid(F_SMALL, option_text(i), CX, y + 9, WHITE, on ? YELLOW : RGB(2, 2, 3), BLACK);
  }
  if (g.row == 3) label(g_save.cues == HINTS_ALL ? "GREEN = RIGHT" : g_save.cues == HINTS_OFF ? "ONLY FEEL IT" : "LESS EVERY TIME", y0 + 135, WHITE, CYAN);
  else label("SELECT: CHANGE", y0 + 135, WHITE, CYAN);
}

// ---------------------------------------------------------------------------
// Choosing a heist
// ---------------------------------------------------------------------------
static void padlock(int x, int y) {
  ring(x, y - 9, 10, 4, BLACK); ring(x, y - 9, 9, 2, RGB(2, 2, 2));
  rrect(x - 14, y - 7, 28, 22, 4, BLACK); rrect(x - 12, y - 5, 24, 18, 3, GOLD); rect(x - 10, y - 4, 18, 3, YELLOW);
  ell(x, y + 2, 3, 3, BLACK); rect(x - 1, y + 2, 3, 7, BLACK);
}

static void draw_map(void) {
  int h = g.heist, place = h / 4, in = s_bounce * s_bounce;
  bool open = heist_open(h);
  const HeistDef *d = &HEIST[h];
  char s[28];
  bmp_light(&b_room, LIGHT_DIM);
  blit(&b_room, 0, 0);
  int cy = PBL_IF_ROUND_ELSE(112, 96);
  if (open) for (int k = 0; k < 3; k++) ring(CX, cy, 74 - k * 3 + (int)(g.t / 4 % 3), 1, k ? RGB(2, 1, 3) : PINK);
  bmp_light(&b_safe, open ? LIGHT_DAY : LIGHT_NIGHT);
  spr(&b_safe, 0, 0, b_safe.w, b_safe.h, CX, cy + 2 + in / 2, 184, false, NONE);
  ell(CX, cy + 4 + in / 2, 38, 38, open ? RGB(1, 0, 1) : BLACK);
  if (!open) padlock(CX, cy + 4);
  else if (g_save.stars[h]) spr(&b_loot, h % 4 * 40, 0, 40, 40, CX, cy + 4 + in / 2 + sin_s(g.t * 1300, 2), 400, false, NONE);
  else text_mid(F_BIG, "?", CX, cy - 7, WHITE, GOLD, BLACK);
  int ty = PBL_IF_ROUND_ELSE(14, 5);
  label(PLACE_NAME[place], ty, WHITE, CYAN);
  for (int i = 0; i < 4; i++) ell_o(CX - 24 + i * 16, ty + 20, 5, 5, i == h % 4 ? YELLOW : g_save.stars[place * 4 + i] ? GREEN : RGB(1, 1, 1), BLACK);
  int y = PBL_IF_ROUND_ELSE(180, 164);
  bar(y, 20, PLUM, GOLD);
  snprintf(s, sizeof(s), "%d. %s", h + 1, open ? d->name : "LOCKED");
  label(s, y + 5, WHITE, YELLOW);
  if (!open) { label("OPEN SAFES FIRST", y + 27, WHITE, CYAN); return; }
  stars_row(CX - 33, y + 34, 8, 20, g_save.stars[h], 3);
  int n = heist_locks(d), x = CX + 22;
  if (n > 3) { for (int i = 0; i < n; i++) icon(&b_locks, d->lock[i].type, x - 4 + i % 3 * 22, y + 28 + i / 3 * 20); }
  else for (int i = 0; i < n; i++) icon(&b_locks, d->lock[i].type, x + i * 23, y + 34);
}

// ---------------------------------------------------------------------------
// Briefing: who, what, and one tool
// ---------------------------------------------------------------------------
static void bubble(int y, int h, int tail_x) {
  int half = chord(y + 4) - 5;
  if (half > 92) half = 92;
  rrect(CX - half - 2, y - 2, half * 2 + 4, h + 4, 11, BLACK);
  tri(GPoint(tail_x - 10, y + h - 2), GPoint(tail_x + 10, y + h - 2), GPoint(tail_x - 6, y + h + 17), BLACK);
  rrect(CX - half, y, half * 2, h, 10, WHITE);
  tri(GPoint(tail_x - 7, y + h - 2), GPoint(tail_x + 7, y + h - 2), GPoint(tail_x - 4, y + h + 12), WHITE);
}

static void draw_brief(void) {
  const HeistDef *d = &HEIST[g.heist];
  char s[24];
  bmp_light(&b_room, LIGHT_DIM);
  blit(&b_room, 0, 0);
  int by = PBL_IF_ROUND_ELSE(34, 10);
  int px0 = CX - PBL_IF_ROUND_ELSE(100, 98) + ease(g.t, 12, -120, 0);
  blit(&b_crew[0], px0, PBL_IF_ROUND_ELSE(98, 68) + sin_s(g.t * 900, 2));
  if (g.t > 8) {
    bubble(by, 38, CX - 30);
    text_mid(F_SMALL, d->line1, CX, by + 5, PLUM, RGB(2, 0, 1), NONE);
    if (g.t > 16) text_mid(F_SMALL, d->line2, CX, by + 21, PLUM, RGB(2, 0, 1), NONE);
  }
  // the tool to take along
  int x = CX + PBL_IF_ROUND_ELSE(66, 63), y = PBL_IF_ROUND_ELSE(128, 116), t = g_save.tool;
  rrect(x - 27, y - 31, 54, 64, 9, BLACK);
  rrect(x - 25, y - 29, 50, 60, 8, VIOLET);
  rrect(x - 19, y - 17, 38, 36, 6, t ? RGB(2, 1, 3) : RGB(1, 1, 2));
  icon(&b_tools, t, x, y);
  arrow(x, y - 23, 6, 0, YELLOW);
  arrow(x, y + 25, 6, 1, YELLOW);
  if (t) { snprintf(s, sizeof(s), "%d", g_save.tools[t]); text(F_SMALL, s, x + 12, y + 7, WHITE, YELLOW, BLACK); }
  static const char *const N[N_TOOLS] = {"NO TOOL", "STETHO", "SLOW", "SMOKE", "HEART"};
  text_mid(F_SMALL, N[t], x - PBL_IF_ROUND_ELSE(3, 0), y + 38, WHITE, CYAN, BLACK);
  int n = heist_locks(d);
  for (int i = 0; i < n; i++) icon(&b_locks, d->lock[i].type, x - PBL_IF_ROUND_ELSE(4, 0) - (n > 3 ? 20 : (n - 1) * 10) + (n > 3 ? i % 3 : i) * 20, y + 62 + i / 3 * (n > 3 ? 16 : 0));
  y = PBL_IF_ROUND_ELSE(218, 204);
  bar(y, 21, RGB(0, 2, 1), YELLOW);
  label(g.t / 12 % 2 ? "SELECT: GO!" : "SELECT: GO!", y + 6, WHITE, YELLOW);
}

// ---------------------------------------------------------------------------
static void draw_shop(void) {
  static const char *const N[N_TOOLS] = {"", "STETHOSCOPE", "SLOW CLOCK", "SMOKE BOMB", "SPARE HEART"};
  static const char *const INFO[N_TOOLS] = {"", "CLEARER CLICKS", "TIME RUNS SLOWER", "GUARD? POOF!", "ONE MORE TRY"};
  char s[16];
  sky();
  city(H - 104, LIGHT_DIM);
  blit(&b_crew[0], CX - PBL_IF_ROUND_ELSE(64, 104), PBL_IF_ROUND_ELSE(-52, -36));
  coins(CX + PBL_IF_ROUND_ELSE(38, 58), PBL_IF_ROUND_ELSE(30, 14), g_save.coins, 0);
  int y0 = PBL_IF_ROUND_ELSE(66, 56);
  for (int i = 1; i < N_TOOLS; i++) {
    int y = y0 + (i - 1) * 36, half = PBL_IF_ROUND_ELSE(96, 95);
    bool on = i == g.row + 1;
    int dx = on && g.poor && s_bounce ? sin_s(s_bounce * 16384, 4) : 0;
    rrect(CX - half + dx, y, half * 2, 34, 9, on ? YELLOW : BLACK);
    rrect(CX - half + 2 + dx, y + 2, half * 2 - 4, 30, 8, on ? HOT : VIOLET);
    icon(&b_tools, i, CX - half + 20 + dx, y + 17 - (on && g.bought ? s_bounce / 2 : 0));
    text(F_SMALL, N[i], CX - half + 38 + dx, y + 4, WHITE, on ? YELLOW : RGB(2, 2, 3), BLACK);
    snprintf(s, sizeof(s), "%d", TOOL_PRICE[i]);
    coin(CX - half + 46 + dx, y + 24);
    text(F_SMALL, s, CX - half + 57 + dx, y + 19, YELLOW, GOLD, BLACK);
    snprintf(s, sizeof(s), "%d", g_save.tools[i]);
    rrect(CX + half - 34 + dx, y + 7, 26, 20, 6, BLACK);
    text_mid(F_SMALL, s, CX + half - 21 + dx, y + 12, WHITE, CYAN, NONE);
  }
  label(INFO[g.row + 1], PBL_IF_ROUND_ELSE(214, 207), WHITE, CYAN);
}

// ---------------------------------------------------------------------------
// The locks
// ---------------------------------------------------------------------------
static int s_ox, s_oy;                             // the safe trembles
static bool s_show;
static int s_light;

static col glow(col c) { return s_light == LIGHT_NIGHT ? lit(c, LIGHT_DIM) : c; }

static void chevrons(int dir) {                    // run along the rim, the way to turn
  for (int i = 0; i < 9; i++) {
    int32_t a = dir * (i * 1500 + (g.t * 160 % 1500)) + dir * -6000;
    int x = MX + s_ox + sin_s(a, 55), y = MY + s_oy - cos_s(a, 55);
    int32_t f = a + dir * 0x4000;                  // forward
    int fx = sin_s(f, 5), fy = -cos_s(f, 5), nx = sin_s(a, 5), ny = -cos_s(a, 5);
    col c = i < 2 || i > 7 ? GOLD : YELLOW;
    line(x + fx, y + fy, x + nx, y + ny, 2, c);
    line(x + fx, y + fy, x - nx, y - ny, 2, c);
  }
}

static void pointer(int cx, int cy) {              // the needle at the top: it jumps on the right spot
  int w = s_wobble ? sin_s(s_wobble * 14000, s_wobble) : 0;
  col c = s_hit ? GREEN : glow(HOT);
  tri(GPoint(cx - 9, cy - R - 6), GPoint(cx + 9, cy - R - 6), GPoint(cx + w, cy - R + 12), BLACK);
  tri(GPoint(cx - 6, cy - R - 4), GPoint(cx + 6, cy - R - 4), GPoint(cx + w, cy - R + 8), c);
  hline(cx - 4, cx + 1, cy - R - 3, WHITE);
}

static void knob(int cx, int cy, int32_t a) {      // grips that turn along
  for (int i = 0; i < 12; i++) {
    int32_t b = a + i * 0x10000 / 12;
    line(cx + sin_s(b, 31), cy - cos_s(b, 31), cx + sin_s(b, 27), cy - cos_s(b, 27), 3, BLACK);
  }
  ell(cx + sin_s(a, 24), cy - cos_s(a, 24), 2, 2, HOT);
}

static void rim(int cx, int cy, int32_t a) {       // knurled edge
  for (int i = 0; i < 36; i++) {
    int32_t b = a + i * 0x10000 / 36;
    line(cx + sin_s(b, 58), cy - cos_s(b, 58), cx + sin_s(b, 55), cy - cos_s(b, 55), 1, BLACK);
  }
}

static void draw_dial(const Lock *l, int cx, int cy) {
  char s[8];
  int n = l->n, step = n % 5 == 0 ? 5 : 6;
  metal(g.t / 24 + drive_tilt(&g_drive) / 40 - s_ang / 3000, s_light);
  blit(&b_metal, cx - 59, cy - 59);
  rim(cx, cy, s_ang);
  for (int i = 0; i < n; i++) {
    int32_t a = s_ang - i * 0x10000 / n;
    if (i % step == 0) {
      snprintf(s, sizeof(s), "%d", i);
      int w = text_w(F_SMALL, s);
      text(F_SMALL, s, cx + sin_s(a, 41) - w / 2, cy - cos_s(a, 41) - 5, glow(WHITE), glow(WHITE), NONE);
    } else line(cx + sin_s(a, 47), cy - cos_s(a, 47), cx + sin_s(a, 42), cy - cos_s(a, 42), 1, glow(GOLD));
  }
  knob(cx, cy, s_ang);
  ell_o(cx, cy, 20, 20, s_hit ? RGB(0, 2, 0) : BLACK, glow(GOLD));
  snprintf(s, sizeof(s), "%d", l->pos);
  text_mid(F_BIG, s, cx - 1, cy - 11, WHITE, s_hit ? YELLOW : s_decoy ? RGB(2, 2, 2) : CYAN, NONE);
  if (!s_hit && !(l->found && s_show)) chevrons(lock_dir(l));
  pointer(cx, cy);
}

static void draw_hot(const Lock *l, int cx, int cy) {
  static const col HEAT[] = {RGB(0, 0, 2), RGB(0, 1, 3), RGB(1, 0, 3), RGB(2, 0, 2), RGB(3, 0, 1), RGB(3, 1, 0), RGB(3, 2, 0), YELLOW};
  metal(g.t / 24 + drive_tilt(&g_drive) / 40 - s_ang / 3000, s_light);
  blit(&b_metal, cx - 59, cy - 59);
  rim(cx, cy, s_ang);
  for (int i = 0; i < l->n; i++) {
    int32_t a = s_ang - i * 0x10000 / l->n;
    if (i % 4) line(cx + sin_s(a, 46), cy - cos_s(a, 46), cx + sin_s(a, 42), cy - cos_s(a, 42), 1, glow(GOLD));
    else ell(cx + sin_s(a, 41), cy - cos_s(a, 41), 3, 3, glow(i % 8 ? CYAN : PINK));
  }
  knob(cx, cy, s_ang);
  // the orb: colour while there is light, only a heartbeat in the dark
  int d = lock_dist(l->pos, l->goal[l->part], l->n);
  bool colour = s_show && (l->level <= 3 || !(buzz_works() || snd_works()));
  col c = colour ? HEAT[7 - clamp(d * 7 / (l->n / 2), 0, 7)] : s_show ? RGB(2, 0, 2) : RGB(1, 0, 1);
  int r = 15 + (s_show || colour ? s_pulse * 2 : 0);
  ell(cx, cy, 25, 25, BLACK);
  ell(cx, cy, r, r, c);
  if (s_pulse && s_show) ring(cx, cy, r + 2, 2, WHITE);
  ell(cx - 5, cy - 6, 4, 3, s_show ? WHITE : RGB(2, 1, 2));
  if (s_hit) ring(cx, cy, 25, 3, GREEN);
  pointer(cx, cy);
}

static void plate(int cx, int cy) {
  metal(g.t / 24 + drive_tilt(&g_drive) / 40, s_light);
  blit(&b_metal, cx - 59, cy - 59);
}

static void draw_pins(const Lock *l, int cx, int cy) {
  plate(cx, cy);
  int n = l->parts, gap = clamp(90 / n, 12, 24), w = gap - 4, top = cy - 34, run = 42, foot = cy + 33;
  for (int i = 0; i < n; i++) {                                       // the chambers follow the round plate
    int x = cx + (2 * i - n + 1) * gap / 2;
    rrect(x - gap / 2 - 1, cy - 38, gap + 2, 75, 5, BLACK);
  }
  for (int i = 0; i < n; i++) {
    int x = cx + (2 * i - n + 1) * gap / 2, at = i < l->part ? l->goal[i] : i == l->part ? l->pos : 0;
    int y = top + run - at * (run - 4) / (l->n - 1);                 // top of the pin
    bool now = i == l->part, done = i < l->part, hit = now && s_hit;
    rrect(x - w / 2, top - 1, w, foot - top + 1, 3, glow(now ? RGB(1, 1, 2) : NAVY));
    for (int k = 0; k < 6; k++) {                                     // spring, pressed together from below
      int y0 = top + k * (y - top) / 6, y1 = top + (k + 1) * (y - top) / 6;
      line(x - w / 2 + 1, y0, x + w / 2 - 2, y1, 1, glow(RGB(2, 2, 3)));
    }
    col c = done || hit ? GREEN : glow(now ? GOLD : RGB(2, 1, 0)), light = done || hit ? RGB(2, 3, 2) : glow(now ? YELLOW : GOLD);
    rrect(x - w / 2, y, w, foot - y, w > 12 ? 6 : 4, c);
    rrect(x - w / 2 + 2, y + 2, w - 5, 4, 2, light);
    rect(x - w / 2 + 2, y + 5, 2, clamp(foot - 6 - y, 1, 60), light);
    // asleep, awake while it is lifted, happy when it is home
    int e = w > 12 ? 4 : 2, r = w > 12 ? 3 : 2, ey = y + 12;
    for (int k = -1; k < 2; k += 2) {
      if (done) { line(x + k * e - 2, ey + 1, x + k * e, ey - 1, 1, BLACK); line(x + k * e, ey - 1, x + k * e + 2, ey + 1, 1, BLACK); }
      else if (now) { ell(x + k * e, ey, r, r + 1, WHITE); ell(x + k * e, ey - (hit ? 0 : 1), 1, hit ? 2 : 1, BLACK); }
      else hline(x + k * e - 1, x + k * e + 1, ey, BLACK);
    }
    if (w > 12 && (done || hit)) ell(x, ey + 6, 3, 2, BLACK);
    if (now && s_decoy) ring(x, y, w / 2 + 2, 1, RGB(2, 2, 2));
  }
  if (l->part >= n) return;
  int x = cx + (2 * l->part - n + 1) * gap / 2;                      // the pick pushes from below
  int lift = s_hit ? 2 : g.t / 6 % 2;
  arrow(x, cy + 43 - lift, 9, 0, BLACK);
  arrow(x, cy + 43 - lift, 7, 0, glow(YELLOW));
}

static void draw_knock(const Lock *l, int cx, int cy) {
  plate(cx, cy);
  bool heard = l->stage == ST_SHOW;
  int k = heard && !s_show ? 0 : s_knock, swing = k > 6 ? 9 - k : k > 3 ? 3 : k;             // the ring lifts and falls
  if (k) for (int i = 0; i < 2; i++) ring(cx, cy, 30 + (9 - k) * 3 + i * 5, 2, heard ? CYAN : PINK);
  // a brass lion with a ring in its mouth
  for (int pass = 0; pass < 2; pass++) for (int i = 0; i < 11; i++) {
    int32_t a = i * 0x10000 / 11 + 0x8000 / 11 + (k && !heard ? sin_s(k * 9000, 900) : 0);
    ell(cx + sin_s(a, 27), cy - 10 - cos_s(a, 25), pass ? 8 : 10, pass ? 8 : 10, pass ? glow(RGB(2, 1, 0)) : BLACK);
  }
  ell(cx, cy - 9, 25, 23, glow(GOLD));
  ell(cx - 4, cy - 15, 17, 12, glow(YELLOW));
  for (int i = -1; i < 2; i += 2) {
    int x = cx + i * 10, y = cy - 13;
    if (heard && k > 5) { line(x - 5, y, x + 5, y, 3, BLACK); continue; }   // it winces at its own knock
    ell(x, y, 7, 8, BLACK); ell(x, y, 5, 6, WHITE);
    ell(x + (heard ? 0 : -i), y + (heard ? -1 : 1), 3, 4, BLACK); ell(x - 1, y - 2, 1, 1, WHITE);
  }
  tri(GPoint(cx - 5, cy - 4), GPoint(cx + 5, cy - 4), GPoint(cx, cy + 2), glow(RGB(3, 0, 1)));
  ell(cx, cy + 9, 14, 7, BLACK);
  int ry = cy + 22 - swing * 3;
  ring(cx, ry, 19, 9, BLACK); ring(cx, ry, 17, 5, glow(RGB(3, 2, 1))); ring(cx - 1, ry - 1, 16, 1, WHITE);
  ell(cx, ry + 14, 8, 6, BLACK); ell(cx, ry + 13, 6, 4, glow(YELLOW)); ell(cx - 2, ry + 12, 2, 1, WHITE);
  ell(cx, cy + 5, 13, 4, glow(GOLD));                                  // upper lip, over the ring
  hline(cx - 9, cx + 9, cy + 8, BLACK);
  // the rhythm as beads on the edge, apart as far as they sound apart
  int lit_up = heard && !s_show ? 0 : l->idx;
  int all = 0, at = 0, unit = l->len > 5 ? 2300 : 2700;
  for (int i = 0; i < l->len - 1; i++) all += s_show && l->pat[i] ? unit * 2 : unit;
  for (int i = 0; i < l->len; i++) {
    int32_t a = 0x8000 + all / 2 - at;
    int x = cx + sin_s(a, 56), y = cy - cos_s(a, 56);
    ell(x, y, 6, 6, BLACK);
    ell(x, y, 4, 4, i < lit_up ? (heard ? CYAN : PINK) : RGB(1, 1, 1));
    if (i < lit_up) ell(x - 1, y - 1, 1, 1, WHITE);
    at += s_show && l->pat[i] ? unit * 2 : unit;                       // in the dark they do not tell
  }
}

static void draw_lamps(const Lock *l, int cx, int cy) {
  static const col ON[3] = {RGB(3, 0, 1), RGB(3, 3, 0), RGB(0, 3, 3)}, OFF[3] = {RGB(1, 0, 0), RGB(1, 1, 0), RGB(0, 1, 1)};
  plate(cx, cy);
  // a little singer looks at the lamp and opens its mouth for the tone
  int fx = cx - 19, look = l->lit < 0 ? 0 : l->lit - 1, bob = l->lit >= 0 ? -2 : 0;
  ell(fx, cy + bob, 22, 22, BLACK);
  ell(fx, cy + bob, 20, 20, glow(RGB(0, 2, 1))); ell(fx - 3, cy - 4 + bob, 15, 13, glow(RGB(1, 3, 2)));
  for (int i = -1; i < 2; i += 2) { rrect(fx + i * 21 - 5, cy - 9 + bob, 10, 18, 4, BLACK); rrect(fx + i * 21 - 3, cy - 7 + bob, 6, 14, 3, glow(GOLD)); }   // headphones
  ring(fx, cy + bob, 24, 3, BLACK);
  for (int i = -1; i < 2; i += 2) {
    ell(fx + i * 8, cy - 5 + bob, 5, 6, BLACK); ell(fx + i * 8, cy - 5 + bob, 4, 5, WHITE);
    ell(fx + i * 8 + (l->lit >= 0 ? 2 : 0), cy - 5 + look * 3 + bob, 2, 2, BLACK);
  }
  if (l->lit >= 0) { ell(fx, cy + 8 + bob, 6, 6 - look, BLACK); ell(fx, cy + 11 + bob, 3, 2, HOT); }
  else { hline(fx - 5, fx + 5, cy + 8, BLACK); hline(fx - 3, fx + 3, cy + 9, BLACK); }
  // the lamps sit where the buttons are
  for (int i = 0; i < 3; i++) {
    int x = cx + (i == 1 ? 32 : 17), y = cy + (i - 1) * 33, on = l->lit == i;
    if (on) { ell(x, y, 19, 19, OFF[i]); ring(x, y, 18, 2, ON[i]); }
    ell(x, y, 15, 15, BLACK);
    ell(x, y, 13, 13, on ? ON[i] : OFF[i]);
    ell(x - 4, y - 6, 4, 3, on ? WHITE : glow(ON[i]));
    if (i == 1) ell(x, y + 1, 4, 4, on ? BLACK : glow(ON[i])); else arrow(x, y + 1, 8, i / 2, on ? BLACK : glow(ON[i]));
  }
  for (int i = 0; i < l->len; i++) {                                 // how far along
    int32_t a = 0xC000 - (2 * i - l->len + 1) * 1150;
    int x = cx + sin_s(a, 56), y = cy - cos_s(a, 56);
    ell(x, y, 5, 5, BLACK);
    ell(x, y, 3, 3, i < l->idx ? (l->stage == ST_SHOW ? CYAN : GREEN) : RGB(1, 1, 1));
  }
}

static void draw_laser(const Lock *l, int cx, int cy) {
  plate(cx, cy);
  int oy = cy + 32;                                                   // here the beam comes from
  ell(cx, oy, 9, 7, glow(RGB(2, 2, 3)));
  #define LA(v) ((v) * 88)                                            // -100..100 to an angle
  for (int v = -100; v <= 100; v += 5) {
    int32_t a = LA(v);
    bool in = abs(v - l->zone) <= l->half;
    int r0 = 58, r1 = s_show && in ? 72 : 63;
    col c = s_show && in ? (l->inside ? WHITE : GREEN) : glow(RGB(1, 1, 2));
    GPoint p[4] = {GPoint(cx + sin_s(a - 180, r0), oy - cos_s(a - 180, r0)), GPoint(cx + sin_s(a + 180, r0), oy - cos_s(a + 180, r0)),
                   GPoint(cx + sin_s(a + 180, r1), oy - cos_s(a + 180, r1)), GPoint(cx + sin_s(a - 180, r1), oy - cos_s(a - 180, r1))};
    poly4(p[0], p[1], p[2], p[3], c);
  }
  int32_t a = LA(l->aim);
  int bx = cx + sin_s(a, 66), by = oy - cos_s(a, 66);
  col c = l->inside ? GREEN : HOT;
  line(cx, oy, bx, by, 5, l->inside ? RGB(0, 1, 0) : RGB(1, 0, 0));
  line(cx, oy, bx, by, 3, c);
  line(cx, oy, bx, by, 1, WHITE);
  ell(bx, by, 6, 6, c); ell(bx, by, 3, 3, WHITE);
  if (l->inside && g.t & 1) spark(bx, by, 1, 20, WHITE, GREEN, 0);
  int done = l->charge * 24 / l->need;                                // lights around the rim fill up
  for (int i = 0; i < 24; i++) {
    int32_t b = i * 0x10000 / 24 + 0x8000;
    ell(cx + sin_s(b, 56), cy - cos_s(b, 56), 3, 3, i < done ? GREEN : BLACK);
  }
}

static void gem(int x, int y, col c) { ell(x, y, 5, 5, BLACK); ell(x, y, 3, 3, c); px(x - 1, y - 1, WHITE); }

static void draw_rings(const Lock *l, int cx, int cy) {
  metal(g.t / 24 + drive_tilt(&g_drive) / 40, s_light);
  blit(&b_metal, cx - 59, cy - 59);
  bool a_ok = l->pos == l->goal[l->part], b_ok = l->pos2 == l->goal2, clear = s_show && l->level <= 2;
  for (int i = 0; i < 12; i++) {
    int32_t a = s_ang + i * 0x10000 / 12, b = s_ang2 + i * 0x10000 / 12;
    line(cx + sin_s(a, 56), cy - cos_s(a, 56), cx + sin_s(a, 47), cy - cos_s(a, 47), i % 3 ? 1 : 2, BLACK);
    line(cx + sin_s(b, 36), cy - cos_s(b, 36), cx + sin_s(b, 27), cy - cos_s(b, 27), i % 3 ? 1 : 2, BLACK);
  }
  // early on the gems tell the truth: both under the arrow is open
  int32_t a = s_ang - (clear ? l->turned * 0x10000 / l->n - (l->pos - l->goal[l->part]) * 0x10000 / l->n : 0);
  int32_t b = s_ang2 - (clear ? l->turned2 * 0x10000 / l->n - (l->pos2 - l->goal2) * 0x10000 / l->n : 0);
  if (g.t / 4 % 2) ring(cx, cy, l->active ? 39 : 59, 2, YELLOW);
  gem(cx + sin_s(a, 51), cy - cos_s(a, 51), s_show && a_ok ? GREEN : HOT);
  gem(cx + sin_s(b, 31), cy - cos_s(b, 31), s_show && b_ok ? GREEN : CYAN);
  ell(cx, cy, 18, 18, RGB(1, 0, 1));
  ell(cx, cy, 13, 13, s_show && a_ok && b_ok ? WHITE : s_show && (a_ok || b_ok) ? GOLD : BLACK);
  if (s_show && a_ok) line(cx, cy - 58, cx, cy - (b_ok ? 10 : 40), 5, YELLOW);
  if (s_show && a_ok) line(cx, cy - 58, cx, cy - (b_ok ? 10 : 40), 1, WHITE);
  pointer(cx, cy);
}

// ---------------------------------------------------------------------------
// Around the lock
// ---------------------------------------------------------------------------
static void hud(void) {
  const Run *r = &g_run;
  int w = PBL_IF_ROUND_ELSE(84, 118), x = PBL_IF_ROUND_ELSE(CX - w / 2, 8), y = PBL_IF_ROUND_ELSE(9, 6);
  int full = r->mode == M_ENDLESS ? 60000 : r->limit, fill = clamp((int)((int64_t)r->time * (w - 4) / full), 0, w - 4);
  bool low = r->time < 12000;
  rrect(x, y, w, 11, 5, BLACK);
  rrect(x + 2, y + 2, w - 4, 7, 3, low && g.t & 8 ? RGB(2, 0, 0) : RGB(1, 1, 1));
  if (fill > 3) {
    rrect(x + 2, y + 2, fill, 7, 3, low ? RGB(3, 0, 0) : r->used <= r->par && r->par ? GREEN : GOLD);
    hline(x + 4, x + fill - 1, y + 3, low ? PINK : r->used <= r->par && r->par ? RGB(2, 3, 2) : YELLOW);
  }
  if (r->par && r->used <= r->par) {                                  // up to here: a star for speed
    int sx = x + 2 + (int)((int64_t)(r->limit - r->par) * (w - 4) / r->limit);
    star(sx, y + 5, 5, 0, YELLOW, BLACK);
  }
  // alarm lights: when all of them are on, it is over
  int n = r->max_strikes, lx = PBL_IF_ROUND_ELSE(CX - n * 9 + 9, W - 9 - n * 18 + 9), ly = PBL_IF_ROUND_ELSE(29, 12);
  for (int i = 0; i < n; i++) {
    bool on = i < r->strikes;
    int cx = lx + i * 18;
    if (on && g.t & 4) ring(cx, ly, 9, 1, HOT);
    ell(cx, ly, 7, 7, BLACK); rect(cx - 7, ly, 15, 7, BLACK);
    ell(cx, ly, 5, 5, on ? RGB(3, 0, 0) : RGB(1, 1, 2)); rect(cx - 5, ly, 11, 3, on ? RGB(3, 0, 0) : RGB(1, 1, 2));
    ell(cx - 2, ly - 2, 1, 1, on ? WHITE : RGB(2, 2, 3)); rect(cx - 6, ly + 4, 13, 2, RGB(2, 2, 2));
  }
}

static const char *hint(const Lock *l) {
  bool tilt = g_save.tilt > 0;
  bool new = !(g_save.seen >> l->type & 1) || l->level <= 2;
  if (g_run.guard == G_STEPS) return "FOOTSTEPS!";
  if (g_run.guard == G_LAMP) return "HOLD STILL!";
  switch (l->type) {
    case L_KNOCK: return l->stage == ST_INPUT ? "KNOCK: SELECT" : "LISTEN...";
    case L_LAMPS: return l->stage == ST_INPUT ? "REPEAT IT!" : "WATCH...";
    case L_DIAL:
      if (!new) return NULL;
      if (l->found && s_show) return l->pos == l->goal[l->part] ? "NOW: SELECT!" : "BACK A LITTLE";
      return lock_dir(l) > 0 ? (tilt ? "TILT RIGHT" : "HOLD DOWN") : tilt ? "TILT LEFT" : "HOLD UP";
    case L_HOT: return !new ? NULL : s_show && l->level <= 2 && l->pos == l->goal[l->part] ? "NOW: SELECT!" : "FAST = CLOSE";
    case L_PINS: return !new ? NULL : l->found && s_show && l->pos == l->goal[l->part] ? "NOW: SELECT!" : tilt ? "TILT TO LIFT" : "HOLD UP";
    case L_RINGS: return !new ? NULL : l->pos == l->goal[l->part] && s_show ? (l->active ? "INNER RING" : "NOW: SELECT!") : l->active ? "SELECT: OUTER" : "OUTER RING";
    default: return !new ? NULL : "AIM AT GREEN";
  }
}

static void footer(void) {
  const Run *r = &g_run;
  const Lock *l = &r->lock;
  int y = PBL_IF_ROUND_ELSE(226, 209);
  const char *s = r->state == R_PLAY ? hint(l) : NULL;
  if (s) {
    bool hurry = r->guard == G_LAMP || r->guard == G_STEPS;
    bar(y - 2, 19, hurry ? RGB(2, 0, 0) : NAVY, hurry ? YELLOW : RGB(1, 1, 3));
    label(s, y + 2, WHITE, hurry || s[0] == 'N' ? YELLOW : CYAN);
    return;
  }
  if (r->mode == M_ENDLESS) {
    char t[20];
    snprintf(t, sizeof(t), "%d  -  %d", r->opened, (int)r->score);
    bar(y - 2, 19, NAVY, GOLD);
    label(t, y + 2, WHITE, YELLOW);
    return;
  }
  for (int i = 0; i < r->n; i++) {                                    // the locks of this safe
    int x = CX + (2 * i - r->n + 1) * 13;
    rrect(x - 12, y - 4, 24, 22, 6, BLACK);
    if (i == r->idx && r->state == R_PLAY) { rrect(x - 11, y - 3, 22, 20, 5, HOT); }
    if (i < r->idx) { rrect(x - 11, y - 3, 22, 20, 5, RGB(0, 2, 0)); line(x - 5, y + 7, x - 1, y + 11, 3, WHITE); line(x - 1, y + 11, x + 6, y + 2, 3, WHITE); }
    else icon(&b_locks, r->def[i].type, x, y + 7);
  }
}

static void parts(const Lock *l, int cx, int y) {                     // small lamps under the lock
  int n = l->type == L_LASER ? 0 : l->type == L_LAMPS ? 0 : l->parts;
  if (n < 2 || l->type == L_PINS) return;
  if (l->type == L_KNOCK) y += 3;
  rrect(cx - n * 6 - 3, y - 6, n * 12 + 6, 12, 5, BLACK);
  for (int i = 0; i < n; i++) ell(cx + (2 * i - n + 1) * 6, y, 4, 4, i < l->part ? GREEN : i == l->part && g.t & 8 ? GOLD : RGB(1, 1, 1));
}

static void draw_guard(void) {
  const Run *r = &g_run;
  if (r->guard == G_AWAY) return;
  int t = r->guard_len - r->guard_t, y = H - 104, x;
  if (r->guard == G_STEPS) x = -78 + t * 48 / r->guard_len;
  else if (r->guard == G_LAMP) x = -30 + ease(s_lamp_t, 8, 0, 14);
  else x = -16 - t * 80 / r->guard_len;
  int step = r->guard == G_STEPS ? abs(sin_s(t * 60, 4)) : 0;
  blit(&b_guard, x + PBL_IF_ROUND_ELSE(26, 0), y - step - PBL_IF_ROUND_ELSE(22, 14));
  if (r->guard == G_STEPS && t / 260 % 2) text(F_BIG, "!", x + 84 + PBL_IF_ROUND_ELSE(26, 0), y - 36, YELLOW, GOLD, BLACK);
}

static void draw_pop(void) {
  int t = g_run.pop_t, cy = MY, out = t > 1050 ? (t - 1050) : 0;
  // rays burst out of the lock
  for (int i = 0; i < 14; i++) {
    int32_t a = i * 4681 + t * 7;
    int r1 = clamp(t / 2, 0, 190), r0 = clamp(t / 4 - 30, 14, 120);
    tri(GPoint(MX + sin_s(a, r0), cy - cos_s(a, r0)), GPoint(MX + sin_s(a - 700, r1), cy - cos_s(a - 700, r1)), GPoint(MX + sin_s(a + 700, r1), cy - cos_s(a + 700, r1)), i & 1 ? YELLOW : WHITE);
  }
  if (t < 90) return;
  int slide = ease((t - 90) / 12, 14, W, 0) - out * 2, half = 37 - (out > 160 ? (out - 160) / 3 : 0);
  if (half < 1) return;
  static const col BAND[3] = {RGB(2, 0, 2), RGB(0, 1, 2), RGB(2, 0, 0)};
  col c = BAND[s_pop_who];
  for (int j = -half; j <= half; j++) hline(0, W, cy + j, abs(j) > half - 3 ? BLACK : abs(j) > half - 5 ? WHITE : c);
  for (int i = 0; i < 12; i++) {                                      // speed lines
    int y = cy - 32 + i * 37 % 64, x = W - (t / 2 + i * 71) % (W + 80);
    if (abs(y - cy) < half - 5) hline(x, x + 34 + i * 3, y, i & 1 ? WHITE : lit(c, LIGHT_DIM));
  }
  blit_part(&b_cut, 0, 260, CX - 130 + slide, cy - 38, cy - half + 5, cy + half - 4);
  if (t > 260 && !out) {
    int b = clamp((t - 260) / 14, 0, 12);
    text_mid(F_BIG, s_word, CX, cy + 44 - (b < 12 ? sin_s(b * 2730, 9) : 0), WHITE, YELLOW, BLACK);
  }
}

static void draw_play(void) {
  Run *r = &g_run;
  const Lock *l = &r->lock;
  s_show = show_cues();
  s_light = l->dark && r->state == R_PLAY ? LIGHT_NIGHT : LIGHT_DAY;
  int room = s_red & 2 ? LIGHT_ALARM : s_light == LIGHT_NIGHT ? LIGHT_NIGHT : r->guard == G_LAMP ? LIGHT_NIGHT : LIGHT_DAY;
  s_ox = s_shake ? sin_s(s_shake * 17000, s_shake / 2) : 0;
  s_oy = s_bounce ? -abs(sin_s(s_bounce * 4096, 5)) : 0;
  bmp_light(&b_room, room == LIGHT_DAY ? LIGHT_DIM : room);
  bmp_light(&b_safe, room);
  blit(&b_room, 0, 0);
  if (room == LIGHT_DAY) ring(MX, MY, 108, 2, RGB(2, 1, 3));          // a spotlight edge
  blit(&b_safe, SAFE_X + s_ox, SAFE_Y + s_oy);
  int cx = MX + s_ox, cy = MY + s_oy;
  if (r->state == R_PLAY && !s_cut_in) {
    switch (l->type) {
      case L_DIAL: draw_dial(l, cx, cy); break;
      case L_KNOCK: draw_knock(l, cx, cy); break;
      case L_HOT: draw_hot(l, cx, cy); break;
      case L_PINS: draw_pins(l, cx, cy); break;
      case L_LASER: draw_laser(l, cx, cy); break;
      case L_LAMPS: draw_lamps(l, cx, cy); break;
      default: draw_rings(l, cx, cy); break;
    }
    parts(l, cx, cy + 70);
    if (s_hit) { star(cx, cy - R - 2, 4 + s_hit / 2, s_hit * 2000, WHITE, YELLOW); }
  }
  if (r->guard == G_LAMP) {
    int swing = sin_s(s_lamp_t * 900, 26);
    night(MX + swing - 6, MY + sin_s(s_lamp_t * 1700, 8), 80);
  }
  bits_draw();
  if (r->state != R_POP) draw_guard();
  hud();
  footer();
  if (r->state == R_POP) draw_pop();
  if (r->guard == G_LEAVE && s_red) text_mid(F_BIG, "HEY!", CX, MY - 14, WHITE, RGB(3, 1, 0), BLACK);
  if (s_smoke) text_mid(F_BIG, "POOF!", CX, MY - 14, WHITE, RGB(2, 2, 3), BLACK);
  if (g.ready > 0 && !g.paused) {
    int y = MY - 20, in = ease(g.t, 10, W, 0);
    for (int j = 0; j < 42; j++) hline(0, W, y + j, j < 2 || j > 39 ? GOLD : PLUM);
    text_mid(F_BIG, LOCK_NAME[l->type], CX + (g.t > 10 ? 0 : 0), y + 11, WHITE, YELLOW, BLACK);
    (void)in;
  }
}

// ---------------------------------------------------------------------------
// After the heist
// ---------------------------------------------------------------------------
static void result_won(void) {
  const Run *r = &g_run;
  int t = g.t;
  char s[24];
  rays(CX, H / 2 - 30, t * 160, VIOLET, RGB(2, 0, 2));
  blit(&b_crew[0], PBL_IF_ROUND_ELSE(CX - 14, CX - 18) + ease(t - 6, 14, 170, 0), PBL_IF_ROUND_ELSE(40, 22) - abs(sin_s(t * 1500, 4)));
  // the loot jumps out of the safe
  int lx = CX - PBL_IF_ROUND_ELSE(60, 50), ly = PBL_IF_ROUND_ELSE(100, 76) + ease(t, 12, 120, 0), sc = ease(t, 12, 80, 440) + (t < 26 && t > 12 ? sin_s((t - 12) * 4681, 60) : 0);
  star(lx, ly, 44 + sin_s(t * 1200, 3), t * 200, RGB(3, 3, 1), GOLD);
  spr(&b_loot, r->heist % 4 * 40, 0, 40, 40, lx, ly, sc, false, NONE);
  bits_draw();
  int by = PBL_IF_ROUND_ELSE(176, 160);
  if (t > 14) {
    bar(by - 4, PBL_IF_ROUND_ELSE(64, 66), PLUM, GOLD);
    label(r->mode == M_DAILY ? "DAILY SAFE OPEN!" : HEIST[r->heist].loot, by + 3, WHITE, YELLOW);
    int shown = clamp((t - 20) / 9, 0, 3);
    stars_row(CX, by + 30, 11, 30, g.stars, shown);
    if (t > 50) {
      if (r->mode == M_DAILY && g_save.streak > 1) { snprintf(s, sizeof(s), "DAY %d", g_save.streak); label(s, by + 46, WHITE, CYAN); }
      else coins(CX, by + 44, g.pay, 1);
    }
  }
  if (t > 20 && t % 10 == 0 && t < 80) spark(CX + rnd(120) - 60, 20, 5, 22, (col)(0xC0 | rnd(64)), YELLOW, 1);
}

static void result_lost(void) {
  const Run *r = &g_run;
  int t = g.t;
  char s[28];
  bool endless = r->mode == M_ENDLESS;
  bmp_light(&b_room, !endless && t / 8 % 2 ? LIGHT_ALARM : LIGHT_DIM);
  if (endless && g.best) rays(CX, H / 2, t * 160, VIOLET, RGB(2, 0, 2)); else blit(&b_room, 0, 0);
  int32_t a = t * 1800;                                               // police light
  if (!(endless && g.best)) tri(GPoint(CX, 20), GPoint(CX + sin_s(a, 200) - 40, H), GPoint(CX + sin_s(a, 200) + 40, H), t / 8 % 2 ? RGB(0, 0, 2) : RGB(2, 0, 0));
  blit(&b_crew[0], CX - 66 + (t < 14 ? sin_s(t * 16000, 4) : 0), H - 140 - PBL_IF_ROUND_ELSE(24, 22));
  bits_draw();
  int y = PBL_IF_ROUND_ELSE(24, 8);
  text_mid(F_BIG, endless ? (g.best ? "NEW BEST!" : r->state == R_LATE ? "TIME'S UP!" : "BUSTED!") : r->state == R_LATE ? "TOO SLOW!" : "BUSTED!", CX, y + ease(t, 10, -40, 0), WHITE, RGB(3, 1, 0), BLACK);
  int by = PBL_IF_ROUND_ELSE(192, 176);
  bar(by - 4, 46, PLUM, GOLD);
  if (endless) {
    snprintf(s, sizeof(s), "%d SAFES  %d", r->opened, (int)r->score);
    label(s, by + 3, WHITE, YELLOW);
    snprintf(s, sizeof(s), "BEST %d", (int)g_save.high);
    label(s, by + 22, WHITE, CYAN);
  } else {
    label("SELECT: AGAIN", by + 3, WHITE, YELLOW);
    label(PBL_IF_ROUND_ELSE("DOWN: AWAY", "DOWN: RUN AWAY"), by + 22, WHITE, CYAN);
  }
}

static void draw_end(void) {                       // everybody home, with grandma's music box
  int t = g.t, by = H - PBL_IF_ROUND_ELSE(170, 146), all = 0;
  char s[16];
  rays(CX, H / 2, t * 120, VIOLET, RGB(2, 0, 2));
  blit(&b_crew[1], CX - PBL_IF_ROUND_ELSE(122, 112), by + 6 - abs(sin_s(t * 1400, 5)));
  blit(&b_crew[2], CX - PBL_IF_ROUND_ELSE(12, 22), by - abs(sin_s(t * 1400 + 9000, 5)));
  blit(&b_crew[0], CX - 64, by + 16 - abs(sin_s(t * 1400 + 18000, 6)));
  int ly = PBL_IF_ROUND_ELSE(74, 56) + sin_s(t * 900, 3);
  star(CX, ly, 36, t * 200, RGB(3, 3, 1), GOLD);
  spr(&b_loot, 120, 0, 40, 40, CX, ly, 330, false, NONE);
  bits_draw();
  if (t % 14 == 0) spark(CX + rnd(140) - 70, 10, 4, 22, (col)(0xC0 | rnd(64)), YELLOW, 1);
  text_mid(F_BIG, "HOME!", CX, PBL_IF_ROUND_ELSE(16, 5), WHITE, YELLOW, BLACK);
  int y = PBL_IF_ROUND_ELSE(206, 196);
  for (int j = y + 14; j < H; j++) hline(0, W, j, j > y + 32 ? BLACK : NAVY);
  bar(y, 26, HOT, GOLD);
  for (int i = 0; i < N_HEISTS; i++) for (int k = 0; k < 3; k++) all += g_save.stars[i] >> k & 1;
  snprintf(s, sizeof(s), "%d / 72", all);
  star(CX - 38, y + 12, 8, 0, YELLOW, BLACK);
  text_mid(F_SMALL, s, CX + 12, y + 8, WHITE, YELLOW, BLACK);
}

static void draw_pause(void) {
  darken(0, H);
  text_mid(F_BIG, "PAUSE", CX, H / 2 - 46, WHITE, PINK, BLACK);
  label("SELECT: GO ON", H / 2 - 8, WHITE, YELLOW);
  label("BACK: STOP", H / 2 + 14, WHITE, CYAN);
}

void view_curtain(int pct) {
  static const col C[6] = {RGB(1, 0, 0), RGB(2, 0, 0), RGB(3, 0, 1), RGB(3, 1, 1), RGB(3, 0, 0), RGB(2, 0, 0)};
  int w = (CX + 6) * pct / 100;
  if (w <= 0) return;
  for (int i = 0; i * 5 < w; i++) {
    int x = w - i * 5 - 5;
    for (int y = 0; y < H; y++) {
      int sag = isin(y * 180 / H, 5) * (100 - pct) / 100;              // the hem hangs a little open
      hline(x - sag, x + 4 - sag, y, C[i % 6]);
      hline(W - 1 - x - 4 + sag, W - 1 - x + sag, y, C[i % 6]);
    }
  }
  for (int y = 0; y < H; y++) { int sag = isin(y * 180 / H, 5) * (100 - pct) / 100; hline(w - 2 - sag, w - sag, y, GOLD); hline(W - 1 - w + sag, W + 1 - w + sag, y, GOLD); }
}

void view_draw(void) {
  switch (g.scene) {
    case SC_TITLE: draw_title(); break;
    case SC_OPTIONS: draw_options(); break;
    case SC_MAP: draw_map(); break;
    case SC_BRIEF: draw_brief(); break;
    case SC_SHOP: draw_shop(); break;
    case SC_PLAY: draw_play(); break;
    case SC_END: draw_end(); break;
    default: if (g_run.state == R_WON) result_won(); else result_lost(); break;
  }
  if (g.paused) draw_pause();
}
