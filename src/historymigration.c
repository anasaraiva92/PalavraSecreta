#include "historymigration.h"
#include "matchid.h"
#include <string.h>
#define MIGRATION_PATH_LIMIT 4096
#define MIGRATION_ID_RETRIES 16
static int valid_container(const PsHistory *history)
{
    if (history == NULL ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS) {
        return 0;
    }
    if (history->capacity == 0) {
        return history->entries == NULL;
    }
    return history->entries != NULL;
}
PsHistoryMigrationResult ps_history_migrate(
    PsHistory *history,
    const char *path,
    size_t *assigned
)
{
    PsHistory temporary;
    PsHistoryFileResult status;
    size_t i;
    size_t count = 0;
    if (assigned != NULL) {
        *assigned = 0;
    }
    if (!valid_container(history) ||
        path == NULL ||
        path[0] == '\0' ||
        strlen(path) > MIGRATION_PATH_LIMIT) {
        return PS_HISTORYMIGRATION_INVALID;
    }
    ps_history_init(&temporary);
    status = ps_history_load(&temporary, path);
    if (status != PS_HISTORYFILE_OK) {
        ps_history_free(&temporary);
        if (status == PS_HISTORYFILE_NOT_FOUND) {
            return PS_HISTORYMIGRATION_NOT_FOUND;
        }
        if (status == PS_HISTORYFILE_INVALID) {
            return PS_HISTORYMIGRATION_INVALID;
        }
        return PS_HISTORYMIGRATION_ERROR;
    }
    for (i = 0; i < temporary.count; ++i) {
        PsHistoryEntry *entry = &temporary.entries[i];
        unsigned int attempt;
        int accepted = 0;
        if (entry->match_id[0] != '\0') {
            continue;
        }
        for (attempt = 0;
             attempt < MIGRATION_ID_RETRIES;
             ++attempt) {
            char candidate[PS_MATCHID_CAPACITY];
            if (!ps_matchid_generate(
                    candidate,
                    sizeof(candidate)
                )) {
                ps_history_free(&temporary);
                return PS_HISTORYMIGRATION_ERROR;
            }
            if (ps_history_find_id(
                    &temporary,
                    candidate
                ) == NULL) {
                memcpy(
                    entry->match_id,
                    candidate,
                    sizeof(candidate)
                );
                accepted = 1;
                break;
            }
        }
        if (!accepted || !ps_history_validate(entry)) {
            ps_history_free(&temporary);
            return PS_HISTORYMIGRATION_ERROR;
        }
        ++count;
    }
    if (count != 0) {
        status = ps_history_save(&temporary, path);
        if (status != PS_HISTORYFILE_OK) {
            ps_history_free(&temporary);
            if (status == PS_HISTORYFILE_INVALID) {
                return PS_HISTORYMIGRATION_INVALID;
            }
            return PS_HISTORYMIGRATION_ERROR;
        }
    }
    ps_history_free(history);
    *history = temporary;
    if (assigned != NULL) {
        *assigned = count;
    }
    return count != 0
        ? PS_HISTORYMIGRATION_MIGRATED
        : PS_HISTORYMIGRATION_UNCHANGED;
}