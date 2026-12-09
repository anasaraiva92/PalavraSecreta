#ifndef PS_DUOPLAY_H
#define PS_DUOPLAY_H
#include <stdio.h>
#include "duo.h"
#include "display.h"
int ps_duoplay_finish_round(
    PsDuoSession *session
);
void ps_duoplay_scoreboard(
    FILE *output,
    const PsDuoSession *session
);
int ps_duoplay_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display
);
int ps_duoplay_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display
);
#endif