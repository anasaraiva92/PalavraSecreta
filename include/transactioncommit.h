#ifndef PS_TRANSACTIONCOMMIT_H
#define PS_TRANSACTIONCOMMIT_H
#include "scoretransaction.h"
#include <stdio.h>
typedef enum {
    PS_TRANSACTIONCOMMIT_INVALID = -3,
    PS_TRANSACTIONCOMMIT_CONFLICT = -2,
    PS_TRANSACTIONCOMMIT_ERROR = -1,
    PS_TRANSACTIONCOMMIT_NONE = 0,
    PS_TRANSACTIONCOMMIT_DONE = 1,
    PS_TRANSACTIONCOMMIT_PENDING = 2
} PsTransactionCommitResult;
PsTransactionCommitResult ps_transactioncommit_recover(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *transaction_path
);
PsTransactionCommitResult ps_transactioncommit_execute(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const PsScoreTransaction *transaction,
    const char *score_path,
    const char *history_path,
    const char *transaction_path
);
#endif