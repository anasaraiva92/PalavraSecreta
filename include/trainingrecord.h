#ifndef PS_TRAININGRECORD_H
#define PS_TRAININGRECORD_H
#include <stdio.h>
#include "training.h"
#include "historyrecord.h"
PsHistoryRecordResult ps_trainingrecord_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsHistory *history,
    const char *history_path
);
#endif