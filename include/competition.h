#ifndef PS_COMPETITION_H
#define PS_COMPETITION_H
#include <stdio.h>
#include "solo.h"
#include "scores.h"
#include "scorefile.h"
#include "display.h"
typedef enum {
    PS_COMPETITION_ERROR = -1,
    PS_COMPETITION_NO_POINTS = 0,
    PS_COMPETITION_SAVED = 1
} PsCompetitionResult;
PsCompetitionResult ps_competition_solo(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
);
#endif