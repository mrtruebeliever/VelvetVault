#include "logic.h"

uint32_t rng_next(Rng *r) {
  uint32_t x = r->s ? r->s : 0x9E3779B9u;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  r->s = x;
  return x * 0x2545F491u;
}
int rng_n(Rng *r, int n) { return n > 1 ? (int)((rng_next(r) >> 8) % (uint32_t)n) : 0; }
int ilim(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// Bhaskara's approximation, good to 0.2 percent
int isin(int deg, int amp) {
  deg %= 360;
  if (deg < 0) deg += 360;
  int neg = deg >= 180;
  if (neg) deg -= 180;
  int32_t p = deg * (180 - deg);
  int32_t v = 4 * p * amp / (40500 - p);
  return neg ? -v : v;
}

void cue(Cues *q, Cue c) { if (q->n < sizeof(q->c)) q->c[q->n++] = c; }

static int mod(int v, int n) { v %= n; return v < 0 ? v + n : v; }
int lock_dist(int a, int b, int n) { int d = mod(a - b, n); return d > n / 2 ? n - d : d; }
bool lock_turns(int type) { return type == L_DIAL || type == L_HOT || type == L_PINS || type == L_RINGS; }

// Closer = faster. Neighbouring distances differ by a third, which a wrist can tell apart.
int geiger_ms(int d) {
  static const int16_t T[] = {120, 170, 240, 330, 430, 540, 650, 760, 870, 980, 1080, 1180, 1280, 1380, 1480};
  return T[ilim(d, 0, 14)];
}

int lock_dir(const Lock *l) { return l->type == L_DIAL ? (l->part & 1 ? -1 : 1) : 0; }

// ---------------------------------------------------------------------------
// Setting up. The rules here keep every code possible and unmistakable.
// ---------------------------------------------------------------------------
static const uint8_t DIAL_N[MAX_LEVEL] = {20, 24, 30, 30, 36, 40, 40, 40};
static const uint8_t DIAL_P[MAX_LEVEL] = {2, 3, 3, 3, 3, 3, 4, 4};
static const uint8_t DIAL_D[MAX_LEVEL] = {0, 0, 0, 1, 2, 2, 3, 3};
static const int16_t CATCH[MAX_LEVEL] = {600, 480, 380, 300, 240, 190, 140, 100};
static const uint8_t PIN_P[MAX_LEVEL] = {3, 4, 4, 5, 5, 6, 6, 7};
static const uint8_t PIN_N[MAX_LEVEL] = {11, 12, 13, 14, 15, 16, 17, 18};

static void place_decoys(Lock *l, Rng *r) {
  for (int i = 0; i < l->decoys; i++) {
    for (int tries = 0; ; tries++) {
      int p = rng_n(r, l->n);
      bool ok = true;
      for (int g = 0; g < l->parts; g++) if (lock_dist(p, l->goal[g], l->n) < 3) ok = false;
      for (int k = 0; k < i; k++) if (l->decoy[k] >= 0 && lock_dist(p, l->decoy[k], l->n) < 2) ok = false;
      if (ok) { l->decoy[i] = p; break; }
      if (tries > 200) { l->decoy[i] = -1; break; }
    }
  }
}

static void new_rings(Lock *l, Rng *r) {
  // Turning the outer ring takes the inner one along, so the inner one must
  // still be clearly off once the outer one is right.
  int far = l->n / 5;
  l->goal[l->part] = mod(l->pos + far + rng_n(r, l->n - 2 * far + 1), l->n);
  int carried = l->pos2 + l->goal[l->part] - l->pos;
  l->goal2 = mod(carried + far + rng_n(r, l->n - 2 * far + 1), l->n);
  l->active = 0;
  l->dwell = 0;
}

static void new_rhythm(Lock *l, Rng *r) {
  // 0 = short gap, 1 = long gap; both must be there, or any steady knocking would do
  int gaps = l->len - 1, longs;
  do {
    longs = 0;
    for (int i = 0; i < gaps; i++) longs += l->pat[i] = rng_n(r, 5) < 2;
  } while (longs == 0 || longs == gaps);
}

void lock_init(Lock *l, int type, int level, bool dark, Rng *r) {
  memset(l, 0, sizeof(*l));
  int k = ilim(level, 1, MAX_LEVEL) - 1;
  l->type = type;
  l->level = k + 1;
  l->dark = dark;
  l->fresh = true;
  l->parts = 1;
  l->lit = -1;
  l->hold_ms = CATCH[k];
  for (int i = 0; i <= MAX_PARTS; i++) l->decoy[i] = -1;
  switch (type) {
    case L_DIAL: {
      l->n = DIAL_N[k];
      l->parts = DIAL_P[k];
      l->tol = k < 6;
      l->decoys = DIAL_D[k];
      int from = 0;
      for (int i = 0; i < l->parts; i++) {
        // the way to turn is at least a fifth and never a whole round
        int way = l->n / 5 + rng_n(r, l->n * 7 / 10);
        from = l->goal[i] = mod(from + (i & 1 ? -way : way), l->n);
      }
      place_decoys(l, r);
      break;
    }
    case L_HOT: {
      l->n = 28 + 2 * k;
      l->parts = k < 2 ? 1 : k < 6 ? 2 : 3;
      l->tol = 1;
      l->hold_ms = 0;
      l->t = 600;
      int from = 0;
      for (int i = 0; i < l->parts; i++) from = l->goal[i] = mod(from + l->n / 4 + rng_n(r, l->n / 2 + 1), l->n);
      break;
    }
    case L_PINS: {
      l->n = PIN_N[k];
      l->parts = PIN_P[k];
      l->tol = k < 5;
      for (int i = 0; i < l->parts; i++) {
        do l->goal[i] = 4 + rng_n(r, l->n - 5); while (i && abs(l->goal[i] - l->goal[i - 1]) < 2);
        if (k >= 3) {
          for (int tries = 0; tries < 60; tries++) {
            int p = 2 + rng_n(r, l->n - 3);
            if (abs(p - l->goal[i]) >= 3) { l->decoy[i] = p; break; }
          }
        }
      }
      break;
    }
    case L_RINGS:
      l->n = 24 + 2 * (k / 2);
      l->parts = k < 2 ? 1 : k < 5 ? 2 : 3;
      l->pos2 = l->n / 3;
      new_rings(l, r);
      break;
    case L_KNOCK:
      l->len = ilim(3 + (k + 1) / 2, 3, 7);
      l->parts = k < 1 ? 1 : 2;
      l->slot_ms = 330;
      new_rhythm(l, r);
      break;
    case L_LAMPS:
      l->parts = ilim(3 + (k + 1) / 2, 3, 7);     // the last row is this long
      l->part = l->parts > 4 ? l->parts - 3 : 1;  // the first one is part + 1
      l->len = l->part + 1;
      l->slot_ms = 560 - 30 * k;
      for (int i = 0; i < l->parts; i++) {
        do l->pat[i] = rng_n(r, 3); while (i > 1 && l->pat[i] == l->pat[i - 1] && l->pat[i] == l->pat[i - 2]);
      }
      if (l->pat[0] == l->pat[1]) l->pat[1] = (l->pat[0] + 1 + rng_n(r, 2)) % 3;
      break;
    default:
      l->half = 25 - 2 * k + (dark ? 8 : 0);
      l->need = 4000 + 700 * k;
      l->t = rng_n(r, 20000);
      l->tol = rng_n(r, 2);
      break;
  }
}

// ---------------------------------------------------------------------------
static void part_done(Lock *l, Rng *r, Cues *q) {
  l->found = false;
  if (++l->part >= l->parts) { l->open = true; cue(q, C_OPEN); return; }
  cue(q, C_PART);
  if (l->type == L_PINS) l->pos = 0;
  if (l->type == L_RINGS) new_rings(l, r);
  if (l->type == L_HOT) l->t = 700;
  l->idle = 0;
}

int lock_turn(Lock *l, int dir, Rng *r, Cues *q) {
  (void)r;
  if (l->open) return 0;
  l->idle = 0;
  l->fresh = false;
  switch (l->type) {
    case L_DIAL:
      l->pos = mod(l->pos + dir, l->n);
      l->turned += dir;
      if (l->pos == l->goal[l->part] && (dir == lock_dir(l) || l->found)) {
        l->found = true;
        cue(q, C_HIT);
        return l->hold_ms;
      }
      for (int i = 0; i < l->decoys; i++) if (l->pos == l->decoy[i]) { cue(q, C_DECOY); return 0; }
      cue(q, C_TICK);
      return 0;
    case L_HOT: {
      l->pos = mod(l->pos + dir, l->n);
      l->turned += dir;
      int d = lock_dist(l->pos, l->goal[l->part], l->n), g = geiger_ms(d);
      if (l->t > g) l->t = g;
      if (d == 0 && l->level <= 2) { l->found = true; cue(q, C_HIT); return 200; }
      return 0;
    }
    case L_PINS: {
      int p = ilim(l->pos + dir, 0, l->n - 1);
      if (p == l->pos) return 0;
      l->pos = p;
      l->turned += dir;
      if (p == l->goal[l->part]) { l->found = true; cue(q, C_HIT); return l->hold_ms; }
      cue(q, p == l->decoy[l->part] ? C_DECOY : C_TICK);
      return 0;
    }
    case L_RINGS: {
      bool hit = false;
      l->dwell = 0;
      l->pos2 = mod(l->pos2 + dir, l->n);
      l->turned2 += dir;
      if (!l->active) {
        l->pos = mod(l->pos + dir, l->n);
        l->turned += dir;
        if (l->pos == l->goal[l->part]) { cue(q, C_HIT); hit = true; }
      }
      if (l->pos2 == l->goal2) { cue(q, C_HIT2); hit = hit || l->active; }
      if (!hit) cue(q, C_TICK);
      return hit ? l->hold_ms : 0;
    }
    default: return 0;
  }
}

static void rhythm_judge(Lock *l, Rng *r, Cues *q) {
  int gaps = l->len - 1, sum = 0, want = 0;
  for (int i = 0; i < gaps; i++) { sum += l->gap[i]; want += l->pat[i] ? 700 : 320; }
  // the player's own tempo counts, from much faster to much slower
  int tempo = ilim(sum * 256 / want, 150, 440), split = 485 * tempo / 256;
  bool ok = true;
  for (int i = 0; i < gaps; i++) if ((l->gap[i] > split) != (l->pat[i] != 0)) ok = false;
  l->stage = ST_WAIT;
  l->t = 900;
  l->idx = 0;
  if (!ok) { cue(q, C_BAD); return; }
  l->part++;
  if (l->part >= l->parts) { l->open = true; cue(q, C_OPEN); return; }
  if (l->len < 7 && l->level > 2) l->len++;
  new_rhythm(l, r);
  cue(q, C_PART);
}

void lock_key(Lock *l, Key k, Rng *r, Cues *q) {
  if (l->open) return;
  l->fresh = false;
  switch (l->type) {
    case L_DIAL: case L_HOT: case L_PINS: {
      if (k != K_SELECT) return;
      int g = l->goal[l->part];
      int d = l->type == L_PINS ? abs(l->pos - g) : lock_dist(l->pos, g, l->n);
      if (d <= l->tol) { part_done(l, r, q); return; }
      cue(q, C_BAD);
      if (l->type == L_PINS) { l->pos = 0; l->found = false; }
      return;
    }
    case L_RINGS:
      if (k == K_SELECT) { l->active ^= 1; cue(q, C_TAP); }
      return;
    case L_KNOCK:
      if (k != K_SELECT) { l->stage = ST_WAIT; l->t = 250; l->idx = 0; return; }  // once more, please
      if (l->stage != ST_INPUT) return;
      cue(q, C_TAP);
      l->lit = 1;
      l->lit_t = 110;
      if (l->idx) l->gap[l->idx - 1] = ilim(l->idle, 0, 5000);
      l->idle = 0;
      if (++l->idx >= l->len) rhythm_judge(l, r, q);
      return;
    case L_LAMPS:
      if (l->stage != ST_INPUT) return;
      l->lit = k;
      l->lit_t = 200;
      l->idle = 0;
      if (l->pat[l->idx] != k) { cue(q, C_BAD); l->stage = ST_WAIT; l->t = 1100; l->idx = 0; return; }
      cue(q, C_LAMP0 + k);
      if (++l->idx < l->len) return;
      l->idx = 0;
      l->stage = ST_WAIT;
      l->t = 900;
      if (l->len >= l->parts) { l->open = true; cue(q, C_OPEN); return; }
      l->len++;
      l->part++;
      cue(q, C_PART);
      return;
    default: return;
  }
}

void lock_interrupt(Lock *l) {
  if (l->type != L_KNOCK && l->type != L_LAMPS) return;
  l->stage = ST_WAIT;
  l->t = 700;
  l->idx = 0;
  l->lit = -1;
}

void lock_tick(Lock *l, int ms, int aim, Rng *r, Cues *q) {
  (void)r;
  if (l->open) return;
  l->idle += ms;
  if (l->lit >= 0 && (l->lit_t -= ms) <= 0) l->lit = -1;
  switch (l->type) {
    case L_HOT:
      if ((l->t -= ms) <= 0) {
        cue(q, C_GEIGER);
        l->lit = 1;
        l->lit_t = 70;
        l->t += geiger_ms(lock_dist(l->pos, l->goal[l->part], l->n));
        if (l->t < 20) l->t = 20;
      }
      break;
    case L_PINS:   // from level 5 a spring pushes the pin back
      if (l->level >= 5 && l->pos > 0 && l->idle > 1500) {
        l->idle -= 450;
        l->pos--;
        l->turned--;
        cue(q, l->pos == l->goal[l->part] ? C_HIT : C_TICK);
      }
      break;
    case L_RINGS:
      if (l->pos == l->goal[l->part] && l->pos2 == l->goal2) {
        if ((l->dwell += ms) > 260) part_done(l, r, q);
      }
      break;
    case L_KNOCK:
    case L_LAMPS:
      if (l->stage == ST_WAIT) {
        if ((l->t -= ms) <= 0) { l->stage = ST_SHOW; l->idx = 0; l->t = 0; }
      } else if (l->stage == ST_SHOW) {
        if ((l->t -= ms) <= 0) {
          if (l->idx >= l->len) { l->stage = ST_INPUT; l->idx = 0; l->idle = 0; l->lit = -1; cue(q, C_AGAIN); break; }
          bool knock = l->type == L_KNOCK;
          l->lit = knock ? 1 : l->pat[l->idx];
          l->lit_t = knock ? 110 : l->slot_ms * 6 / 10;
          cue(q, knock ? C_KNOCK : (Cue)(C_LAMP0 + l->pat[l->idx]));
          l->t += !knock ? l->slot_ms : l->idx < l->len - 1 && l->pat[l->idx] ? 700 : 320;
          l->idx++;
        }
      } else if (l->idle > (l->idx ? 2600 : 7000)) {   // fell asleep: show it again, no harm done
        l->stage = ST_WAIT;
        l->t = 300;
        l->idx = 0;
      }
      break;
    case L_LASER: {
      l->t += l->dark ? ms / 2 : ms;                // blind: slower and wider
      l->aim = ilim(aim, -100, 100);
      int k = l->level - 1, a = l->t / (52 - 3 * k), b = l->t / (31 - 2 * k);
      l->zone = isin(a, 48) + isin(l->tol ? b : -b, k < 2 ? 8 : 24);
      int d = abs(l->aim - l->zone);
      bool in = d <= (l->inside ? l->half + 3 : l->half);
      if (in != l->inside) { l->inside = in; cue(q, in ? C_IN : C_OUT); l->idle = 0; }
      int32_t was = l->charge * 8 / l->need;
      l->charge += in ? ms : -ms / 3;
      if (l->charge < 0) l->charge = 0;
      if (l->charge >= l->need) { l->open = true; cue(q, C_OPEN); return; }
      if (l->charge * 8 / l->need > was) cue(q, C_CHARGE);
      // off target the same hot-and-cold pulse tells how far
      if (!in && l->idle > geiger_ms((d - l->half) / 6 + 1)) { l->idle = 0; cue(q, C_GEIGER); l->lit = 1; l->lit_t = 70; }
      break;
    }
    default: break;
  }
}
