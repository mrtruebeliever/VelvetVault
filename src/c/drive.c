#include "logic.h"

// From tilt and buttons to steps of the dial, and from cues to the motor.
//
// The motor shakes the accelerometer. Every tick could therefore turn the dial
// a bit further, which ticks again, and so on. Three things stop that:
//   1. samples during a buzz and SETTLE_MS after it are ignored (did_vibrate too);
//   2. ticks are thinned out (TICK_GAP) so there are always quiet moments;
//   3. without a quiet sample for STALE_MS the tilt fades to nothing: the dial stops.

#define SETTLE_MS 35      // the case keeps shaking a little after the motor stops
#define STALE_MS 200
#define DEAD_ON 75        // mg: tilt that starts to turn the dial ..
#define DEAD_OFF 50       // .. and below this it stands still again
#define DEAD_GUARD 170    // with the lamp on the safe, a small wobble is forgiven
#define TICK_GAP 95       // ms between two ticks of the motor

void drive_reset(Drive *d) {
  uint8_t sens = d->sens;
  int32_t ax = d->ax, level = d->level;
  memset(d, 0, sizeof(*d));
  d->sens = sens;
  d->ax = ax;
  d->level = level;
}

void drive_sample(Drive *d, int ms, bool ok, int x_mg, bool vibrated) {
  if (d->block > 0) {
    d->block -= ms;
    ok = false;
  }
  if (!ok || vibrated) { d->stale += ms; return; }
  d->stale = 0;
  int part = ilim(ms * 256 / 90, 16, 200);        // smooths over about 90 ms
  d->ax += (ilim(x_mg, -1200, 1200) * 16 - d->ax) * part / 256;
}

void drive_level(Drive *d, bool hard) {
  // Between two locks only small corrections: somebody may still be tilting.
  if (hard || abs(d->ax - d->level) < 220 * 16) d->level += hard ? d->ax - d->level : (d->ax - d->level) / 6;
}

int drive_tilt(const Drive *d) {
  if (!d->sens) return 0;
  int t = (d->ax - d->level) / 16;
  if (d->stale > STALE_MS) t = t * ilim(STALE_MS * 2 - d->stale, 0, STALE_MS) / STALE_MS;
  return t;
}

int drive_aim(const Drive *d) {
  int t = d->sens ? (d->ax - d->level) / 16 : 0;
  static const int16_t FULL[4] = {400, 520, 380, 280};
  return ilim(t * 100 / FULL[d->sens & 3] + d->aim_btn / 256, -100, 100);
}

void drive_button(Drive *d, int dir) {
  if (dir && dir != d->btn) { d->acc = dir * 256; d->tap = dir; }   // the press itself is one step
  d->btn = dir;
  d->btn_ms = 0;
}

void drive_buzzed(Drive *d, int ms) { if (d->block < ms + SETTLE_MS) d->block = ms + SETTLE_MS; }
void drive_catch(Drive *d, int ms) {
  if (ms <= 0) return;
  d->hold = ms;
  d->acc = 0;
  d->speed = 0;
  if (d->btn) d->btn_ms = 0;
}

int drive_steps(Drive *d, int ms, bool still) {
  static const int16_t GAIN[4] = {0, 180, 256, 360};
  if (d->hold > 0) { d->hold -= ms; d->acc = d->tap = 0; return 0; }
  int want = 0;                                    // steps per second * 256
  if (d->btn) {
    d->btn_ms += ms;
    if (d->btn_ms > 330) want = d->btn * ilim(5 * 256 + (d->btn_ms - 330) * 256 / 95, 0, 19 * 256);
  } else {
    int t = drive_tilt(d), dead = still ? DEAD_GUARD : d->tilting ? DEAD_OFF : DEAD_ON;
    d->tilting = abs(t) > dead;
    if (d->tilting) {
      // nearly level = a step now and then, a clear tilt = fast
      int32_t over = ilim((abs(t) - DEAD_OFF) * GAIN[d->sens & 3] / 256, 0, 450);
      want = 256 * 3 / 2 + over * 256 / 34 + over * over / 40;
      if (want > 24 * 256) want = 24 * 256;
      if (t < 0) want = -want;
    }
  }
  int up = ms * 90 * 256 / 1000;                   // gathers speed, but stops at once
  if (want == 0 || (want > 0) != (d->speed > 0) || abs(want) < abs(d->speed)) d->speed = want == 0 ? 0 : ilim(want, -3 * 256, 3 * 256);
  if (abs(want) > abs(d->speed)) d->speed += ilim(want - d->speed, -up, up);
  else d->speed = want;
  if (!d->btn && !want) d->acc = d->tap * 256;       // also when it was let go again at once
  d->tap = 0;
  d->acc += d->speed * ms / 1000;
  int steps = d->acc / 256;
  d->acc -= steps * 256;
  return ilim(steps, -3, 3);
}

// ---------------------------------------------------------------------------
// The motor. A tick is as short as it can be; the right spot is a long double.
// ---------------------------------------------------------------------------
int feel(Cue c, uint32_t now, int strong, uint32_t out[6]) {
  static uint32_t last, busy;
  static const uint8_t P[C_COUNT][6] = {
    [C_TICK] = {12},      [C_DECOY] = {26},          [C_HIT] = {45, 55, 80},   [C_HIT2] = {25, 45, 25, 45, 25},
    [C_GEIGER] = {20},    [C_KNOCK] = {55},          [C_TAP] = {20},
    [C_LAMP0] = {40},     [C_LAMP1] = {40, 60, 40},  [C_LAMP2] = {40, 60, 40, 60, 40},
    [C_IN] = {40},        [C_OUT] = {18, 40, 18},    [C_CHARGE] = {0},
    [C_PART] = {60, 60, 60}, [C_BAD] = {240},        [C_AGAIN] = {0},          [C_OPEN] = {60, 60, 60, 60, 180},
    [C_STEPS] = {30, 60, 30}, [C_LAMP] = {100},      [C_GONE] = {0},           [C_SEEN] = {250, 80, 250}, [C_SMOKE] = {40, 40, 40},
  };
  const uint8_t *p = P[c];
  if (!p[0]) return 0;
  bool small = c == C_TICK || c == C_GEIGER || c == C_STEPS;
  if (small && ((int32_t)(busy - now) > 0 || (c == C_TICK && now - last < TICK_GAP))) return 0;
  int n = 0, all = 0;
  for (; n < 6 && p[n]; n++) {
    out[n] = n & 1 ? p[n] : strong ? p[n] * 3 / 2 + 6 : p[n];
    all += out[n];
  }
  last = now;
  busy = now + all + (small ? 10 : 40);
  return n;
}
