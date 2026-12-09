#ifndef PS_STARTUPRECOVERY_H
#define PS_STARTUPRECOVERY_H
#include <stdio.h>
#include "transactioncommit.h"
#include "historycommit.h"
#include "historymigration.h"
typedef enum {
    PS_STARTUPRECOVERY_ERROR = -3,
    PS_STARTUPRECOVERY_INVALID = -2,
    PS_STARTUPRECOVERY_BLOCKED = -1,
    PS_STARTUPRECOVERY_READY = 1,
    PS_STARTUPRECOVERY_RECOVERED = 2
} PsStartupRecoveryResult;
typedef struct {
    size_t migrated;
    int transaction_recovered;
    int history_recovered;
} PsStartupRecoveryReport;
/*
 * The destination history must be initialized.
 * Destination objects are replaced only on success.
 * The caller must provide exclusive access to the
 * persistence files throughout recovery.
 */
PsStartupRecoveryResult ps_startuprecovery_run(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path,
    PsStartupRecoveryReport *report
);
#endif