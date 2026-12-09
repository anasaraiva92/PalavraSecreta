#ifndef PS_DUOCOMPETITION_H
#define PS_DUOCOMPETITION_H
#include "competition.h"
#include "duo.h"
PsCompetitionResult ps_duocompetition_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
);
int ps_duocompetition_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *path
);
#endif