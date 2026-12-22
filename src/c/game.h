#pragma once
#include "gfx.h"
#include "logic.h"
#include "snd.h"

#define TICK_MS 33
#define SEC(s) ((int)((s) * 1000 / TICK_MS))

typedef enum { SC_TITLE, SC_OPTIONS, SC_MAP, SC_BRIEF, SC_SHOP, SC_PLAY, SC_RESULT, SC_END } Scene;
typedef enum { MENU_HEISTS, MENU_DAILY, MENU_ENDLESS, MENU_SHOP, MENU_OPTIONS, N_MENU } Menu;
#define N_OPTIONS 4

typedef struct {
  uint8_t ver, volume, vibes, tilt, cues, last, tool, seen;   // seen: bit per kind of lock opened once
  uint8_t stars[N_HEISTS], tools[N_TOOLS], daily_stars;
  uint16_t coins, streak, best_opened;
  uint32_t high, daily_day;
} Save;
extern Save g_save;

typedef struct {
  uint8_t scene, menu, row, paused;
  int t;                          // frames in this scene
  int ready;                      // ms before the clock starts
  uint8_t heist, stars, old_stars;
  int pay;
  bool best, bought, poor;
} Game;
extern Game g;
extern Run g_run;
extern Drive g_drive;

enum { HINTS_NORMAL, HINTS_ALL, HINTS_OFF };  // g_save.cues
typedef enum { SPOT_FEEL, SPOT_SOFT, SPOT_CLEAR, SPOT_LIGHT } Spot;
Spot spot_help(void);             // how clearly the right spot of a dial, pin or ring is given away
bool show_cues(void);             // may the screen show what there is to feel and hear?
bool heist_open(int h);
uint32_t today(void);
extern const uint8_t TOOL_PRICE[N_TOOLS];

void view_load(void);             // pictures of the current scene
void view_unload(void);
void view_tick(void);
void view_cue(Cue c);
void view_draw(void);
void view_curtain(int pct);       // 0 open .. 100 closed
