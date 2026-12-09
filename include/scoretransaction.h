#ifndef PS_SCORETRANSACTION_H
#define PS_SCORETRANSACTION_H
#include "scoretransition.h"
#include "history.h"
#define PS_SCORETRANSACTION_DEFAULT "runtime/transacao.txt"
#define PS_SCORETRANSACTION_SIGNATURE "PALAVRA_SECRETA_TRANSACTION_V1"
typedef enum {
    PS_SCORETRANSACTION_INVALID = -3,
    PS_SCORETRANSACTION_IO_ERROR = -2,
    PS_SCORETRANSACTION_EXISTS = -1,
    PS_SCORETRANSACTION_NOT_FOUND = 0,
    PS_SCORETRANSACTION_OK = 1
} PsScoreTransactionResult;
typedef struct {
    PsHistoryEntry entry;
    PsScoreTransition transition;
} PsScoreTransaction;
int ps_scoretransaction_prepare(
    PsScoreTransaction *transaction,
    const PsHistoryEntry *entry,
    const PsScores *scores
);
int ps_scoretransaction_validate(
    const PsScoreTransaction *transaction
);
int ps_scoretransaction_equal(
    const PsScoreTransaction *first,
    const PsScoreTransaction *second
);
PsScoreTransactionResult ps_scoretransaction_save(
    const PsScoreTransaction *transaction,
    const char *path
);
PsScoreTransactionResult ps_scoretransaction_load(
    PsScoreTransaction *transaction,
    const char *path
);
PsScoreTransactionResult ps_scoretransaction_remove(
    const PsScoreTransaction *transaction,
    const char *path
);
#endif