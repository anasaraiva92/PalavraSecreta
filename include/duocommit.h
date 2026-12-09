#ifndef PS_DUOCOMMIT_H
#define PS_DUOCOMMIT_H
#include "resultbuffer.h"
#include "duo.h"
#include "solocommit.h"
typedef PsSoloCommitResult PsDuoCommitResult;
PsDuoCommitResult ps_duocommit_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path, PsResultBuffer *buffer
);
#endif