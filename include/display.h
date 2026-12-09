#ifndef PS_DISPLAY_H
#define PS_DISPLAY_H
#include <stdio.h>
#include "game.h"
typedef enum {
    PS_DISPLAY_VISUAL = 1,
    PS_DISPLAY_ACCESSIBLE = 2,
    PS_DISPLAY_COMBINED = 3
} PsDisplayMode;
typedef struct {
    PsDisplayMode mode;
} PsDisplay;
void ps_display_init(
    PsDisplay *display
);
int ps_display_set_mode(
    PsDisplay *display,
    PsDisplayMode mode
);
const char *ps_display_name(
    PsDisplayMode mode
);
int ps_display_is_visual(
    const PsDisplay *display
);
int ps_display_is_accessible(
    const PsDisplay *display
);
void ps_display_menu(
    FILE *output,
    const PsDisplay *display
);
int ps_display_configure(
    FILE *input,
    FILE *output,
    PsDisplay *display
);
void ps_display_game(
    FILE *output,
    const PsDisplay *display,
    const PsGame *game
);
#endif