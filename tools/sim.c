// Plays the game without a watch: a player with human reactions who only knows
// what a real one knows (cues, and the number on the dial), and a shaking sensor.
//   gcc -O2 -g -fsanitize=address,undefined -Wall -Isrc/c tools/sim.c src/c/lock.c src/c/run.c src/c/drive.c -lm -o /tmp/vsim && /tmp/vsim [runs]
#include <math.h>
#include <stdio.h>
#include "logic.h"
#define FR 33
static uint32_t S = 1;
static double U(void) { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S / 4294967296.0; }
static double N(double m, double s) { return m + s * sqrt(-2 * log(U() + 1e-12)) * cos(6.2831853 * U()); }

enum { MIX, BUTTONS, TILT };
typedef struct { int c, at, pos, pos2, stage; } Heard;
typedef struct {
  double hand, want; int style, skill, casual;            // skill: reaction in ms
  Heard q[64]; int nq;
  int st, dir, target, t, next, cnt, taps, est, last_est, freeze, held, wait_n;
  int seq[16], ns; int kt[16], nk; double gap[16]; int lastg; double iv; int nav_t; int heard_g; int lock_no;
  double aim_est, tempo; int sweep;
} Player;
static int motor;                                 // ms the motor still runs
static int flag_ok;                               // how often did_vibrate tells the truth, percent

static void see(Player *p, int c, int now, const Lock *l) {
  if ((c == C_HIT || c == C_HIT2) && U() < (p->casual ? .09 : .03)) return;                 // did not notice
  if (c == C_DECOY && U() < .04) c = C_HIT;                             // fooled
  if (p->nq < 64) p->q[p->nq++] = (Heard){c, now + (int)fmax(90, N(p->skill, 45)), l->pos, l->pos2, l->stage};
}
static int hear(Player *p, int now, Heard *h) {
  for (int i = 0; i < p->nq; i++) if (p->q[i].at <= now) { *h = p->q[i]; p->q[i] = p->q[--p->nq]; return 1; }
  return 0;
}
static int mod(int v, int n) { v %= n; return v < 0 ? v + n : v; }

static void press(Player *p, Drive *d, int dir) { (void)p; drive_button(d, dir); }
static void turn(Player *p, Drive *d, int dir, int fast) {              // keeps turning
  if (p->style == BUTTONS) { if (d->btn != dir) press(p, d, dir); }
  else p->want = dir * (p->casual ? (fast ? 210 : 125) : fast ? 330 : 150);
}
static void halt(Player *p, Drive *d) { p->want = 0; if (d->btn) press(p, d, 0); }

// one step now and then towards the target; returns 1 when there for a while
static int nav(Player *p, Drive *d, int pos, int target, int n, int now) {
  int diff = n ? mod(target - pos, n) : target - pos;
  if (n && diff > n / 2) diff -= n;
  if (diff == 0) { halt(p, d); if (now - p->nav_t > (p->casual ? 650 : 330)) return 1; return 0; }
  p->nav_t = now;
  if (p->style != TILT) {
    p->want = 0;
    if (d->btn) { if (now > p->next) { press(p, d, 0); p->next = now + 110; } }
    else if (now > p->next) { press(p, d, diff > 0 ? 1 : -1); p->next = now + (p->casual ? 300 : 90); }
  } else p->want = (diff > 0 ? 1 : -1) * (abs(diff) > 4 ? 240 : 105);
  return 0;
}

static void play(Player *p, Run *r, Drive *d, int now, Cues *q) {
  Lock *l = &r->lock; Heard h;
  if (p->lock_no != r->opened) { p->lock_no = r->opened; p->st = 0; }
  if (p->st == 0) {                                                     // a new lock
    p->st = 1; p->dir = 1; p->cnt = 0; p->t = now + 500; p->target = -1; p->nk = 0; p->ns = 0; p->last_est = 99; p->nq = 0; p->iv = 0; p->nav_t = now; p->lastg = 0; p->held = 0; halt(p, d);
  }
  int got = 0, tick_g = 0;
  while (hear(p, now, &h)) {
    if (h.c == C_STEPS && !p->freeze) { if (U() < .97) p->freeze = now + 150; }
    if (h.c == C_BAD || h.c == C_PART) { p->st = 1; p->target = -1; p->nk = 0; p->dir = h.c == C_PART && l->type == L_DIAL ? -p->dir : p->dir; p->t = now + 200; p->last_est = 99; halt(p, d); p->nq = 0; got = 0; p->ns = 0; p->held = 0; break; }
    if (h.c == C_HIT) { got |= 1; p->est = h.pos + (l->type != L_PINS && U() < (l->hold_ms < 250 ? .12 : .03) ? (U() < .5 ? 1 : -1) : 0); }
    if (h.c == C_HIT2) { got |= 2; p->heard_g = h.pos2; }
    if (h.c == C_GEIGER) tick_g = h.at;
    if (h.c == C_KNOCK) { if (p->nk < 16) p->kt[p->nk++] = h.at; }
    if (h.c >= C_LAMP0 && h.c <= C_LAMP2 && h.stage == ST_SHOW) { if (p->ns < 16) p->seq[p->ns++] = U() < (p->casual ? .02 : .008) ? (int)(U() * 3) : h.c - C_LAMP0; }
    if (h.c == C_AGAIN) { p->t = now + 250; p->cnt = 0; p->st = 5; p->tempo = N(1, .15); if (p->tempo < .7) p->tempo = .7; }
  }
  if (p->freeze) {                                                      // the guard: let go and wait
    if (now >= p->freeze) halt(p, d);
    if (r->guard == G_LEAVE || r->guard == G_AWAY) { if (++p->wait_n > 9) { p->freeze = 0; p->wait_n = 0; } }
    if (now >= p->freeze || r->guard == G_LAMP) { if (l->type == L_KNOCK || l->type == L_LAMPS) { p->st = 1; p->ns = 0; p->nk = 0; } return; }
  }
  if (tick_g) { if (p->lastg) p->iv = (tick_g - p->lastg) * N(1, .06); p->lastg = tick_g; p->held++; }
  switch (l->type) {
    case L_DIAL: case L_PINS: {
      if (l->type == L_PINS) p->dir = 1;
      if (now < p->t) return;
      if (p->st == 1) {                                                 // search
        turn(p, d, p->dir, l->type == L_DIAL && l->hold_ms > 250);
        if (l->type == L_PINS && l->pos >= l->n - 1) { p->st = 4; }
        if (got) { p->target = l->type == L_PINS ? p->est : mod(p->est, l->n); p->st = 2; halt(p, d); p->t = now + 120; p->nav_t = now; }
      } else if (p->st == 4) { turn(p, d, -1, 0); if (l->pos <= 0) p->st = 1; if (got) { p->target = p->est; p->st = 2; halt(p, d); p->nav_t = now; } }
      else if (p->st == 2) {
        if (got & 1) p->target = l->type == L_PINS ? p->est : mod(p->est, l->n);
        if (nav(p, d, l->pos, p->target, l->type == L_DIAL ? l->n : 0, now)) { run_key(r, K_SELECT, q); p->st = 3; p->t = now + 700; }
      } else { p->st = 1; }
      return;
    }
    case L_RINGS:
      if (now < p->t) return;
      if (p->st == 1) { turn(p, d, 1, 1); if (got & 1) { p->target = mod(p->est, l->n); p->st = 2; halt(p, d); p->nav_t = now; } }
      else if (p->st == 2) { if (got & 1) p->target = mod(p->est, l->n); if (nav(p, d, l->pos, p->target, l->n, now)) { run_key(r, K_SELECT, q); p->st = 3; p->t = now + 300; p->cnt = 0; } }
      else if (p->st == 3) { turn(p, d, 1, 1); p->cnt += FR; if (got & 2) { p->target = p->heard_g; p->st = 4; halt(p, d); p->nav_t = now; } else if (p->cnt > 14000) { run_key(r, K_SELECT, q); p->st = 1; } }
      else if (p->st == 4) { if (got & 2) p->target = p->heard_g; if (nav(p, d, l->pos2, p->target, l->n, now)) { p->st = 6; p->t = now + 900; } }
      else { run_key(r, K_SELECT, q); p->st = 1; }                        // did not open: from the start
      return;
    case L_HOT:
      if (now < p->t) return;
      if (p->st == 1) { p->held = 0; p->lastg = 0; p->st = 2; halt(p, d); return; }
      if (p->st == 2) {                                                 // stand still and listen
        if (p->held < 2) return;
        int e = 0; while (e < 14 && (geiger_ms(e) + geiger_ms(e + 1)) / 2 < p->iv) e++;
        if (p->held < 3 && e < 2) return;
        if (e <= 1 && p->iv < 185) { run_key(r, K_SELECT, q); p->st = 3; p->t = now + 700; return; }
        if (e > p->last_est || (e == p->last_est && e < 14 && U() < .4)) p->dir = -p->dir;
        p->last_est = e; p->st = 4; p->target = mod(l->pos + p->dir * (e < 1 ? 1 : e >= 14 ? 10 : e), l->n); p->nav_t = now; return;
      }
      if (p->st == 4) { if (nav(p, d, l->pos, p->target, l->n, now)) { p->st = 1; p->t = now; } return; }
      p->st = 1; p->last_est = 99; return;
    case L_LASER: {
      static int hist[8]; static int hi; hist[hi++ & 7] = l->zone;
      double a = drive_aim(d), to;
      if (!l->dark) to = hist[(hi + (p->casual ? 7 : 1)) & 7] + N(0, p->casual ? 9 : 4);                   // 200 ms behind
      else {                                                            // only the pulse tells how far, not which way
        if (l->inside) { to = p->aim_est = a; p->last_est = 99; }
        else {
          if (tick_g && p->iv > 0) {
            int e = 0; while (e < 14 && (geiger_ms(e) + geiger_ms(e + 1)) / 2 < p->iv) e++;
            if (e > p->last_est) p->dir = -p->dir;
            p->last_est = e; p->aim_est = a + p->dir * (e * 6 + 4);
          }
          if (p->aim_est > 95) { p->aim_est = 95; p->dir = -1; } if (p->aim_est < -95) { p->aim_est = -95; p->dir = 1; }
          to = p->aim_est;
        }
      }
      if (p->style == BUTTONS) { double e = to - a; int b = e > 9 ? 1 : e < -9 ? -1 : 0; if (b != d->btn) press(p, d, b); }
      else p->want = to * (d->sens == 1 ? 5.2 : d->sens == 3 ? 2.8 : 3.8);
      return;
    }
    case L_KNOCK:
      if (p->st == 5 && now >= p->t && l->stage == ST_INPUT) {
        run_key(r, K_SELECT, q);
        if (p->cnt + 1 < p->nk) { int g = p->kt[p->cnt + 1] - p->kt[p->cnt]; g = g > 510 ? 700 : 320; p->t = now + (int)(g * p->tempo * N(1, p->casual ? .14 : .09)); p->cnt++; }
        else { p->st = 1; p->nk = 0; }
      }
      return;
    case L_LAMPS:
      if (p->st == 5 && now >= p->t && l->stage == ST_INPUT && p->cnt < p->ns) { run_key(r, p->seq[p->cnt++], q); p->t = now + (p->casual ? 600 : 330) + (int)(U() * 150); if (p->cnt >= p->ns) { p->st = 1; p->ns = 0; } }
      if (l->stage == ST_SHOW && l->idx <= 1 && p->st == 5) { p->st = 1; }
      return;
  }
}

static void sensor(Player *p, Drive *d) {
  p->hand += (p->want - p->hand) * .27;
  double x = p->hand + N(0, 14); bool vib = false;
  if (motor > -45) { x += N(0, 260); vib = motor > 0 && U() * 100 < flag_ok; }
  motor -= FR;
  drive_sample(d, FR, true, (int)x, vib);
}
static void out(Player *p, Drive *d, Cues *q, int now, const Lock *l, int buzz) {
  for (int i = 0; i < q->n; i++) {
    see(p, q->c[i], now, l);
    uint32_t o[6]; int n = buzz ? feel(q->c[i], now, buzz > 1, o) : 0, ms = 0;
    for (int k = 0; k < n; k++) ms += o[k];
    if (ms) { drive_buzzed(d, ms); motor = ms; }
  }
}
static int game(Run *r, Player *p, int buzz, int sens) {
  Drive d; memset(&d, 0, sizeof d); d.sens = sens; motor = -999; int now = 1000;
  while (r->state <= R_POP) {
    Cues q = {0}; now += FR; sensor(p, &d);
    if (r->state == R_PLAY) play(p, r, &d, now, &q); else { p->st = 0; p->freeze = 0; halt(p, &d); p->hand = p->want = 0; }
    run_tick(r, FR, &q, &d); out(p, &d, &q, now, &r->lock, buzz);
    if (now > 3600000) { printf("ENDLESS GAME lock %d level %d\n", r->lock.type, r->lock.level); return -1; }
  }
  return now;
}
static int casual;
static Player new_player(int i) { Player p; memset(&p, 0, sizeof p); p.style = i % 3; p.casual = casual; p.skill = (casual ? 320 : 190) + (int)(U() * 120); return p; }

int main(int argc, char **argv) {
  int runs = argc > 1 ? atoi(argv[1]) : 300, bad = 0;
  static const char *const NAME[] = {"dial", "knock", "hot", "pins", "laser", "lamps", "rings"};
  flag_ok = 70;
  // 1. every code: possible and unmistakable
  for (int t = 0; t < L_TYPES; t++) for (int lv = 1; lv <= MAX_LEVEL; lv++) for (int s = 1; s < 4000; s++) {
    Rng r = {s * 7919u}; Lock l; lock_init(&l, t, lv, 0, &r);
    if (t == L_DIAL) for (int i = 0; i < l.parts; i++) {
      if (l.goal[i] < 0 || l.goal[i] >= l.n || lock_dist(l.goal[i], i ? l.goal[i - 1] : 0, l.n) < 2) bad++;
      for (int k = 0; k < l.decoys; k++) if (l.decoy[k] >= 0 && lock_dist(l.decoy[k], l.goal[i], l.n) < 3) bad++;
    }
    if (t == L_PINS) for (int i = 0; i < l.parts; i++) { if (l.goal[i] < 3 || l.goal[i] > l.n - 2) bad++; if (l.decoy[i] >= 0 && abs(l.decoy[i] - l.goal[i]) < 3) bad++; }
    if (t == L_KNOCK) { int sum = 0; for (int i = 0; i < l.len - 1; i++) sum += l.pat[i]; if (!sum || sum == l.len - 1) bad++; }
    if (t == L_RINGS && (lock_dist(l.pos, l.goal[0], l.n) < 3 || lock_dist(l.pos2 + l.goal[0] - l.pos, l.goal2, l.n) < 3)) bad++;
    if (t == L_LAMPS && l.len > l.parts) bad++;
  }
  printf("codes checked: %d wrong\n", bad);
  // 2. the dial must not run away on its own ticks
  int worst = 0;
  for (int i = 0; i < 400; i++) for (int buzz = 1; buzz < 3; buzz++) {
    flag_ok = i % 4 * 33;
    Rng r = {i + 5u}; Lock l; lock_init(&l, i & 1 ? L_DIAL : L_RINGS, 5, 0, &r); Drive d; memset(&d, 0, sizeof d); d.sens = 1 + i % 3;
    Player p = {0}; int steps = 0; motor = -999; p.want = 300;
    for (int f = 0; f < 400; f++) {
      if (f == 60) p.want = 0;                                          // lets go after two seconds
      Cues q = {0}; sensor(&p, &d);
      for (int s = drive_steps(&d, FR, false); s; s -= s > 0 ? 1 : -1) { lock_turn(&l, s > 0 ? 1 : -1, &r, &q); if (f > 75) steps++; }
      out(&p, &d, &q, f * FR + 1000, &l, buzz);
    }
    if (steps > worst) worst = steps;
  }
  printf("steps after letting go (400 dials, 11 s each, bad vibration flag): at most %d\n", worst);
  flag_ok = 70;
  // 3. each lock on its own: seconds and mistakes
  uint8_t secs[L_TYPES][MAX_LEVEL];
  printf("\nseconds on average (mistakes per lock), no guard, lit | dark\n");
  for (int t = 0; t < L_TYPES; t++) {
    printf("%-6s", NAME[t]);
    for (int dk = 0; dk < 2; dk++) for (int lv = 1; lv <= MAX_LEVEL; lv++) {
      double sum = 0, miss = 0; int n = runs / 2;
      for (int i = 0; i < n; i++) {
        S = i * 991 + lv * 31 + t * 7 + 1; Run r; run_heist(&r, 0, TOOL_NONE, i * 77 + lv + 3); r.n = 1; r.limit = r.time = 3000000; r.max_strikes = 250; r.guard_level = 0;
        r.def[0] = (LockDef){t, lv, dk}; Rng g = {i * 13u + 7}; lock_init(&r.lock, t, lv, dk, &g);
        casual = i & 1; Player p = new_player(i / 2); casual = 0; if (game(&r, &p, 1, 2) < 0) { bad++; break; } sum += r.used; miss += r.strikes;
      }
      if (dk < 1) { int v = (int)(sum / n / 500 + .5); secs[t][lv - 1] = v > 250 ? 250 : v; }
      printf(" %3.0f(%.1f)", sum / n / 1000, miss / n);
      if (lv == MAX_LEVEL && !dk) printf(" |");
    }
    printf("\n");
  }
  printf("\nconst uint8_t LOCK_SECS[L_TYPES][MAX_LEVEL] = {\n");
  for (int t = 0; t < L_TYPES; t++) { printf("  {"); for (int i = 0; i < MAX_LEVEL; i++) printf("%d%s", secs[t][i], i < 7 ? ", " : "},\n"); }
  printf("};\n\n");
  // 4. every heist, with guard, alarm and clock
  printf("heist           won%%  caught late  mean s (limit)  p90  3rd star%%  no alarm%% | buttons tilt  no buzz  spare stetho | CASUAL won%% caught late mean s 3rd%% stetho%%\n");
  for (int h = 0; h < N_HEISTS; h++) {
    int won = 0, c = 0, late = 0, fast = 0, clean = 0, by[3] = {0}, tl[3] = {0}, nb = 0; double sum = 0; static int tm[100000]; int nt = 0;
    for (int i = 0; i < runs; i++) {
      S = i * 7717 + h + 1; Run r; run_heist(&r, h, 0, i * 31 + h * 1009 + 1); Player p = new_player(i);
      if (game(&r, &p, 1 + (i & 1), 1 + i % 3) < 0) bad++;
      int st = run_stars(&r); by[p.style]++;
      if (st) { won++; tl[p.style]++; sum += r.used; tm[nt++] = r.used; fast += st >> 2 & 1; clean += st >> 1 & 1; } else if (r.state == R_CAUGHT) c++; else late++;
      S = i * 7717 + h + 1; run_heist(&r, h, 0, i * 31 + h * 1009 + 1); p = new_player(i); game(&r, &p, 0, 2); nb += run_stars(&r) > 0;
    }
    int tool[2] = {0};
    for (int k = 0; k < 2; k++) for (int i = 0; i < runs; i++) { S = i * 7717 + h + 9; Run r; run_heist(&r, h, k ? TOOL_STETHO : TOOL_SPARE, i * 31 + h * 1009 + 1); Player p = new_player(i); game(&r, &p, 1, 2); tool[k] += run_stars(&r) > 0; }
    for (int a = 0; a < nt; a++) for (int b = a + 1; b < nt; b++) if (tm[b] < tm[a]) { int x = tm[a]; tm[a] = tm[b]; tm[b] = x; }
    if (!won) bad++;
    casual = 1; int cw = 0, cc = 0, cl = 0, cf = 0, cs = 0; double cm = 0;
    for (int i = 0; i < runs; i++) { S = i * 7717 + h + 5; Run r; run_heist(&r, h, 0, i * 31 + h * 1009 + 1); Player p = new_player(i); game(&r, &p, 1, 2); int st = run_stars(&r); if (st) { cw++; cm += r.used; cf += st >> 2; } else if (r.state == R_CAUGHT) cc++; else cl++;
      S = i * 7717 + h + 5; run_heist(&r, h, TOOL_STETHO, i * 31 + h * 1009 + 1); p = new_player(i); game(&r, &p, 1, 2); cs += run_stars(&r) > 0; }
    casual = 0;
    printf("%2d %-14s %3d  %3d  %3d    %5.0f (%3d, par %3d) %4d  %4d  %4d | %3d %3d  %3d  %3d %3d", h + 1, HEIST[h].name, won * 100 / runs, c * 100 / runs, late * 100 / runs, nt ? sum / nt / 1000 : 0, HEIST[h].secs, HEIST[h].par, nt ? tm[nt * 9 / 10] / 1000 : 0,
           fast * 100 / runs, clean * 100 / runs, tl[1] * 100 / (by[1] ? by[1] : 1), tl[2] * 100 / (by[2] ? by[2] : 1), nb * 100 / runs, tool[0] * 100 / runs, tool[1] * 100 / runs);
    printf(" | %3d %3d %3d %5.0f %3d %3d\n", cw * 100 / runs, cc * 100 / runs, cl * 100 / runs, cw ? cm / cw / 1000 : 0, cf * 100 / runs, cs * 100 / runs);
  }
  // 5. daily: same day, same safe; and it can be won
  int same = 1, dw = 0, none = 0; int kinds[L_TYPES] = {0};
  for (int day = 20800; day < 20800 + 366; day++) {
    Run a, b; run_daily(&a, day); rand(); run_daily(&b, day);
    if (memcmp(a.def, b.def, sizeof a.def) || memcmp(&a.lock, &b.lock, sizeof a.lock) || a.time != b.time) same = 0;
    for (int i = 0; i < 3; i++) kinds[a.def[i].type]++;
    int w = 0; for (int i = 0; i < 6; i++) { S = i * 7 + day; run_daily(&a, day); Player p = new_player(i); if (game(&a, &p, 1, 2) < 0) bad++; w += run_stars(&a) > 0; }
    dw += w; none += !w;
  }
  printf("\ndaily safe: %s for one date, opened by %d%% (366 days x 6 players), %d days by nobody; locks", same ? "the same" : "DIFFERENT", dw * 100 / 366 / 6, none);
  for (int t = 0; t < L_TYPES; t++) printf(" %s %d", NAME[t], kinds[t]);
  if (!same) bad++;
  // 6. endless
  double all = 0, sc = 0; int most = 0, hist[8] = {0};
  for (int i = 0; i < runs; i++) { S = i * 5 + 3; Run r; run_endless(&r, i + 11); Player p = new_player(i); if (game(&r, &p, 1, 2) < 0) bad++; all += r.opened; sc += r.score; if (r.opened > most) most = r.opened; hist[ilim(r.opened / 5, 0, 7)]++; }
  printf("\nendless: %.1f locks on average, best %d, %.0f points; per 5 locks:", all / runs, most, sc / runs);
  for (int i = 0; i < 8; i++) printf(" %d", hist[i]);
  printf("\n%s\n", bad ? "PROBLEMS FOUND" : "all good");
  return bad != 0;
}
