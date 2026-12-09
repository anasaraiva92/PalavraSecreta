#ifndef PS_TRAINING_H
#define PS_TRAINING_H
#include <stdio.h>
#include "solo.h"
#include "display.h"
int ps_training_start(
    PsSoloSession *session,
    const PsDictionary *dictionary,
    const char *player,
    PsCategory category,
    PsUiDifficulty difficulty
);
int ps_training_prepare(
    FILE *input,
    FILE *output,
    const PsDictionary *dictionary,
    PsSoloSession *session
);
int ps_training_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display
);
#endif