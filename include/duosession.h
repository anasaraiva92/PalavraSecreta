#ifndef PS_DUOSESSION_H
#define PS_DUOSESSION_H
#include "duocommit.h"
typedef enum {
    PS_DUOSESSION_INVALID = -3,
    PS_DUOSESSION_BLOCKED = -2,
    PS_DUOSESSION_INTERRUPTED = -1,
    PS_DUOSESSION_CANCELLED = 0,
    PS_DUOSESSION_FINISHED = 1
} PsDuoSessionResult;
PsDuoSessionResult ps_duosession_run(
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