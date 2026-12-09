#ifndef PS_RESULTBUFFER_H
#define PS_RESULTBUFFER_H
#include "scoretransaction.h"
#include <stdio.h>
typedef struct {
    int occupied;
    int competitive;
    PsHistoryEntry entry;
    PsScoreTransaction transaction;
} PsResultBuffer;
/* Caller owns storage and must retain it until persistence is confirmed. */
void ps_resultbuffer_init(PsResultBuffer *buffer);
int ps_resultbuffer_store_history(PsResultBuffer *buffer, const PsHistoryEntry *entry);
int ps_resultbuffer_store_transaction(PsResultBuffer *buffer, const PsScoreTransaction *transaction);
/* Call only after confirmed persistence. */
void ps_resultbuffer_clear(PsResultBuffer *buffer);
/* Caller holds exclusive application lock. Returns 1 only on confirmed save. */
int ps_resultbuffer_retry(PsResultBuffer *buffer, FILE *output,
    PsScores *scores, PsHistory *history, const char *score_path,
    const char *history_path, const char *pending_path,
    const char *transaction_path);
void ps_resultbuffer_message(const PsResultBuffer *buffer, FILE *output,
    const char *pending_path, const char *transaction_path);
#endif