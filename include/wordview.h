#ifndef PS_WORDVIEW_H
#define PS_WORDVIEW_H
#include <stdio.h>
#include "game.h"
void ps_wordview_visual(
    FILE *output,
    const PsGame *game
);
void ps_wordview_accessible(
    FILE *output,
    const PsGame *game
);
void ps_wordview_show(
    FILE *output,
    const PsGame *game,
    int visual,
    int accessible
);
#endif