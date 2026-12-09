#include "pending.h"
#include "pathguard.h"
#include "matchid.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
static int valid_path(const char *path)
{
    return path &&
           path[0] != '\0' &&
           strlen(path) <= 4096;
}
static int valid_entry(const PsHistoryEntry *entry)
{
    return entry &&
           ps_history_validate(entry) &&
           ps_matchid_validate(entry->match_id);
}
PsPendingResult ps_pending_load(
    PsHistoryEntry *entry,
    const char *path
)
{
    PsHistory temporary;
    PsHistoryFileResult status;
    if (!entry || !valid_path(path)) {
        return PS_PENDING_INVALID;
    }
    ps_history_init(&temporary);
    status = ps_history_load(&temporary, path);
    if (status != PS_HISTORYFILE_OK) {
        ps_history_free(&temporary);
        if (status == PS_HISTORYFILE_NOT_FOUND) {
            return PS_PENDING_NOT_FOUND;
        }
        if (status == PS_HISTORYFILE_INVALID) {
            return PS_PENDING_INVALID;
        }
        return PS_PENDING_ERROR;
    }
    if (temporary.count != 1 ||
        !valid_entry(&temporary.entries[0])) {
        ps_history_free(&temporary);
        return PS_PENDING_INVALID;
    }
    *entry = temporary.entries[0];
    ps_history_free(&temporary);
    return PS_PENDING_OK;
}
PsPendingResult ps_pending_save(
    const PsHistoryEntry *entry,
    const char *path
)
{
    PsHistory temporary;
    PsHistoryEntry existing;
    PsPendingResult status;
    PsHistoryFileResult saved;
    if (!valid_entry(entry) || !valid_path(path)) {
        return PS_PENDING_INVALID;
    }
    status = ps_pending_load(&existing, path);
    if (status == PS_PENDING_OK) {
        if (ps_historyrecovery_equal(
                &existing,
                entry
            )) {
            return PS_PENDING_OK;
        }
        return PS_PENDING_EXISTS;
    }
    if (status != PS_PENDING_NOT_FOUND) {
        return status;
    }
    ps_history_init(&temporary);
    if (!ps_history_add(&temporary, entry)) {
        ps_history_free(&temporary);
        return PS_PENDING_ERROR;
    }
    saved = ps_history_save(&temporary, path);
    ps_history_free(&temporary);
    if (saved == PS_HISTORYFILE_OK) {
        return PS_PENDING_OK;
    }
    if (saved == PS_HISTORYFILE_INVALID) {
        return PS_PENDING_INVALID;
    }
    return PS_PENDING_ERROR;
}
PsPendingResult ps_pending_remove(
    const PsHistoryEntry *expected,
    const char *path
)
{
    PsHistoryEntry existing;
    PsPendingResult status;
    if (!valid_entry(expected) ||
        !valid_path(path)) {
        return PS_PENDING_INVALID;
    }
    status = ps_pending_load(&existing, path);
    if (status != PS_PENDING_OK) {
        return status;
    }
    if (!ps_historyrecovery_equal(
            &existing,
            expected
        )) {
        return PS_PENDING_CONFLICT;
    }
    if (remove(path) != 0) {
        if (errno == ENOENT) {
            return PS_PENDING_NOT_FOUND;
        }
        return PS_PENDING_ERROR;
    }
    return PS_PENDING_OK;
}
PsPendingResult ps_pending_recover(
    PsHistory *history,
    const char *pending_path,
    const char *history_path
)
{
    PsHistoryEntry entry;
    PsPendingResult status;
    PsHistoryRecoveryResult recovered;
    if (!history ||
        !valid_path(pending_path) ||
        !valid_path(history_path) ||
        !ps_pathguard_pair_safe(
            pending_path,
            history_path
        )) {
        return PS_PENDING_INVALID;
    }
    status = ps_pending_load(
        &entry,
        pending_path
    );
    if (status != PS_PENDING_OK) {
        return status;
    }
    recovered = ps_historyrecovery_save(
        history,
        &entry,
        history_path
    );
    if (recovered == PS_HISTORYRECOVERY_CONFLICT) {
        return PS_PENDING_CONFLICT;
    }
    if (recovered == PS_HISTORYRECOVERY_INVALID) {
        return PS_PENDING_INVALID;
    }
    if (recovered != PS_HISTORYRECOVERY_SAVED &&
        recovered != PS_HISTORYRECOVERY_ALREADY_SAVED) {
        return PS_PENDING_ERROR;
    }
    return ps_pending_remove(
        &entry,
        pending_path
    );
}