#include "historyrecovery.h"
#include "matchid.h"
#include <string.h>
#define RECOVERY_PATH_LIMIT 4096
static int valid_container(const PsHistory *history)
{
    if (!history ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS) {
        return 0;
    }
    if (history->capacity == 0) {
        return history->entries == NULL;
    }
    return history->entries != NULL;
}
static int valid_identified_entry(
    const PsHistoryEntry *entry
)
{
    return entry &&
           ps_history_validate(entry) &&
           ps_matchid_validate(entry->match_id);
}
int ps_historyrecovery_equal(
    const PsHistoryEntry *first,
    const PsHistoryEntry *second
)
{
    if (!valid_identified_entry(first) ||
        !valid_identified_entry(second)) {
        return 0;
    }
    return ps_matchid_equal(
               first->match_id,
               second->match_id
           ) &&
           strcmp(first->timestamp, second->timestamp) == 0 &&
           first->mode == second->mode &&
           strcmp(first->player, second->player) == 0 &&
           strcmp(first->opponent, second->opponent) == 0 &&
           strcmp(first->winner, second->winner) == 0 &&
           first->category == second->category &&
           first->difficulty == second->difficulty &&
           strcmp(first->secret, second->secret) == 0 &&
           first->result == second->result &&
           first->errors == second->errors &&
           first->attempts == second->attempts &&
           first->word_attempts == second->word_attempts &&
           first->hints == second->hints &&
           first->points == second->points;
}
PsHistoryRecoveryResult ps_historyrecovery_save(
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *path
)
{
    PsHistory temporary;
    PsHistoryEntry candidate;
    PsHistoryFileResult status;
    const PsHistoryEntry *existing;
    size_t i;
    if (!valid_container(history) ||
        !valid_identified_entry(entry) ||
        !path ||
        path[0] == '\0' ||
        strlen(path) > RECOVERY_PATH_LIMIT) {
        return PS_HISTORYRECOVERY_INVALID;
    }
    candidate = *entry;
    ps_history_init(&temporary);
    status = ps_history_load(&temporary, path);
    if (status == PS_HISTORYFILE_NOT_FOUND) {
        if (history->count != 0) {
            ps_history_free(&temporary);
            return PS_HISTORYRECOVERY_CONFLICT;
        }
    } else if (status != PS_HISTORYFILE_OK) {
        ps_history_free(&temporary);
        return status == PS_HISTORYFILE_INVALID
            ? PS_HISTORYRECOVERY_INVALID
            : PS_HISTORYRECOVERY_ERROR;
    }
    /*
     * Reject histories containing unidentified records.
     * Migration must be completed first.
     */
    for (i = 0; i < temporary.count; ++i) {
        if (!valid_identified_entry(
                &temporary.entries[i]
            )) {
            ps_history_free(&temporary);
            return PS_HISTORYRECOVERY_INVALID;
        }
    }
    /*
     * Existing in-memory records must also exist
     * on disk with identical content.
     */
    for (i = 0; i < history->count; ++i) {
        const PsHistoryEntry *current =
            &history->entries[i];
        if (!valid_identified_entry(current)) {
            ps_history_free(&temporary);
            return PS_HISTORYRECOVERY_INVALID;
        }
        existing = ps_history_find_id(
            &temporary,
            current->match_id
        );
        if (!existing ||
            !ps_historyrecovery_equal(
                current,
                existing
            )) {
            ps_history_free(&temporary);
            return PS_HISTORYRECOVERY_CONFLICT;
        }
    }
    existing = ps_history_find_id(
        &temporary,
        candidate.match_id
    );
    if (existing) {
        if (!ps_historyrecovery_equal(
                existing,
                &candidate
            )) {
            ps_history_free(&temporary);
            return PS_HISTORYRECOVERY_CONFLICT;
        }
        ps_history_free(history);
        *history = temporary;
        return PS_HISTORYRECOVERY_ALREADY_SAVED;
    }
    if (!ps_history_add(&temporary, &candidate)) {
        ps_history_free(&temporary);
        return PS_HISTORYRECOVERY_ERROR;
    }
    status = ps_history_save(&temporary, path);
    if (status != PS_HISTORYFILE_OK) {
        ps_history_free(&temporary);
        return status == PS_HISTORYFILE_INVALID
            ? PS_HISTORYRECOVERY_INVALID
            : PS_HISTORYRECOVERY_ERROR;
    }
    ps_history_free(history);
    *history = temporary;
    return PS_HISTORYRECOVERY_SAVED;
}