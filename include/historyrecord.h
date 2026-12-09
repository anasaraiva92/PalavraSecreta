#ifndef PS_HISTORYRECORD_H
#define PS_HISTORYRECORD_H
#include <stdio.h>
#include "history.h"
#include "historyfile.h"
#include "competition.h"
typedef enum {
    PS_HISTORYRECORD_ERROR = -1,
    PS_HISTORYRECORD_NOT_PLAYED = 0,
    PS_HISTORYRECORD_SAVED = 1
} PsHistoryRecordResult;
PsHistoryRecordResult ps_historyrecord_append(
    FILE *output,
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *history_path
);
PsHistoryRecordResult ps_historyrecord_solo(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path,
    PsCompetitionResult *competition_result
);
#endif