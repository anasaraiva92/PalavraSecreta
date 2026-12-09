#ifndef PS_SOLOCOMMIT_H
#define PS_SOLOCOMMIT_H
#include "resultbuffer.h"
#include "solo.h"
#include "display.h"
#include "historycommit.h"
#include "transactioncommit.h"
typedef enum {
    PS_SOLOCOMMIT_ERROR = -4,
    PS_SOLOCOMMIT_INVALID = -3,
    PS_SOLOCOMMIT_BLOCKED = -2,
    PS_SOLOCOMMIT_NOT_PLAYED = -1,
    PS_SOLOCOMMIT_PENDING = 0,
    PS_SOLOCOMMIT_SAVED = 1
} PsSoloCommitResult;
PsSoloCommitResult ps_solocommit_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path, PsResultBuffer *buffer
);
#endif