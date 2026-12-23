#include "game.h"
#include "glance.h"
#include "player.h"

// ---------------------------------------------------------------------------
// Velvet Vault - opening funny safes by feel, for the Pebble Time 2 (emery)
// and the Pebble Round 2 (gabbro).
//
// main.c   scenes, input, tilt sensor, clock, sound and buzz of a cue, saving
// view.c   everything you see      logic.h  the game itself (lock.c run.c drive.c),
//          without Pebble calls, played by a computer in tools/sim.c
// ---------------------------------------------------------------------------
Save g_save;
Game g;
Run g_run;
Drive g_drive;
const uint8_t TOOL_PRICE[N_TOOLS] = {0, 60, 45, 45, 50};

static Window *s_window;
static Layer *s_layer;
static AppTimer *s_timer;
static uint32_t s_last;
static int s_idle /* ms */, s_wipe, s_next = -1;            // s_wipe: frames of the curtain, scene changes when it is shut
#define WIPE 7

// ---- saving ---------------------------------------------------------------
#define PK_SAVE 1
#define SAVE_VER 1

static void save_store(void) {
  g_save.volume = g_volume;
  g_save.vibes = g_vibes;
  persist_write_data(PK_SAVE, &g_save, sizeof(g_save));  // at most 256 bytes per key
}
static void save_load(void) {
  if (persist_read_data(PK_SAVE, &g_save, sizeof(g_save)) != (int)sizeof(g_save) || g_save.ver != SAVE_VER) {
    g_save = (Save){.ver = SAVE_VER, .volume = 2, .vibes = 1, .tilt = 2};
  }
  g_volume = g_save.volume;
  g_vibes = g_save.vibes;
#ifdef GAME_OPEN
  for (int i = 0; i < N_HEISTS; i++) if (!g_save.stars[i]) g_save.stars[i] = 1 | rnd(4) << 1;
  for (int i = 1; i < N_TOOLS; i++) g_save.tools[i] = 9;
  g_save.coins = 999;
  g_save.stars[N_HEISTS - 1] = 0;
#endif
  g_save.last %= N_HEISTS;
  g_save.tool %= N_TOOLS;
}

bool heist_open(int h) {
  int far = -1;
  for (int i = 0; i < N_HEISTS; i++) if (g_save.stars[i]) far = i;
  return h <= far + (far >= 2 ? 2 : 1);            // one difficult safe never blocks the way
}

uint32_t today(void) {                             // days since 1970 for the date on the watch
  time_t now = time(NULL);
  struct tm *t = localtime(&now);
  int y = t->tm_year + 1900 - (t->tm_mon < 2), era = y / 400, yoe = y - era * 400;
  int doy = (153 * ((t->tm_mon + 10) % 12) + 2) / 5 + t->tm_mday - 1;
  return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

// The first safes of every kind teach with light and a clear tone. After that the
// tone is only a little lower than a tick, and the wrist has to do the work.
Spot spot_help(void) {
  const Lock *l = &g_run.lock;
  bool buzz = buzz_works(), snd = snd_works();
  if (g_save.cues == HINTS_ALL || !(buzz || snd)) return SPOT_LIGHT;       // nothing to feel or hear: show it
  if (g_save.cues == HINTS_OFF) return buzz ? SPOT_FEEL : SPOT_SOFT;
  if (!l->dark && (l->level <= 2 || g_run.tool == TOOL_STETHO)) return SPOT_LIGHT;
  return buzz ? SPOT_SOFT : SPOT_CLEAR;
}

bool show_cues(void) {
  const Lock *l = &g_run.lock;
  if (lock_turns(l->type) && (l->type != L_HOT || g_save.cues == HINTS_OFF)) return spot_help() == SPOT_LIGHT;
  return !l->dark || g_save.cues == HINTS_ALL || !(buzz_works() || snd_works());
}

// ---- scenes ---------------------------------------------------------------
static uint32_t now_ms(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (uint32_t)s * 1000 + ms;
}

static bool s_away;                                // a notification is over the game
static uint32_t s_day;                             // the day of this daily safe, also when midnight passes
static void start_daily(void) { s_day = today(); run_daily(&g_run, s_day); }

static void enter(Scene s) {
  if (s == SC_PLAY && g.scene == SC_RESULT) start_daily();   // only the daily safe goes straight on
  bool city = (s == SC_TITLE && g.scene == SC_OPTIONS) || (s == SC_OPTIONS && g.scene == SC_TITLE);
  g.scene = s;
  g.t = city ? 60 : 0;
  g.paused = false;
  if (s == SC_PLAY) {
    snd_stop();
    drive_button(&g_drive, 0);
    g_drive.sens = g_save.tilt;
    drive_reset(&g_drive);
    g.ready = 1500;
    g.paused = s_away;
  }
  if (!city) view_load();
#ifdef GAME_TEST
  APP_LOG(APP_LOG_LEVEL_INFO, "scene %d heist %d: heap free %d, used %d", s, g_run.heist + 1, (int)heap_bytes_free(), (int)heap_bytes_used());
#endif
}

static void go(Scene s) {                          // through the velvet curtain
  if (s_next >= 0) return;
  s_next = s;
  s_wipe = 0;
}

static void start_heist(void) {
  int tool = g_save.tool;
  if (tool && !g_save.tools[tool]) tool = g_save.tool = 0;
  if (tool) g_save.tools[tool]--;
  g_save.last = g.heist;
  run_heist(&g_run, g.heist, tool, rand() * 31u + time(NULL));
  if (tool && !g_save.tools[tool]) g_save.tool = 0;
  save_store();
  go(SC_PLAY);
}

// ENDLESS: what is earned counts, also for who stops half-way
static void bank_endless(void) {
  g.pay = g_run.opened * 6;
  if (g_run.opened > g_save.best_opened) g_save.best_opened = g_run.opened;
  if ((uint32_t)g_run.score > g_save.high) { g_save.high = g_run.score; g.best = true; }
  g_save.coins = clamp(g_save.coins + g.pay, 0, 9999);
}

static void finish(void) {
  g.stars = run_stars(&g_run);
  g.pay = 0;
  g.best = false;
  g.old_stars = 0;
  if (g_run.mode == M_HEIST) {
    g.old_stars = g_save.stars[g_run.heist];
    g.pay = run_pay(&g_run, g.old_stars);
    g_save.stars[g_run.heist] |= g.stars;
  } else if (g_run.mode == M_DAILY && g.stars) {
    uint32_t d = s_day;
    if (g_save.daily_day != d || !g_save.daily_stars) {
      g_save.streak = g_save.daily_day + 1 == d && g_save.daily_stars ? g_save.streak + 1 : 1;
      g.pay = 80 + 10 * clamp(g_save.streak, 0, 7);
      g_save.daily_stars = 0;
    } else g.pay = 10;
    g_save.daily_day = d;
    g_save.daily_stars |= g.stars;
  } else if (g_run.mode == M_ENDLESS) {
    bank_endless();
  }
  if (g_run.mode != M_ENDLESS) g_save.coins = clamp(g_save.coins + g.pay, 0, 9999);
  save_store();
  sfx(g.stars || g.best ? S_WIN : S_LOSE);
  go(SC_RESULT);
}

// ---- a cue: motor, sound and picture --------------------------------------
static void cues(const Cues *q) {
  static const uint8_t SOUND[C_COUNT] = {
    [C_TICK] = S_TICK, [C_DECOY] = S_SOFT, [C_HIT] = S_HIT, [C_HIT2] = S_HIGH, [C_GEIGER] = S_BEEP, [C_KNOCK] = S_KNOCK, [C_TAP] = S_TAP,
    [C_LAMP0] = S_LAMP0, [C_LAMP1] = S_LAMP1, [C_LAMP2] = S_LAMP2, [C_IN] = S_IN, [C_OUT] = S_OUT, [C_CHARGE] = S_CHARGE, [C_PART] = S_PART,
    [C_BAD] = S_BAD, [C_AGAIN] = S_COUNT, [C_OPEN] = S_POP, [C_STEPS] = S_STEPS, [C_LAMP] = S_GUARD, [C_GONE] = S_IN, [C_SEEN] = S_SEEN, [C_SMOKE] = S_SMOKE,
  };
  for (int i = 0; i < q->n; i++) {
    Cue c = q->c[i];
    static uint32_t seg[6];
    int n = buzz_works() ? feel(c, now_ms(), g_vibes > 1, seg) : 0, ms = 0;
    for (int k = 0; k < n; k++) ms += seg[k];
    if (n) { buzz_play(seg, n); drive_buzzed(&g_drive, ms); }
    int snd = SOUND[c];
    if (c == C_HIT || c == C_HIT2 || c == C_DECOY) {
      Spot h = spot_help();
      if (h == SPOT_FEEL) snd = S_TICK;                                    // all clicks sound the same
      else if (h == SPOT_SOFT && c != C_DECOY) snd = c == C_HIT ? S_HIT_SOFT : S_HIGH_SOFT;
    }
    if (snd < S_COUNT) sfx(snd);
    view_cue(c);
    if (c == C_OPEN) g_save.seen |= 1 << g_run.lock.type;
  }
}

static void nudge(void) {                          // a menu step you can feel
  static uint32_t seg[1] = {15};
  buzz_play(seg, 1);
}

// ---- the robot that plays for GAME_TEST -----------------------------------
#ifdef GAME_TEST
static void robot(Cues *q) {
  static int wait, plan;
  if (s_next >= 0) return;
  switch (g.scene) {
    case SC_TITLE: if (g.t > 40) { g.heist = plan % N_HEISTS; go(plan % 27 == 24 ? SC_SHOP : SC_MAP); } return;
    case SC_SHOP: if (g.t > 30) { plan++; go(SC_TITLE); } return;
    case SC_MAP: if (g.t > 25) { g_save.tool = plan / 27 % N_TOOLS; g_save.tools[g_save.tool] = 9; go(SC_BRIEF); } return;
    case SC_BRIEF:
      if (g.t > 30) {
        if (plan % 27 == 25) { start_daily(); go(SC_PLAY); }
        else if (plan % 27 == 26) { run_endless(&g_run, plan); go(SC_PLAY); }
        else start_heist();
      }
      return;
    case SC_RESULT:
      if (g.t == 80) APP_LOG(APP_LOG_LEVEL_INFO, "plan %d heist %d state %d stars %d strikes %d left %d s score %d", plan, g_run.heist + 1, g_run.state, g.stars, g_run.strikes, (int)g_run.time / 1000, (int)g_run.score);
      if (g.t > 90 && plan % 27 == 23 && g_run.state == R_WON) { plan++; go(SC_END); return; }
      if (g.t > 90) { plan++; go(plan % 5 ? SC_MAP : SC_TITLE); g.heist = plan % N_HEISTS; }
      return;
    case SC_END: if (g.t > 80) go(SC_TITLE); return;
    case SC_PLAY: break;
    default: return;
  }
  Lock *l = &g_run.lock;
  if (g_run.state != R_PLAY || g.ready > 0) return;
  if (g_run.guard == G_STEPS || g_run.guard == G_LAMP) { drive_button(&g_drive, 0); return; }
  if (g_run.mode == M_ENDLESS && g_run.opened >= 6) return;           // enough, let the clock run out
  if (wait > 0) { wait--; return; }
  int d = 0, n = l->n;
  switch (l->type) {
    case L_DIAL: d = l->found && l->pos != l->goal[l->part] ? -lock_dir(l) : lock_dir(l); if (l->pos == l->goal[l->part] && l->found) d = 9; break;
    case L_HOT: { int k = ((l->goal[l->part] - l->pos) % n + n) % n; d = !k ? 9 : k <= n / 2 ? 1 : -1; break; }
    case L_PINS: { int k = l->goal[l->part] - l->pos; d = !k ? 9 : k > 0 ? 1 : -1; break; }
    case L_RINGS: {
      int k = l->active ? ((l->goal2 - l->pos2) % n + n) % n : ((l->goal[l->part] - l->pos) % n + n) % n;
      d = !k ? (l->active ? 0 : 9) : 1;
      break;
    }
    case L_LASER: g_drive.aim_btn = (l->zone - drive_tilt(&g_drive) / 4) * 256; return;
    case L_KNOCK:
      if (l->stage == ST_INPUT && (l->idx == 0 || l->idle > (l->pat[l->idx - 1] ? 690 : 310))) run_key(&g_run, K_SELECT, q);
      return;
    default:
      if (l->stage == ST_INPUT && l->idle > 300) run_key(&g_run, l->pat[l->idx], q);
      return;
  }
  if (d == 9) { drive_button(&g_drive, 0); run_key(&g_run, K_SELECT, q); wait = 8; }
  else if (d != g_drive.btn) drive_button(&g_drive, d);
}
#endif

// ---- frames ---------------------------------------------------------------
static void layer_update(Layer *layer, GContext *ctx) {
#ifdef GAME_PERF
  static int sum, frames;
  static uint32_t since;
  uint32_t t0 = now_ms();
#endif
  if (!gfx_begin(ctx)) return;
  view_draw();
  if (s_next >= 0 || s_wipe > 0) view_curtain(clamp((s_next >= 0 ? s_wipe : s_wipe - 1) * 100 / WIPE, 0, 100));
  gfx_end(ctx);
#ifdef GAME_PERF
  sum += now_ms() - t0;
  if (++frames == 60) {
    APP_LOG(APP_LOG_LEVEL_INFO, "scene %d lock %d: %d ms to draw, %d ms per frame, heap free %d", g.scene, g_run.lock.type, sum / 60, (int)(t0 - since) / 60, (int)heap_bytes_free());
    sum = frames = 0;
    since = t0;
  }
#endif
}

// Drawing takes long: the sound must not run dry meanwhile.
static void layer_paint(Layer *layer, GContext *ctx) {
  player_poll();
  layer_update(layer, ctx);
  player_poll();
}

static void play_tick(int ms) {
  Cues q = {0};
  AccelData a;
  bool ok = accel_service_peek(&a) == 0;
  drive_sample(&g_drive, ms, ok, ok ? a.x : 0, ok && a.did_vibrate);
  if (abs(drive_tilt(&g_drive)) > 90) s_idle = 0;  // somebody is turning
  if (g.ready > 0) {                               // the name of the lock; level is how the watch is held now
    g.ready -= ms;
    drive_level(&g_drive, true);
    return;
  }
#ifdef GAME_TEST
  robot(&q);
#endif
  run_tick(&g_run, ms, &q, &g_drive);
  cues(&q);
  if (g_run.state > R_POP && s_next < 0) finish();
}

static void tick(void *ctx) {
  uint32_t now = now_ms();
  int ms = clamp((int)(now - s_last), 5, g.paused ? 200 : 80);
  s_last = now;
  s_idle += ms;
  if (s_next >= 0) {
    if (++s_wipe > WIPE) {
      Scene s = s_next;
      s_next = -1;
      s_wipe = WIPE;
      enter(s);
      s_last = now_ms();
    }
  } else if (s_wipe > 0) s_wipe--;
  if (!g.paused) {
    g.t++;
    if (g.scene == SC_PLAY && s_next < 0 && !s_wipe) play_tick(ms);
#ifdef GAME_TEST
    else { Cues q = {0}; if (g.scene != SC_PLAY) robot(&q); }
    s_idle = 0;
#endif
    if (g.scene == SC_RESULT && g_run.state == R_WON && g.t < 60) {
      for (int i = 0; i < 3; i++) if (g.t == 20 + i * 9 + 9 && g.stars >> i & 1) { sfx(S_STAR); nudge(); }
      if (g.t == 51 && g.pay) sfx(S_COIN);
    }
    if (g.scene == SC_END && g.t == 10) sfx(S_BOX);
    if (g.scene == SC_TITLE && g.t == 12) snd_theme();
    view_tick();
  }
  if (g.t % 60 == 0 && g.scene == SC_PLAY && !g.paused) light_enable_interaction();
  layer_mark_dirty(s_layer);
  // nobody there: pause, and later hand the watch back
  if (s_idle > 60000 && g.scene == SC_PLAY && !g.paused) { g.paused = true; drive_button(&g_drive, 0); }
  if (s_idle > (g.paused ? 900000 : 180000)) { window_stack_pop_all(true); return; }
  s_timer = app_timer_register(g.paused ? 150 : clamp(TICK_MS - (int)(now_ms() - now), 2, TICK_MS), tick, NULL);
}

// ---- input ----------------------------------------------------------------
static void resume(void) {
  g.paused = false;
  s_last = now_ms();
  g.ready = 700;                                   // take the new level first
}

static void menu_key(ButtonId b) {
  int up = b == BUTTON_ID_UP ? -1 : b == BUTTON_ID_DOWN ? 1 : 0;
  bool ok = b == BUTTON_ID_SELECT;
  if (s_next >= 0) return;
  nudge();
  switch (g.scene) {
    case SC_TITLE:
      sfx(ok ? S_OK : S_MENU);
      if (up) { g.menu = (g.menu + N_MENU + up) % N_MENU; return; }
      if (g.menu == MENU_HEISTS) go(SC_MAP);
      if (g.menu == MENU_DAILY) { start_daily(); go(SC_PLAY); }
      if (g.menu == MENU_ENDLESS) { run_endless(&g_run, rand() * 17u + time(NULL)); go(SC_PLAY); }
      if (g.menu == MENU_SHOP) { g.row = 0; g.bought = g.poor = false; go(SC_SHOP); }
      if (g.menu == MENU_OPTIONS) { g.row = 0; enter(SC_OPTIONS); }
      return;
    case SC_OPTIONS:
      if (up) { g.row = (g.row + N_OPTIONS + up) % N_OPTIONS; sfx(S_MENU); return; }
      if (g.row == 0) g_volume = (g_volume + 1) % 4;
      if (g.row == 1) { g_vibes = (g_vibes + 1) % 3; static uint32_t seg[6]; int n = feel(C_HIT, now_ms(), g_vibes > 1, seg); if (g_vibes) buzz_play(seg, n); }
      if (g.row == 2) g_save.tilt = (g_save.tilt + 1) % 4;
      if (g.row == 3) g_save.cues = g_save.cues == HINTS_ALL ? HINTS_NORMAL : g_save.cues == HINTS_NORMAL ? HINTS_OFF : HINTS_ALL;
      sfx(S_HIT);
      save_store();
      return;
    case SC_MAP:
      if (up) { g.heist = (g.heist + N_HEISTS + up) % N_HEISTS; sfx(S_MENU); return; }
      if (heist_open(g.heist)) { sfx(S_OK); go(SC_BRIEF); } else sfx(S_NO);
      return;
    case SC_BRIEF:
      if (up) {                                    // next tool that we have
        do g_save.tool = (g_save.tool + N_TOOLS + up) % N_TOOLS; while (g_save.tool && !g_save.tools[g_save.tool]);
        sfx(S_MENU);
        return;
      }
      sfx(S_OK);
      start_heist();
      return;
    case SC_SHOP: {
      if (up) { g.row = (g.row + N_TOOLS - 1 + up) % (N_TOOLS - 1); g.bought = g.poor = false; sfx(S_MENU); return; }
      int k = g.row + 1;
      g.bought = g_save.coins >= TOOL_PRICE[k] && g_save.tools[k] < 99;
      g.poor = !g.bought;
      view_cue(C_PART);                            // a little hop
      if (g.bought) { g_save.coins -= TOOL_PRICE[k]; g_save.tools[k]++; g_save.tool = k; save_store(); }
      sfx(g.bought ? S_BUY : S_NO);
      return;
    }
    case SC_RESULT:
      if (g.t < 25) return;
      sfx(S_MENU);
      if (g_run.mode == M_DAILY && g_run.state != R_WON && ok) { go(SC_PLAY); return; }
      if (g_run.mode != M_HEIST) { go(SC_TITLE); return; }
      if (g_run.state == R_WON) {
        if (g_run.heist == N_HEISTS - 1) { go(SC_END); return; }
        if (!g.old_stars) g.heist = g_run.heist + 1;
        go(SC_MAP);
      } else if (up > 0) go(SC_MAP);
      else if (ok) go(SC_BRIEF);
      return;
    case SC_END: if (g.t > 40) go(SC_TITLE); return;
    default: return;
  }
}

static void press(ButtonId b, bool down) {
  Key k = b == BUTTON_ID_UP ? K_UP : b == BUTTON_ID_DOWN ? K_DOWN : K_SELECT;
  s_idle = 0;
  if (!down) {
    if (g.scene == SC_PLAY && k != K_SELECT) drive_button(&g_drive, 0);
    return;
  }
  if (g.paused) { if (k == K_SELECT) resume(); return; }
  if (g.scene != SC_PLAY) { menu_key(b); return; }
  if (g.ready > 0 || s_next >= 0 || s_wipe) return;
  Cues q = {0};
  int type = g_run.lock.type;
  if (k != K_SELECT && g_run.state == R_PLAY && (lock_turns(type) || type == L_LASER)) drive_button(&g_drive, run_dir(&g_run, k));
  else run_key(&g_run, k, &q);
  cues(&q);
}

static void raw_down(ClickRecognizerRef r, void *ctx) { press(click_recognizer_get_button_id(r), true); }
static void raw_up(ClickRecognizerRef r, void *ctx) { press(click_recognizer_get_button_id(r), false); }

static void back_click(ClickRecognizerRef r, void *ctx) {
  s_idle = 0;
  if (s_next >= 0) return;
  switch (g.scene) {
    case SC_TITLE: window_stack_pop(true); return;
    case SC_OPTIONS: enter(SC_TITLE); sfx(S_MENU); return;
    case SC_BRIEF: go(SC_MAP); return;
    case SC_PLAY:
      if (!g.paused) { g.paused = true; drive_button(&g_drive, 0); snd_stop(); return; }
      if (g_run.mode == M_ENDLESS) { bank_endless(); save_store(); }
      go(g_run.mode == M_HEIST ? SC_MAP : SC_TITLE);
      return;
    case SC_RESULT: go(g_run.mode == M_HEIST ? SC_MAP : SC_TITLE); return;
    default: go(SC_TITLE); return;
  }
}

static void click_config(void *ctx) {
  window_raw_click_subscribe(BUTTON_ID_UP, raw_down, raw_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_SELECT, raw_down, raw_up, NULL);
  window_raw_click_subscribe(BUTTON_ID_DOWN, raw_down, raw_up, NULL);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click);
}

// Touch is only an extra: a tap is SELECT, the upper or lower edge is UP or
// DOWN in a menu, and the three lamps can be tapped. The 46 px on the left do
// nothing, some Time 2 panels misread the height there.
static void touch_handler(const TouchEvent *e, void *ctx) {
  if (e->type != TouchEvent_Touchdown || e->x < 46) return;
  s_idle = 0;
  light_enable_interaction();
  if (g.scene == SC_PLAY && !g.paused) {
    if (g_run.lock.type == L_LAMPS) press(e->y < H / 2 - 14 ? BUTTON_ID_UP : e->y < H / 2 + 20 ? BUTTON_ID_SELECT : BUTTON_ID_DOWN, true);
    else press(BUTTON_ID_SELECT, true);
    return;
  }
  if (g.paused || g.scene == SC_RESULT || g.scene == SC_END) { press(BUTTON_ID_SELECT, true); return; }
  if (g.scene == SC_OPTIONS || g.scene == SC_SHOP) {
    int y0 = g.scene == SC_SHOP ? PBL_IF_ROUND_ELSE(66, 56) : H / 2 - 62, r = (e->y - y0) / (g.scene == SC_SHOP ? 36 : 33);
    if (e->y < y0 || r > 3) return;
    if (g.row == r) press(BUTTON_ID_SELECT, true); else { g.row = r; g.bought = g.poor = false; sfx(S_MENU); }
    return;
  }
  press(e->y < H / 4 ? BUTTON_ID_UP : e->y > H * 3 / 4 && g.scene == SC_MAP ? BUTTON_ID_DOWN : BUTTON_ID_SELECT, true);
}

static void focus_handler(bool in_focus) {
  s_away = !in_focus;
  drive_button(&g_drive, 0);
  if (in_focus) { s_last = now_ms(); return; }
  if (g.scene == SC_PLAY) g.paused = true;
  snd_stop();
}

// ---- app ------------------------------------------------------------------
static void init(void) {
  srand(time(NULL));
  save_load();
  g.heist = g_save.last;
  g.scene = SC_RESULT;
  run_heist(&g_run, 0, 0, 1);
  enter(SC_TITLE);
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_click_config_provider(s_window, click_config);
  Layer *root = window_get_root_layer(s_window);
  s_layer = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_layer, layer_paint);
  layer_add_child(root, s_layer);
  accel_data_service_subscribe(0, NULL);  // only for accel_service_peek
  accel_service_set_sampling_rate(ACCEL_SAMPLING_100HZ);
  app_focus_service_subscribe(focus_handler);
  touch_service_subscribe(touch_handler, NULL);
  window_stack_push(s_window, true);
  s_last = now_ms();
  s_timer = app_timer_register(TICK_MS, tick, NULL);
}
// The line under the name in the app menu.
static void glance_update(void) {
  char b[40] = "";
  int stars = 0;
  for (int i = 0; i < N_HEISTS; i++) stars += __builtin_popcount(g_save.stars[i] & 7);
  if (g_save.high) snprintf(b, sizeof(b), "Best: %lu", (unsigned long)g_save.high);
  else if (stars) snprintf(b, sizeof(b), "%d/%d stars", stars, N_HEISTS * 3);
  glance_set(b);
}

static void deinit(void) {
  player_end();
  if (s_timer) app_timer_cancel(s_timer);
  touch_service_unsubscribe();
  app_focus_service_unsubscribe();
  accel_data_service_unsubscribe();
  if (g.scene == SC_PLAY && s_next < 0 && g_run.mode == M_ENDLESS) bank_endless();
  save_store();
  glance_update();
  view_unload();
  layer_destroy(s_layer);
  window_destroy(s_window);
}
int main(void) { init(); app_event_loop(); deinit(); }
