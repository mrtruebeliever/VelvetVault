#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

// Everything that decides how the game plays, without a single Pebble call, so
// that tools/sim.c can play thousands of heists on a computer.
//   lock.c   the seven locks        drive.c  tilt and buttons to steps of the dial
//   run.c    one break-in: the locks in a row, clock, alarm, guard, stars

typedef struct { uint32_t s; } Rng;               // own generator: the daily safe is the same on every watch
uint32_t rng_next(Rng *r);
int rng_n(Rng *r, int n);                         // 0..n-1
int isin(int deg, int amp);                       // amp * sin(deg)
int ilim(int v, int lo, int hi);

// ---- what the player hears, feels or sees ----------------------------------
typedef enum {
  C_TICK, C_DECOY, C_HIT, C_HIT2, C_GEIGER, C_KNOCK, C_TAP, C_LAMP0, C_LAMP1, C_LAMP2, C_IN, C_OUT, C_CHARGE,
  C_PART, C_BAD, C_AGAIN, C_OPEN, C_STEPS, C_LAMP, C_GONE, C_SEEN, C_SMOKE, C_COUNT
} Cue;
typedef struct { uint8_t n; uint8_t c[12]; } Cues;
void cue(Cues *q, Cue c);

// ---- locks -----------------------------------------------------------------
typedef enum { L_DIAL, L_KNOCK, L_HOT, L_PINS, L_LASER, L_LAMPS, L_RINGS, L_TYPES } LockType;
typedef enum { K_UP, K_SELECT, K_DOWN } Key;
typedef enum { ST_WAIT, ST_SHOW, ST_INPUT } Stage;
#define MAX_PARTS 7
#define MAX_LEVEL 8

typedef struct {
  uint8_t type, level;
  bool dark, open, fresh;
  uint8_t part, parts, tol, decoys;
  int16_t n, pos, goal[MAX_PARTS + 1], decoy[MAX_PARTS + 1];
  int32_t turned, turned2;                        // all steps so far, for drawing
  int16_t hold_ms;                                // the dial catches this long on the right spot
  bool found;
  int32_t t, idle;
  // knock and lamps
  uint8_t stage, idx, len;
  uint8_t pat[10];
  int16_t gap[10], slot_ms;
  int8_t lit;                                     // lamp that is on, or a knock just now
  int16_t lit_t;
  // laser
  int16_t aim, zone, half;
  int32_t charge, need;
  bool inside;
  // rings
  int16_t pos2, goal2;
  uint8_t active;
  int16_t dwell;
} Lock;

void lock_init(Lock *l, int type, int level, bool dark, Rng *r);
int lock_turn(Lock *l, int dir, Rng *r, Cues *q); // one step, +1 = clockwise; returns ms the dial catches
void lock_key(Lock *l, Key k, Rng *r, Cues *q);
void lock_tick(Lock *l, int ms, int aim, Rng *r, Cues *q);
void lock_interrupt(Lock *l);                     // the guard came by: forget a half finished rhythm
int lock_dist(int a, int b, int n);               // distance on a ring
int lock_dir(const Lock *l);                      // direction the dial wants now, 0 = either
bool lock_turns(int type);                        // is there something to turn?
int geiger_ms(int dist);

// ---- tilt and buttons ------------------------------------------------------
typedef struct {
  int32_t ax, level;                              // mg * 16
  int32_t block, stale, acc, hold, btn_ms;
  int8_t btn, tap;                                // tap: a press that has not made its step yet
  bool tilting;
  int32_t aim_btn;
  int32_t speed;                                  // steps per second * 256
  uint8_t sens;                                   // 0 off .. 3 strong
} Drive;
void drive_reset(Drive *d);
void drive_sample(Drive *d, int ms, bool ok, int x_mg, bool vibrated);
void drive_level(Drive *d, bool hard);            // how the watch is held now is level
int drive_tilt(const Drive *d);                   // mg from level, 0 when there is no fresh sample
int drive_aim(const Drive *d);                    // the same as a position, -100..100, the buttons move it too
int drive_steps(Drive *d, int ms, bool still);    // steps to turn now; still = guard: only a clear move counts
void drive_button(Drive *d, int dir);             // 0 = released
void drive_buzzed(Drive *d, int ms);              // the motor runs this long: ignore the sensor
void drive_catch(Drive *d, int ms);               // detent

// What the motor does for a cue: on, off, on, .. in ms. Returns the number of
// parts, 0 = nothing now (ticks are thinned out so the sensor gets quiet moments).
int feel(Cue c, uint32_t now, int strong, uint32_t out[6]);

// ---- a break-in ------------------------------------------------------------
#define N_HEISTS 24
#define N_PLACES 6
#define MAX_LOCKS 5
typedef struct { uint8_t type, level, dark; } LockDef;
typedef struct {
  const char *name, *loot, *line1, *line2;
  uint8_t who, guard;
  uint16_t secs, par, pay;
  LockDef lock[MAX_LOCKS];
} HeistDef;
extern const HeistDef HEIST[N_HEISTS];
extern const uint8_t LOCK_SECS[L_TYPES][MAX_LEVEL];   // what tools/sim.c needs on average, in half seconds
int heist_locks(const HeistDef *h);

typedef enum { TOOL_NONE, TOOL_STETHO, TOOL_CLOCK, TOOL_SMOKE, TOOL_SPARE, N_TOOLS } Tool;
typedef enum { M_HEIST, M_DAILY, M_ENDLESS } Mode;
typedef enum { G_AWAY, G_STEPS, G_LAMP, G_LEAVE } Guard;
typedef enum { R_PLAY, R_POP, R_WON, R_CAUGHT, R_LATE } RunState;

typedef struct {
  uint8_t mode, heist, tool, state, n, idx, strikes, max_strikes, guard, guard_level, smoke;
  LockDef def[MAX_LOCKS];
  Lock lock;
  Rng rng, lrng;                                  // lrng: only for the locks, so the guard cannot change a code
  uint32_t seed;
  int32_t time, limit, par, used;                 // ms left, ms at the start, ms for the third star
  int32_t guard_t, guard_len, step_t, pop_t;
  int32_t score;
  uint16_t opened;
  bool lock_clean;
} Run;

void run_heist(Run *r, int heist, int tool, uint32_t seed);
void run_daily(Run *r, uint32_t day);             // days since 1970
void run_endless(Run *r, uint32_t seed);
void run_tick(Run *r, int ms, Cues *q, Drive *d);
void run_key(Run *r, Key k, Cues *q);
int run_dir(const Run *r, Key k);                 // the way UP and DOWN turn
void run_next(Run *r);                            // after the cut-in: the next lock
int run_stars(const Run *r);                      // bits: 1 open, 2 no alarm, 4 in time
int run_pay(const Run *r, int old_stars);
