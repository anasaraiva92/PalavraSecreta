#ifndef PS_TRAININGCOMMIT_H
#define PS_TRAININGCOMMIT_H
#include "resultbuffer.h"
#include "training.h"
#include "historycommit.h"
typedef enum {
    PS_TRAININGCOMMIT_ERROR = -4,
    PS_TRAININGCOMMIT_INVALID = -3,
    PS_TRAININGCOMMIT_BLOCKED = -2,
    PS_TRAININGCOMMIT_NOT_PLAYED = -1,
    PS_TRAININGCOMMIT_PENDING = 0,
    PS_TRAININGCOMMIT_SAVED = 1
} PsTrainingCommitResult;
PsTrainingCommitResult ps_trainingcommit_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsHistory *history,
    const char *pending_path,
    const char *history_path,
    const char *score_path,
    const char *transaction_path, PsResultBuffer *buffer
);
#endif