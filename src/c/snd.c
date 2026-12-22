#include "snd.h"

// Pitches stay at A4 (69) and up: a watch speaker barely moves air below
// about 400 Hz. GAME_MUTE=1 pebble build never touches the speaker, for the
// emulator, which has none. The Round 2 has none either.

uint8_t g_volume = 2;
uint8_t g_vibes = 1;

#define SI SpeakerWaveformSine
#define SQ SpeakerWaveformSquare
#define TR SpeakerWaveformTriangle
#define SW SpeakerWaveformSawtooth
#define A(name, ...) static const SpeakerNote name[] = {__VA_ARGS__}
#define REST(ms) {0, SI, ms, 0, 0}

// {midi note, waveform, ms, velocity 0-127 (0 = rest), 0}
A(MENU, {84, TR, 25, 70, 0}, {91, TR, 30, 60, 0});
A(OK, {79, TR, 45, 80, 0}, {84, TR, 45, 80, 0}, {91, TR, 90, 80, 0});
A(BUY, {91, SQ, 40, 60, 0}, {96, SQ, 40, 60, 0}, {103, SQ, 130, 60, 0});
A(NO, {74, TR, 90, 80, 0}, {71, TR, 140, 80, 0});
A(TICK, {100, SQ, 6, 45, 0});
A(SOFT, {88, TR, 22, 55, 0});                                   // a liar: thin and high
A(HIT, {71, SQ, 45, 100, 0}, REST(35), {71, SQ, 80, 110, 0});   // the right spot: deep, twice
A(HIGH, {79, SQ, 30, 90, 0}, REST(30), {83, SQ, 30, 90, 0}, REST(20), {86, SQ, 60, 90, 0});
A(HIT_SOFT, {80, SQ, 16, 65, 0});                               // the same for good ears: a tick, but lower
A(HIGH_SOFT, {90, SQ, 16, 65, 0});
A(BEEP, {93, SI, 22, 90, 0});
A(KNOCK, {72, SW, 14, 110, 0}, {69, SQ, 40, 110, 0});
A(TAP, {76, TR, 30, 90, 0});
A(LAMP0, {88, SI, 200, 90, 0}); A(LAMP1, {81, SI, 200, 90, 0}); A(LAMP2, {76, SI, 200, 100, 0});
A(IN, {84, SI, 40, 80, 0}, {88, SI, 60, 80, 0});
A(OUT, {80, SI, 40, 70, 0}, {76, SI, 60, 70, 0});
A(CHARGE, {91, SI, 30, 60, 0}, {95, SI, 40, 60, 0});
A(PART, {76, SQ, 50, 80, 0}, {83, SQ, 50, 80, 0}, {88, SQ, 110, 80, 0});
A(BAD, {73, SW, 90, 90, 0}, {70, SW, 240, 90, 0});
A(POP, {72, SQ, 30, 100, 0}, {79, SQ, 50, 90, 0}, {84, SQ, 50, 90, 0}, {88, SQ, 50, 90, 0}, {91, SQ, 60, 90, 0}, {96, SQ, 240, 90, 0});
A(STEPS, {69, TR, 25, 90, 0}, REST(50), {69, TR, 25, 70, 0});
A(GUARD, {86, SW, 60, 70, 0}, {90, SW, 140, 70, 0});
A(SEEN, {81, SQ, 110, 100, 0}, {88, SQ, 110, 100, 0}, {81, SQ, 110, 100, 0}, {88, SQ, 160, 100, 0});
A(SMOKE, {77, TR, 40, 90, 0}, {74, TR, 50, 80, 0}, {71, TR, 60, 60, 0}, {69, TR, 90, 40, 0});
A(WIN, {76, SQ, 90, 80, 0}, {79, SQ, 90, 80, 0}, {83, SQ, 90, 80, 0}, {88, SQ, 160, 90, 0}, {86, SQ, 80, 80, 0}, {88, SQ, 80, 80, 0}, {91, SQ, 340, 90, 0});
A(LOSE, {79, SQ, 140, 80, 0}, {78, SQ, 140, 80, 0}, {77, SQ, 140, 80, 0}, {76, SW, 420, 80, 0});
A(STAR, {88, SQ, 45, 80, 0}, {93, SQ, 45, 80, 0}, {100, SQ, 140, 80, 0});
A(COIN, {95, SQ, 40, 60, 0}, {100, SQ, 110, 60, 0});

// grandma's music box
A(BOX, {84, SI, 220, 80, 0}, {91, SI, 220, 80, 0}, {88, SI, 220, 80, 0}, {93, SI, 440, 80, 0}, {91, SI, 220, 70, 0}, {88, SI, 440, 70, 0}, {86, SI, 220, 70, 0},
       {84, SI, 220, 80, 0}, {89, SI, 220, 80, 0}, {88, SI, 220, 80, 0}, {86, SI, 440, 80, 0}, {83, SI, 220, 70, 0}, {84, SI, 700, 80, 0}, {96, SI, 500, 40, 0});

typedef struct { const SpeakerNote *n; uint8_t count, level; } Def;
#define D(a, level) {a, ARRAY_LENGTH(a), level}
// level: a sound with a lower level never cuts off one with a higher level
static const Def DEFS[S_COUNT] = {
  [S_MENU] = D(MENU, 2), [S_OK] = D(OK, 2), [S_BUY] = D(BUY, 2), [S_NO] = D(NO, 2), [S_TICK] = D(TICK, 0), [S_SOFT] = D(SOFT, 1),
  [S_HIT] = D(HIT, 3), [S_HIGH] = D(HIGH, 3), [S_HIT_SOFT] = D(HIT_SOFT, 1), [S_HIGH_SOFT] = D(HIGH_SOFT, 1), [S_BEEP] = D(BEEP, 1), [S_KNOCK] = D(KNOCK, 2), [S_TAP] = D(TAP, 2),
  [S_LAMP0] = D(LAMP0, 2), [S_LAMP1] = D(LAMP1, 2), [S_LAMP2] = D(LAMP2, 2), [S_IN] = D(IN, 1), [S_OUT] = D(OUT, 1),
  [S_CHARGE] = D(CHARGE, 1), [S_PART] = D(PART, 3), [S_BAD] = D(BAD, 4), [S_POP] = D(POP, 4), [S_STEPS] = D(STEPS, 2),
  [S_GUARD] = D(GUARD, 3), [S_SEEN] = D(SEEN, 5), [S_SMOKE] = D(SMOKE, 3), [S_WIN] = D(WIN, 5), [S_LOSE] = D(LOSE, 5),
  [S_STAR] = D(STAR, 5), [S_COIN] = D(COIN, 5), [S_BOX] = D(BOX, 5),
};

static uint32_t now_ms(void) {
  time_t s;
  uint16_t ms;
  time_ms(&s, &ms);
  return (uint32_t)s * 1000 + ms;
}

static uint32_t s_until;
static uint8_t s_level;

bool snd_works(void) {
#if defined(GAME_MUTE) || !defined(PBL_SPEAKER)
  return false;
#else
  return g_volume && !quiet_time_is_active() && !speaker_is_muted();
#endif
}

void sfx(Sfx s) {
  static const uint8_t V[4] = {0, 28, 56, 85};
  const Def *d = &DEFS[s];
  uint32_t now = now_ms();
  if (!snd_works()) return;
  if ((int32_t)(s_until - now) > 0 && d->level < s_level) return;
  static uint32_t tick;
  if (s == S_TICK && now - tick < 60) return;
  tick = now;
  uint32_t len = 0;
  for (int i = 0; i < d->count; i++) len += d->n[i].duration_ms;
  s_until = now + len;
  s_level = d->level;
  speaker_play_notes(d->n, d->count, V[g_volume & 3]);
}

// ---------------------------------------------------------------------------
// The theme: a bass that walks on tiptoe and a melody that looks round the corner.
// ---------------------------------------------------------------------------
void snd_theme(void) {
  static const uint8_t BASS[32] = {69, 0, 76, 0, 74, 0, 72, 71, 69, 0, 76, 0, 77, 0, 76, 0, 74, 0, 81, 0, 79, 0, 77, 76, 75, 0, 74, 0, 72, 0, 71, 0};
  static const uint8_t LEAD[32] = {0, 0, 0, 88, 0, 87, 88, 0, 0, 93, 0, 0, 0, 0, 91, 88, 0, 0, 0, 89, 0, 88, 89, 0, 0, 86, 0, 83, 0, 0, 81, 0};
  static SpeakerNote bass[64], lead[33];
  if (!snd_works()) return;
  for (int i = 0; i < 32; i++) {
    int ms = i & 1 ? 105 : 175;                    // swing
    bass[2 * i] = (SpeakerNote){BASS[i], TR, 70, BASS[i] ? 95 : 0, 0};
    bass[2 * i + 1] = (SpeakerNote){BASS[i], TR, ms - 70, BASS[i] ? 25 : 0, 0};
    lead[i] = (SpeakerNote){LEAD[i], SQ, ms, LEAD[i] ? 58 : 0, 0};
  }
  lead[32] = (SpeakerNote){93, SQ, 200, 50, 0};
  static SpeakerTrack t[2];
  t[0] = (SpeakerTrack){bass, 64, NULL};
  t[1] = (SpeakerTrack){lead, 33, NULL};
  static const uint8_t V[4] = {0, 24, 48, 72};
  speaker_play_tracks(t, 2, V[g_volume & 3]);
  s_until = now_ms() + 4600;
  s_level = 1;
}

void snd_stop(void) {
  if (snd_works() || s_until > now_ms()) {
#if !defined(GAME_MUTE) && defined(PBL_SPEAKER)
    speaker_stop();
#endif
  }
  s_until = now_ms();
}

bool buzz_works(void) { return g_vibes && !quiet_time_is_active(); }

void buzz_play(uint32_t *seg, int n) {
  if (!buzz_works()) return;
  if (n > 1 || seg[0] > 60) vibes_cancel();        // something big does not wait for a tick
  vibes_enqueue_custom_pattern((VibePattern){.durations = seg, .num_segments = n});
}
