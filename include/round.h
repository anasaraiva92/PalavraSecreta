#ifndef PS_ROUND_H
#define PS_ROUND_H
#include <stdio.h>
#include "game.h"
#include "display.h"
void ps_round_menu(FILE *output);
void ps_round_status(
    FILE *output,
    const PsGame *game
);
void ps_round_guesses(
    FILE *output,
    const PsGame *game
);
void ps_round_help(FILE *output);
void ps_round_feedback(
    FILE *output,
    PsMoveResult result
);
int ps_round_play(
    FILE *input,
    FILE *output,
    PsGame *game
);
void ps_round_menu_display(FILE *output);
int ps_round_play_display(
    FILE *input,
    FILE *output,
    PsGame *game,
    PsDisplay *display
);
#endif