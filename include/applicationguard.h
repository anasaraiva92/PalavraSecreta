#ifndef PS_APPLICATIONGUARD_H
#define PS_APPLICATIONGUARD_H
#include "sessionlock.h"
#include "startuprecovery.h"
typedef enum {
    PS_APPLICATIONGUARD_ERROR = -4,
    PS_APPLICATIONGUARD_INVALID = -3,
    PS_APPLICATIONGUARD_BUSY = -2,
    PS_APPLICATIONGUARD_BLOCKED = -1,
    PS_APPLICATIONGUARD_CLOSED = 0,
    PS_APPLICATIONGUARD_READY = 1,
    PS_APPLICATIONGUARD_RECOVERED = 2
} PsApplicationGuardResult;
/*
 * Initialize before use.
 * Do not copy an active guard.
 * Keep the guard alive throughout application use.
 */
typedef struct {
    PsSessionLock lock;
    int ready;
} PsApplicationGuard;
void ps_applicationguard_init(
    PsApplicationGuard *guard
);
int ps_applicationguard_is_ready(
    const PsApplicationGuard *guard
);
PsApplicationGuardResult ps_applicationguard_open(
    PsApplicationGuard *guard,
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *lock_path,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path,
    PsStartupRecoveryReport *report
);
PsApplicationGuardResult ps_applicationguard_close(
    PsApplicationGuard *guard
);
#endif