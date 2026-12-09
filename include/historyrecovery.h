#ifndef PS_HISTORYRECOVERY_H
#define PS_HISTORYRECOVERY_H
#include "historyfile.h"
typedef enum {
    PS_HISTORYRECOVERY_ERROR = -3,
    PS_HISTORYRECOVERY_INVALID = -2,
    PS_HISTORYRECOVERY_CONFLICT = -1,
    PS_HISTORYRECOVERY_ALREADY_SAVED = 1,
    PS_HISTORYRECOVERY_SAVED = 2
} PsHistoryRecoveryResult;
int ps_historyrecovery_equal(
    const PsHistoryEntry *first,
    const PsHistoryEntry *second
);
PsHistoryRecoveryResult ps_historyrecovery_save(
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *path
);
#endif