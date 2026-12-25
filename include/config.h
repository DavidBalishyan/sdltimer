// The configuration header file for sdltimer. You are free to change these values
#ifndef CONFIG_H
#define CONFIG_H

// App info
#define NAME "sdltimer"

// Window sizes
#define WIDTH 640
#define HEIGHT 480

// https://wiki.libsdl.org/SDL3/SDL_WindowFlags
#define WINDOW_FLAGS \
    SDL_WINDOW_RESIZABLE

// Count-up colour-cycle period in seconds (default 360 = 6 min)
#define COUNTUP_CYCLE_SECS 360

#define FONT_PATH "/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
#define FONT_SIZE 160.0f

#define CRT_SCANLINE_STEP 4
#define CRT_SCANLINE_ALPHA 80

#endif
