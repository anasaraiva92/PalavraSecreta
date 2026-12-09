#ifndef PS_HISTORYCOMMIT_H
#define PS_HISTORYCOMMIT_H
#include <stdio.h>
#include "pending.h"
typedef enum {
    PS_HISTORYCOMMIT_ERROR = -3,
    PS_HISTORYCOMMIT_INVALID = -2,
    PS_HISTORYCOMMIT_BLOCKED = -1,
    PS_HISTORYCOMMIT_PENDING = 0,
    PS_HISTORYCOMMIT_SAVED = 1
} PsHistoryCommitResult;
PsHistoryCommitResult ps_historycommit_save(
    FILE *output,
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *pending_path,
    const char *history_path
);
#endif