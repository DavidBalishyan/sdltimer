#include "timer.h"
#include "config.h"

void Timer_Init(Timer *t, int seconds) {
    t->count_up = (seconds == 0);
    t->total_ms = seconds * 1000;
    t->remaining_ms = t->count_up ? 0 : t->total_ms;
    t->running = clibx_false;
    t->finished = !t->count_up && seconds <= 0;
    t->start_time = 0;
    t->paused_duration = 0;
    t->pause_start = 0;
    t->clock_mode = clibx_false;
    t->theme = THEME_NORMAL;
}

void Timer_InitClock(Timer *t) {
    t->clock_mode = clibx_true;
    t->theme = THEME_NORMAL;
    t->count_up = clibx_false;
    t->total_ms = 0;
    t->remaining_ms = 0;
    t->running = clibx_false;
    t->finished = clibx_false;
    t->start_time = 0;
    t->paused_duration = 0;
    t->pause_start = 0;
}

void Timer_Toggle(Timer *t) {
    if (!t->count_up && t->finished) return;
    t->running = !t->running;
    if (t->running) {
        if (t->start_time == 0) {
            t->start_time = SDL_GetTicks();
        } else {
            t->paused_duration += SDL_GetTicks() - t->pause_start;
        }
    } else {
        t->pause_start = SDL_GetTicks();
    }
}

void Timer_Reset(Timer *t) {
    t->remaining_ms = t->count_up ? 0 : t->total_ms;
    t->running = clibx_false;
    t->finished = clibx_false;
    t->start_time = 0;
    t->paused_duration = 0;
    t->pause_start = 0;
}

void Timer_Update(Timer *t) {
    if (t->clock_mode) {
        SDL_Time now;
        SDL_DateTime dt;
        if (SDL_GetCurrentTime(&now) && SDL_TimeToDateTime(now, &dt, true)) {
            t->remaining_ms = (dt.hour * 3600 + dt.minute * 60 + dt.second) * 1000;
        }
        return;
    }
    if (t->finished || !t->running) return;
    Uint64 now = SDL_GetTicks();
    Uint64 elapsed = (now - t->start_time) - t->paused_duration;
    if (t->count_up) {
        t->remaining_ms = (int)elapsed;
    } else if (elapsed >= (Uint64)t->total_ms) {
        t->remaining_ms = 0;
        t->running = clibx_false;
        t->finished = clibx_true;
    } else {
        t->remaining_ms = t->total_ms - (int)elapsed;
    }
}

void Timer_CycleTheme(Timer *t) {
    t->theme = (Theme)((t->theme + 1) % THEME_COUNT);
}

const char *Timer_ThemeName(Timer *t) {
    static const char *names[THEME_COUNT] = { "Normal", "Rainbow", "Neon", "CRT" };
    if (t->theme < 0 || t->theme >= THEME_COUNT) return names[THEME_NORMAL];
    return names[t->theme];
}

static void hsv_to_rgb(int hue, Uint8 *r, Uint8 *g, Uint8 *b) {
    hue = ((hue % 360) + 360) % 360;
    int c = 255;
    int x = c * (60 - (hue % 60)) / 60;
    int rp, gp, bp;
    if (hue < 60)       { rp = c; gp = x; bp = 0; }
    else if (hue < 120) { rp = x; gp = c; bp = 0; }
    else if (hue < 180) { rp = 0; gp = c; bp = x; }
    else if (hue < 240) { rp = 0; gp = x; bp = c; }
    else if (hue < 300) { rp = x; gp = 0; bp = c; }
    else                { rp = c; gp = 0; bp = x; }
    *r = (Uint8)rp; *g = (Uint8)gp; *b = (Uint8)bp;
}

void Timer_Render(SDL_Renderer *r, Timer *t, TTF_Font *font, int win_w, int win_h) {
    if (win_w < 100 || win_h < 100) {
        SDL_SetRenderDrawColor(r, 10, 10, 10, 255);
        SDL_RenderClear(r);
        return;
    }

    int remaining = MAX(0, t->remaining_ms / 1000);
    int hours = remaining / 3600;
    int mins = (remaining % 3600) / 60;
    int secs = remaining % 60;

    clibx_bool colon_visible = clibx_false;
    if (t->clock_mode)
        colon_visible = (secs % 2 == 0);
    else if (t->finished || t->running || t->start_time != 0)
        colon_visible = t->finished || !t->running || (secs % 2 == 0);

    char text[16];
    if (t->clock_mode || hours >= 1)
        snprintf(text, sizeof text, "%02d%c%02d%c%02d", hours,
                 colon_visible ? ':' : ' ', mins, colon_visible ? ':' : ' ', secs);
    else
        snprintf(text, sizeof text, "%02d%c%02d", mins, colon_visible ? ':' : ' ', secs);

    Uint8 rc, gc, bc, br, bg, bb;
    if (t->clock_mode) {
        rc = 255; gc = 255; bc = 255;
        br = 5;   bg = 5;   bb = 8;
    } else if (t->finished) {
        clibx_bool flash = (SDL_GetTicks() / 500) & 1;
        if (flash) { rc = 40;  gc = 255; bc = 40;  br = 0;  bg = 40; bb = 0;  }
        else       { rc = 0;   gc = 60;  bc = 0;   br = 0;  bg = 10; bb = 0;  }
    } else if (t->running) {
        int rv, gv;
        if (t->count_up) {
            int phase = (t->remaining_ms / 1000) % COUNTUP_CYCLE_SECS;
            int third = COUNTUP_CYCLE_SECS / 3;
            if (phase < third) {
                int p = phase * 255 / (third - 1);
                rv = p; gv = 255;
            } else if (phase < third * 2) {
                int p = (phase - third) * 255 / (third - 1);
                rv = 255; gv = 255 - p;
            } else {
                int p = (phase - third * 2) * 255 / (third - 1);
                rv = 255 - p; gv = p;
            }
        } else {
            int frac = t->total_ms ? (int)((Uint64)t->remaining_ms * 255 / t->total_ms) : 0;
            if (frac > 127) {
                int p = (frac - 128) * 2;
                rv = 255 - p; gv = 255;
            } else {
                int p = frac * 2;
                rv = 255; gv = p;
            }
        }
        rc = rv; gc = gv; bc = 0;
        br = rv / 10; bg = gv / 10; bb = 0;
    } else {
        rc = 100; gc = 40;  bc = 30;
        br = 5;   bg = 5;   bb = 8;
    }

    if (t->theme == THEME_RAINBOW) {
        int hue = (int)(SDL_GetTicks() / 20) % 360;
        hsv_to_rgb(hue, &rc, &gc, &bc);
        br = rc / 12; bg = gc / 12; bb = bc / 12;
    } else if (t->theme == THEME_NEON) {
        if ((SDL_GetTicks() / 600) & 1) { rc = 255; gc = 0;   bc = 255; }
        else                            { rc = 0;   gc = 255; bc = 255; }
        br = 12; bg = 0; bb = 24;
    } else if (t->theme == THEME_CRT) {
        int flicker = ((SDL_GetTicks() / 60) & 1) ? 255 : 210;
        rc = 40; gc = (Uint8)flicker; bc = 40;
        br = 2; bg = 10; bb = 2;
    }

    SDL_SetRenderDrawColor(r, br, bg, bb, 255);
    SDL_RenderClear(r);

    SDL_Color fg = { rc, gc, bc, 255 };
    SDL_Surface *surf = TTF_RenderText_Blended(font, text, 0, fg);
    if (!surf) ERROR("TTF_RenderText_Blended: %s", SDL_GetError());

    float sw = (float)surf->w;
    float sh = (float)surf->h;
    float scale = MIN((win_w * 0.85f) / sw, (win_h * 0.6f) / sh);
    SDL_FRect dst = { (win_w - sw * scale) * 0.5f, (win_h - sh * scale) * 0.5f,
                      sw * scale, sh * scale };

    SDL_Texture *tex = SDL_CreateTextureFromSurface(r, surf);
    SDL_DestroySurface(surf);
    if (!tex) ERROR("SDL_CreateTextureFromSurface: %s", SDL_GetError());

    SDL_RenderTexture(r, tex, NULL, &dst);
    SDL_DestroyTexture(tex);

    if (t->theme == THEME_CRT) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r, 0, 0, 0, CRT_SCANLINE_ALPHA);
        for (int y = 0; y < win_h; y += CRT_SCANLINE_STEP) {
            SDL_FRect line = { 0.0f, (float)y, (float)win_w, 1.0f };
            SDL_RenderFillRect(r, &line);
        }
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_NONE);
    }
}
