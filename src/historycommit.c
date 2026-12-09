#include "style.h"
#include "historycommit.h"
#include "pathguard.h"
#include "matchid.h"
#include <string.h>
static int valid_history(const PsHistory *history)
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
static int valid_path(const char *path)
{
    return path &&
           path[0] != '\0' &&
           strlen(path) <= 4096;
}
PsHistoryCommitResult ps_historycommit_save(
    FILE *output,
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *pending_path,
    const char *history_path
)
{
    PsPendingResult status;
    PsHistoryEntry candidate;
    size_t i;
    if (!output ||
        !valid_history(history) ||
        !entry ||
        !ps_history_validate(entry) ||
        !ps_matchid_validate(entry->match_id) ||
        !valid_path(pending_path) ||
        !valid_path(history_path) ||
        !ps_pathguard_pair_safe(
            pending_path,
            history_path
        )) {
        return PS_HISTORYCOMMIT_INVALID;
    }
    candidate = *entry;
    for (i = 0; i < history->count; ++i) {
        if (!ps_history_validate(
                &history->entries[i]
            ) ||
            !ps_matchid_validate(
                history->entries[i].match_id
            )) {
            ps_style_write(output, PS_STYLE_WARNING, "O histórico necessita de validação ou migração.\n");
            fflush(output);
            return PS_HISTORYCOMMIT_INVALID;
        }
    }
    status = ps_pending_save(
        &candidate,
        pending_path
    );
    if (status == PS_PENDING_EXISTS) {
        ps_style_write(output, PS_STYLE_WARNING, "Existe outra partida pendente de recuperação.\n");
        fflush(output);
        return PS_HISTORYCOMMIT_BLOCKED;
    }
    if (status != PS_PENDING_OK) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível proteger a partida pendente.\n");
        fflush(output);
        return PS_HISTORYCOMMIT_ERROR;
    }
    status = ps_pending_recover(
        history,
        pending_path,
        history_path
    );
    if (status != PS_PENDING_OK) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível concluir a gravação do histórico.\n");
        ps_style_write(output, PS_STYLE_WARNING, "A partida foi guardada para recuperação posterior.\n");
        fflush(output);
        return PS_HISTORYCOMMIT_PENDING;
    }
    ps_style_write(output, PS_STYLE_SUCCESS, "Partida registada no histórico.\n");
    fflush(output);
    return PS_HISTORYCOMMIT_SAVED;
}