#include "logic.h"

#define D(l) {L_DIAL, l, 0}
#define DX(l) {L_DIAL, l, 1}
#define K(l) {L_KNOCK, l, 0}
#define KX(l) {L_KNOCK, l, 1}
#define T(l) {L_HOT, l, 0}
#define TX(l) {L_HOT, l, 1}
#define P(l) {L_PINS, l, 0}
#define PX(l) {L_PINS, l, 1}
#define Z(l) {L_LASER, l, 0}
#define ZX(l) {L_LASER, l, 1}
#define M(l) {L_LAMPS, l, 0}
#define R(l) {L_RINGS, l, 0}
#define RX(l) {L_RINGS, l, 1}
#define END {L_TYPES, 0, 0}

// name, loot, two short lines, who talks (0 Vera, 1 Pip, 2 Onyx), guard, seconds, third star, loot, locks
const HeistDef HEIST[N_HEISTS] = {
  {"SWEET START", "GIANT LOLLY", "TURN SLOWLY.", "FEEL THE CLICK!", 0, 0, 45, 12, 40, {D(1), END}},
  {"HOLE IN ONE", "LAST DONUT", "RIGHT, LEFT,", "THEN RIGHT!", 0, 0, 50, 15, 40, {D(2), END}},
  {"KNOCK KNOCK", "GOLD GUMBALL", "IT KNOCKS.", "KNOCK BACK!", 1, 0, 40, 8, 45, {K(1), END}},
  {"BAD EGG", "CHOCO EGG", "TWO LOCKS!", "PIECE OF CAKE.", 2, 0, 70, 28, 50, {K(2), D(2), END}},
  {"CAT NAP", "CROSS CAT", "HOT OR COLD?", "FOLLOW THE BUZZ", 1, 0, 45, 16, 50, {T(1), END}},
  {"WET PAINT", "UGLY PORTRAIT", "GUARD COMING?", "HOLD STILL!", 0, 1, 75, 32, 55, {T(2), D(3), END}},
  {"PIN POINT", "DINO EGG", "LIFT EACH PIN", "TILL IT CATCHES", 2, 0, 50, 16, 55, {P(1), END}},
  {"MUMMY ISSUES", "GOLD MASK", "DO NOT WAKE", "THE MUMMY.", 1, 1, 110, 52, 60, {P(2), T(3), END}},
  {"LUCKY LIGHTS", "LUCKY DICE", "WATCH. LISTEN.", "REPEAT!", 1, 0, 45, 12, 60, {M(1), END}},
  {"HIGH ROLLER", "GOLD DUCK", "SOFT CLICKS", "ARE LIARS.", 0, 1, 75, 32, 65, {M(2), D(4), END}},
  {"LASER TAG", "ACE OF HEARTS", "STAY IN THE", "GREEN LIGHT.", 2, 0, 40, 14, 65, {Z(1), Z(2), END}},
  {"HOUSE WINS", "FANCY CROWN", "THREE LOCKS.", "ONE LAZY GUARD", 0, 2, 85, 36, 75, {Z(2), K(3), P(3), END}},
  {"RING THE BELL", "BRASS WHISTLE", "OUTER RING", "GOES FIRST.", 1, 0, 50, 18, 70, {R(1), R(2), END}},
  {"TUNNEL!", "HOT TEAPOT", "LIGHTS OUT.", "TRUST YOUR WRIST", 2, 1, 45, 17, 75, {DX(3), END}},
  {"SLEEPING CAR", "TOP HAT", "SHH. THE BOSS", "IS SNORING.", 1, 2, 100, 50, 80, {R(3), TX(3), END}},
  {"LAST STOP", "GOLD TICKET", "HURRY! WE ARE", "ALMOST THERE.", 0, 3, 90, 46, 90, {P(4), Z(3), M(3), END}},
  {"DOOR BELL", "SOFT PILLOW", "KNOCK SOFTLY.", "RICH NEIGHBOURS", 1, 2, 70, 32, 85, {KX(4), R(4), END}},
  {"NIGHT OWL", "TINY CACTUS", "WHO WATERS IT?", "WE DO NOW.", 2, 3, 85, 42, 90, {DX(5), M(4), END}},
  {"BLIND DATE", "BIG DIAMOND", "NO LIGHT.", "NO PROBLEM.", 0, 2, 75, 36, 95, {ZX(3), PX(5), END}},
  {"HIGH LIFE", "GOLD TP ROLL", "THEY HAVE A", "GOLDEN TOILET?!", 1, 4, 130, 64, 110, {RX(4), TX(4), K(5), END}},
  {"ONE SMALL STEP", "MOON CHEESE", "IT SMELLS.", "TAKE IT ANYWAY.", 2, 3, 75, 34, 110, {D(6), Z(5), END}},
  {"DARK SIDE", "STAR JAR", "EVEN THE GUARD", "IS A ROBOT.", 0, 4, 170, 88, 120, {PX(7), M(6), TX(5), END}},
  {"ZERO SOUND", "SPACE HELMET", "NEARLY THERE.", "BREATHE.", 1, 4, 125, 62, 130, {RX(5), KX(6), DX(6), END}},
  {"VELVET VAULT", "THE MUSIC BOX", "GRANDMA'S BOX.", "LET'S GO HOME.", 0, 4, 260, 135, 200, {D(7), PX(6), Z(6), M(6), RX(6)}},
};

const uint8_t LOCK_SECS[L_TYPES][MAX_LEVEL] = {     // printed by tools/sim.c
  {11, 18, 20, 22, 33, 34, 52, 56},
  {6, 18, 19, 24, 23, 27, 27, 29},
  {22, 23, 46, 46, 53, 53, 85, 86},
  {17, 24, 25, 34, 35, 43, 45, 54},
  {8, 10, 11, 13, 14, 16, 19, 24},
  {13, 24, 24, 29, 29, 34, 33, 38},
  {10, 11, 22, 22, 28, 41, 41, 42},
};

int heist_locks(const HeistDef *h) {
  int n = 0;
  while (n < MAX_LOCKS && h->lock[n].type < L_TYPES) n++;
  return n;
}

// ---------------------------------------------------------------------------
static void guard_wait(Run *r, bool first) {
  int g = r->guard_level;
  r->guard = G_AWAY;
  r->guard_t = (first ? 9000 : 13000 - g * 700) + rng_n(&r->rng, 9000);
}

static void next_lock(Run *r) {
  LockDef d = r->def[r->mode == M_ENDLESS ? 0 : r->idx];
  bool help = r->tool == TOOL_STETHO;
  // the daily safe: the same codes for everybody, however long the lock before took
  r->lrng.s = (r->mode == M_DAILY ? r->seed ^ (r->idx + 1) * 0x9E3779B9u : rng_next(&r->rng)) | 1;
  for (int i = 0; i < 4; i++) rng_next(&r->lrng);
  lock_init(&r->lock, d.type, d.level, d.dark && !help, &r->lrng);
  if (help) {
    for (int i = 0; i <= MAX_PARTS; i++) r->lock.decoy[i] = -1;
    r->lock.hold_ms = r->lock.hold_ms * 3 / 2 + 80;
  }
  r->lock_clean = true;
  r->state = R_PLAY;
  r->pop_t = 0;
  if (r->guard_level && r->guard_t < 5000) r->guard_t = 5000;   // time to look at the new lock first
}

static void endless_lock(Run *r) {
  int k = r->opened, was = r->def[0].type;
  LockDef *d = &r->def[0];
  do d->type = rng_n(&r->rng, L_TYPES); while (k && d->type == was);
  d->level = ilim(1 + k / 3 + rng_n(&r->rng, 2), 1, MAX_LEVEL);
  d->dark = k >= 6 && rng_n(&r->rng, 100) < ilim(k * 3, 0, 60);
  r->guard_level = ilim((k + 1) / 5, 0, 4);
}

static void start(Run *r, int mode, uint32_t seed) {
  memset(r, 0, sizeof(*r));
  r->mode = mode;
  r->rng.s = r->seed = seed ? seed : 1;
  for (int i = 0; i < 4; i++) rng_next(&r->rng);
  r->max_strikes = 3;
}

void run_heist(Run *r, int heist, int tool, uint32_t seed) {
  const HeistDef *h = &HEIST[heist];
  start(r, M_HEIST, seed);
  r->heist = heist;
  r->tool = tool;
  r->n = heist_locks(h);
  memcpy(r->def, h->lock, sizeof(r->def));
  r->guard_level = h->guard;
  r->time = r->limit = h->secs * 1000;
  r->par = h->par * 1000;
  if (tool == TOOL_SPARE) r->max_strikes++;
  if (tool == TOOL_SMOKE) r->smoke = 2;
  guard_wait(r, true);
  next_lock(r);
}

void run_daily(Run *r, uint32_t day) {
  start(r, M_DAILY, day * 2654435761u ^ 0x5AFE5AFEu);
  r->heist = rng_n(&r->rng, N_HEISTS);             // whose safe it looks like
  r->n = 3;
  uint32_t used = 0;
  int secs = 0;
  for (int i = 0; i < 3; i++) {
    int t;
    do t = rng_n(&r->rng, L_TYPES); while (used >> t & 1);
    used |= 1u << t;
    r->def[i] = (LockDef){t, 3 + i + rng_n(&r->rng, 2), i == 1 && rng_n(&r->rng, 2)};
    secs += LOCK_SECS[t][r->def[i].level - 1];
  }
  r->guard_level = 2;
  r->time = r->limit = secs * 1000;                // twice what an average player needs
  r->par = secs * 550;
  guard_wait(r, true);
  next_lock(r);
}

void run_endless(Run *r, uint32_t seed) {
  start(r, M_ENDLESS, seed);
  r->n = 1;
  r->heist = rng_n(&r->rng, N_HEISTS);
  r->time = r->limit = 60000;
  endless_lock(r);
  guard_wait(r, true);
  next_lock(r);
}

void run_next(Run *r) {
  if (r->mode == M_ENDLESS) {
    endless_lock(r);
    r->heist = (r->heist + 5) % N_HEISTS;
  } else if (r->idx >= r->n) {
    r->state = R_WON;
    return;
  }
  next_lock(r);
}

static void strike(Run *r) {
  r->lock_clean = false;
  if (++r->strikes >= r->max_strikes) r->state = R_CAUGHT;
}

static void after(Run *r, Cues *q) {               // what did the lock say?
  for (int i = 0; i < q->n; i++) if (q->c[i] == C_BAD) { strike(r); break; }
  if (!r->lock.open || r->state != R_PLAY) return;
  r->state = R_POP;
  r->pop_t = 0;
  r->idx++;
  r->opened++;
  if (r->guard != G_AWAY) guard_wait(r, false);
  if (r->mode == M_ENDLESS) {
    r->score += r->def[0].level * 100 + (r->lock_clean ? 50 : 0) + (r->def[0].dark ? 50 : 0);
    // time comes back, but less and less
    int half = LOCK_SECS[r->def[0].type][r->def[0].level - 1], pct = ilim(150 - r->opened * 5, 60, 150);
    r->time = ilim(r->time + half * 5 * pct, 0, 99000);
    if (r->opened % 8 == 0 && r->strikes) r->strikes--;
  }
}

int run_dir(const Run *r, Key k) {
  int d = k == K_DOWN ? 1 : k == K_UP ? -1 : 0;    // DOWN pulls the right side of the dial down: clockwise
  return r->lock.type == L_PINS ? -d : d;          // UP lifts a pin
}

static void seen(Run *r, Cues *q) {
  cue(q, C_SEEN);
  strike(r);
  r->guard = G_LEAVE;
  r->guard_t = r->guard_len = 900;
}

void run_key(Run *r, Key k, Cues *q) {
  if (r->state == R_POP) { if (r->pop_t > 500) run_next(r); return; }
  if (r->state != R_PLAY) return;
  if (r->guard == G_LAMP) { if (r->guard_len - r->guard_t > 450) seen(r, q); return; }
  lock_key(&r->lock, k, &r->lrng, q);
  after(r, q);
}

// Returns true while everybody holds their breath.
static bool guard_tick(Run *r, int ms, Cues *q) {
  if (!r->guard_level) return false;
  if (r->guard == G_AWAY && (r->lock.type == L_LASER || r->lock.stage == ST_SHOW)) return false;
  r->guard_t -= ms;
  switch (r->guard) {
    case G_AWAY:
      if (r->guard_t > 0) break;
      if (r->smoke) { r->smoke--; cue(q, C_SMOKE); guard_wait(r, false); break; }
      r->guard = G_STEPS;
      r->guard_t = r->guard_len = 3300 - r->guard_level * 300;
      r->step_t = 0;
      break;
    case G_STEPS:
      if ((r->step_t -= ms) <= 0) { cue(q, C_STEPS); r->step_t += 300 + r->guard_t / 12; }
      if (r->guard_t > 0) break;
      r->guard = G_LAMP;
      r->guard_t = r->guard_len = 2300 + r->guard_level * 250;
      lock_interrupt(&r->lock);
      cue(q, C_LAMP);
      break;
    case G_LAMP:
      if (r->guard_t <= 0) { r->guard = G_LEAVE; r->guard_t = r->guard_len = 700; cue(q, C_GONE); }
      break;
    case G_LEAVE:
      if (r->guard_t <= 0) guard_wait(r, false);
      break;
  }
  return r->guard == G_LAMP;
}

void run_tick(Run *r, int ms, Cues *q, Drive *d) {
  if (r->state == R_POP) {
    r->pop_t += ms;
    drive_level(d, false);
    d->aim_btn = 0;
    d->acc = 0;
    if (r->pop_t > 1300) run_next(r);
    return;
  }
  if (r->state != R_PLAY) return;
  bool lamp = guard_tick(r, ms, q);
  int steps = 0;
  if (r->lock.type == L_LASER) d->aim_btn = ilim(d->aim_btn + d->btn * ms * 256 / 9, -100 * 256, 100 * 256);
  else if (lock_turns(r->lock.type)) steps = drive_steps(d, ms, lamp);
  if (lamp) {
    if (r->guard_len - r->guard_t < 450) { d->acc = 0; return; }   // a moment to let go
    if (steps) seen(r, q);
    return;
  }
  for (; steps && !r->lock.open; steps -= steps > 0 ? 1 : -1) {
    int hold = lock_turn(&r->lock, steps > 0 ? 1 : -1, &r->lrng, q);
    if (hold) { drive_catch(d, hold); break; }
  }
  lock_tick(&r->lock, ms, drive_aim(d), &r->lrng, q);
  after(r, q);
  if (r->state != R_PLAY) return;
  int run = r->tool == TOOL_CLOCK ? ms * 2 / 3 : ms;
  r->used += run;
  if ((r->time -= run) <= 0) { r->time = 0; r->state = R_LATE; }
}

int run_stars(const Run *r) {
  if (r->state != R_WON) return 0;
  return 1 | (r->strikes == 0 ? 2 : 0) | (r->used <= r->par ? 4 : 0);
}

int run_pay(const Run *r, int old) {
  int now = run_stars(r), pay = r->mode == M_HEIST ? HEIST[r->heist].pay : 80, sum = 0;
  if (!now) return 0;
  if (now & ~old & 1) sum += pay;
  if (now & ~old & 2) sum += pay / 3;
  if (now & ~old & 4) sum += pay / 3;
  return sum ? sum : pay / 5;
}
