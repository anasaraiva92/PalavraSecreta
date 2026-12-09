#ifndef PS_HISTORYMIGRATION_H
#define PS_HISTORYMIGRATION_H
#include "historyfile.h"
typedef enum {
    PS_HISTORYMIGRATION_ERROR = -2,
    PS_HISTORYMIGRATION_INVALID = -1,
    PS_HISTORYMIGRATION_NOT_FOUND = 0,
    PS_HISTORYMIGRATION_UNCHANGED = 1,
    PS_HISTORYMIGRATION_MIGRATED = 2
} PsHistoryMigrationResult;
PsHistoryMigrationResult ps_history_migrate(
    PsHistory *history,
    const char *path,
    size_t *assigned
);
#endif