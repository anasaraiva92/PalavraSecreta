#ifndef PS_DUORECORD_H
#define PS_DUORECORD_H
#include <stdio.h>
#include "duocompetition.h"
#include "historyrecord.h"
PsHistoryRecordResult ps_duorecord_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path,
    PsCompetitionResult *competition_result
);
int ps_duorecord_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path
);
#endif