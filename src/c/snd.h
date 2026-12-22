#pragma once
#include <pebble.h>

typedef enum {
  S_MENU, S_OK, S_BUY, S_NO, S_TICK, S_SOFT, S_HIT, S_HIGH, S_HIT_SOFT, S_HIGH_SOFT, S_BEEP, S_KNOCK, S_TAP, S_LAMP0, S_LAMP1, S_LAMP2, S_IN, S_OUT,
  S_CHARGE, S_PART, S_BAD, S_POP, S_STEPS, S_GUARD, S_SEEN, S_SMOKE, S_WIN, S_LOSE, S_STAR, S_COIN, S_BOX, S_COUNT
} Sfx;

extern uint8_t g_volume;   // 0 off .. 3 loud
extern uint8_t g_vibes;    // 0 off, 1 soft, 2 strong

void sfx(Sfx s);           // a small sound never cuts off a big one
void snd_theme(void);      // the title tune, once
void snd_stop(void);
bool snd_works(void);
bool buzz_works(void);
void buzz_play(uint32_t *seg, int n);
