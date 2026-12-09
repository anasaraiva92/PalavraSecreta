#ifndef PS_PENDING_H
#define PS_PENDING_H
#include "historyrecovery.h"
#define PS_PENDING_DEFAULT "runtime/partida_pendente.txt"
typedef enum {
    PS_PENDING_ERROR = -4,
    PS_PENDING_INVALID = -3,
    PS_PENDING_CONFLICT = -2,
    PS_PENDING_EXISTS = -1,
    PS_PENDING_NOT_FOUND = 0,
    PS_PENDING_OK = 1
} PsPendingResult;
PsPendingResult ps_pending_save(
    const PsHistoryEntry *entry,
    const char *path
);
PsPendingResult ps_pending_load(
    PsHistoryEntry *entry,
    const char *path
);
PsPendingResult ps_pending_remove(
    const PsHistoryEntry *expected,
    const char *path
);
PsPendingResult ps_pending_recover(
    PsHistory *history,
    const char *pending_path,
    const char *history_path
);
#endif