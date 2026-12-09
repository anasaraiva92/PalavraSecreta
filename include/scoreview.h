#ifndef PS_SCOREVIEW_H
#define PS_SCOREVIEW_H

#include <stdio.h>
#include "scores.h"
#include "display.h"

void ps_scoreview_show(
    FILE *output,
    const PsScores *scores,
    const PsDisplay *display
);

int ps_scoreview_player(
    FILE *output,
    const PsScores *scores,
    const char *name
);

int ps_scoreview_menu(
    FILE *input,
    FILE *output,
    const PsScores *scores,
    PsDisplay *display
);

#endif