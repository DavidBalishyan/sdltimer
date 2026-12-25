#ifndef TIMER_H
#define TIMER_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#define CLIBX_NO_PREFIX
#include "clibx.h"

typedef enum {
    THEME_NORMAL = 0,
    THEME_RAINBOW,
    THEME_NEON,
    THEME_CRT,
    THEME_COUNT
} Theme;

typedef struct {
    Theme theme;
    int total_ms;
    int remaining_ms;
    clibx_bool running;
    clibx_bool finished;
    clibx_bool count_up;
    clibx_bool clock_mode;
    Uint64 start_time;
    Uint64 paused_duration;
    Uint64 pause_start;
} Timer;

void Timer_Init(Timer *t, int seconds);
void Timer_InitClock(Timer *t);
void Timer_Toggle(Timer *t);
void Timer_Reset(Timer *t);
void Timer_Update(Timer *t);
void Timer_CycleTheme(Timer *t);
const char *Timer_ThemeName(Timer *t);
void Timer_Render(SDL_Renderer *r, Timer *t, TTF_Font *font, int win_w, int win_h);

#endif
