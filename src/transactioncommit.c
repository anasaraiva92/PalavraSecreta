#include "style.h"
#include "transactioncommit.h"
#include "scorefile.h"
#include "historyfile.h"
#include "historyrecovery.h"
#include "pathguard.h"
#include "matchid.h"
#include <stdlib.h>
#include <string.h>
static int valid_history(const PsHistory *history)
{
    return history &&
           history->count <= history->capacity &&
           history->capacity <= PS_HISTORY_MAX_RECORDS &&
           ((history->capacity == 0 &&
             history->entries == NULL) ||
            (history->capacity != 0 &&
             history->entries != NULL));
}
static int valid_arguments(
    FILE *output,
    const PsScores *scores,
    const PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *transaction_path
)
{
    return output &&
           ps_scoretransition_valid_scores(scores) &&
           valid_history(history) &&
           ps_pathguard_pair_safe(
               score_path, history_path
           ) &&
           ps_pathguard_pair_safe(
               score_path, transaction_path
           ) &&
           ps_pathguard_pair_safe(
               history_path, transaction_path
           );
}
static PsTransactionCommitResult inspect_history(
    const PsHistory *history,
    const PsHistoryEntry *candidate,
    const char *path,
    int *already_saved
)
{
    PsHistory disk;
    PsHistoryFileResult status;
    PsTransactionCommitResult result;
    const PsHistoryEntry *entry;
    size_t i;
    *already_saved = 0;
    ps_history_init(&disk);
    status = ps_history_load(&disk, path);
    if (status == PS_HISTORYFILE_NOT_FOUND) {
        result = history->count == 0
            ? PS_TRANSACTIONCOMMIT_DONE
            : PS_TRANSACTIONCOMMIT_CONFLICT;
        goto cleanup;
    }
    if (status != PS_HISTORYFILE_OK) {
        result = status == PS_HISTORYFILE_INVALID
            ? PS_TRANSACTIONCOMMIT_INVALID
            : PS_TRANSACTIONCOMMIT_ERROR;
        goto cleanup;
    }
    for (i = 0; i < disk.count; ++i) {
        if (!ps_history_validate(&disk.entries[i]) ||
            !ps_matchid_validate(
                disk.entries[i].match_id
            )) {
            result = PS_TRANSACTIONCOMMIT_INVALID;
            goto cleanup;
        }
    }
    for (i = 0; i < history->count; ++i) {
        const PsHistoryEntry *memory =
            &history->entries[i];
        if (!ps_history_validate(memory) ||
            !ps_matchid_validate(memory->match_id)) {
            result = PS_TRANSACTIONCOMMIT_INVALID;
            goto cleanup;
        }
        entry = ps_history_find_id(
            &disk,
            memory->match_id
        );
        if (!entry ||
            !ps_historyrecovery_equal(entry, memory)) {
            result = PS_TRANSACTIONCOMMIT_CONFLICT;
            goto cleanup;
        }
    }
    entry = ps_history_find_id(
        &disk,
        candidate->match_id
    );
    if (entry) {
        if (!ps_historyrecovery_equal(
                entry, candidate
            )) {
            result = PS_TRANSACTIONCOMMIT_CONFLICT;
            goto cleanup;
        }
        *already_saved = 1;
    }
    if (!*already_saved &&
        disk.count >= PS_HISTORY_MAX_RECORDS) {
        result = PS_TRANSACTIONCOMMIT_INVALID;
        goto cleanup;
    }
    result = PS_TRANSACTIONCOMMIT_DONE;
cleanup:
    ps_history_free(&disk);
    return result;
}
PsTransactionCommitResult ps_transactioncommit_recover(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *transaction_path
)
{
    PsScoreTransaction *transaction;
    PsScores *disk_scores;
    PsScoreTransactionResult transaction_status;
    PsScoreFileResult score_status;
    PsScoreTransitionState state;
    PsHistoryRecoveryResult history_status;
    PsTransactionCommitResult result =
        PS_TRANSACTIONCOMMIT_ERROR;
    int already_saved = 0;
    if (!valid_arguments(
            output,
            scores,
            history,
            score_path,
            history_path,
            transaction_path
        )) {
        return PS_TRANSACTIONCOMMIT_INVALID;
    }
    transaction = malloc(sizeof(*transaction));
    disk_scores = malloc(sizeof(*disk_scores));
    if (!transaction || !disk_scores) {
        free(transaction);
        free(disk_scores);
        return PS_TRANSACTIONCOMMIT_ERROR;
    }
    transaction_status = ps_scoretransaction_load(
        transaction,
        transaction_path
    );
    if (transaction_status ==
        PS_SCORETRANSACTION_NOT_FOUND) {
        result = PS_TRANSACTIONCOMMIT_NONE;
        goto cleanup;
    }
    if (transaction_status !=
        PS_SCORETRANSACTION_OK) {
        result = transaction_status ==
                 PS_SCORETRANSACTION_INVALID
            ? PS_TRANSACTIONCOMMIT_INVALID
            : PS_TRANSACTIONCOMMIT_ERROR;
        goto cleanup;
    }
    ps_scores_init(disk_scores);
    score_status = ps_scores_load(
        disk_scores,
        score_path
    );
    if (score_status != PS_SCOREFILE_OK &&
        score_status != PS_SCOREFILE_NOT_FOUND) {
        result = score_status == PS_SCOREFILE_INVALID
            ? PS_TRANSACTIONCOMMIT_INVALID
            : PS_TRANSACTIONCOMMIT_PENDING;
        goto cleanup;
    }
    state = ps_scoretransition_state(
        &transaction->transition,
        disk_scores
    );
    if (state == PS_SCORETRANSITION_INVALID) {
        result = PS_TRANSACTIONCOMMIT_INVALID;
        goto cleanup;
    }
    if (state == PS_SCORETRANSITION_CONFLICT) {
        result = PS_TRANSACTIONCOMMIT_CONFLICT;
        goto cleanup;
    }
    if (!ps_scoretransition_equal(
            scores,
            &transaction->transition.before
        ) &&
        !ps_scoretransition_equal(
            scores,
            &transaction->transition.after
        )) {
        result = PS_TRANSACTIONCOMMIT_CONFLICT;
        goto cleanup;
    }
    if (state == PS_SCORETRANSITION_BEFORE &&
        ps_scoretransition_equal(
            scores,
            &transaction->transition.after
        )) {
        result = PS_TRANSACTIONCOMMIT_CONFLICT;
        goto cleanup;
    }
    result = inspect_history(
        history,
        &transaction->entry,
        history_path,
        &already_saved
    );
    if (result != PS_TRANSACTIONCOMMIT_DONE) {
        if (result == PS_TRANSACTIONCOMMIT_ERROR) {
            result = PS_TRANSACTIONCOMMIT_PENDING;
        }
        goto cleanup;
    }
    if (already_saved &&
        state == PS_SCORETRANSITION_BEFORE) {
        result = PS_TRANSACTIONCOMMIT_CONFLICT;
        goto cleanup;
    }
    if (state == PS_SCORETRANSITION_BEFORE) {
        if (ps_scores_save(
                &transaction->transition.after,
                score_path
            ) != PS_SCOREFILE_OK) {
            result = PS_TRANSACTIONCOMMIT_PENDING;
            goto cleanup;
        }
    }
    *scores = transaction->transition.after;
    history_status = ps_historyrecovery_save(
        history,
        &transaction->entry,
        history_path
    );
    if (history_status != PS_HISTORYRECOVERY_SAVED &&
        history_status !=
            PS_HISTORYRECOVERY_ALREADY_SAVED) {
        if (history_status ==
            PS_HISTORYRECOVERY_CONFLICT) {
            result = PS_TRANSACTIONCOMMIT_CONFLICT;
        } else if (history_status ==
                   PS_HISTORYRECOVERY_INVALID) {
            result = PS_TRANSACTIONCOMMIT_INVALID;
        } else {
            result = PS_TRANSACTIONCOMMIT_PENDING;
        }
        goto cleanup;
    }
    if (ps_scoretransaction_remove(
            transaction,
            transaction_path
        ) != PS_SCORETRANSACTION_OK) {
        result = PS_TRANSACTIONCOMMIT_PENDING;
        goto cleanup;
    }
    result = PS_TRANSACTIONCOMMIT_DONE;
cleanup:
    if (result == PS_TRANSACTIONCOMMIT_DONE) {
        ps_style_write(output, PS_STYLE_SUCCESS, "Transação competitiva concluída.\n"
            "Pontuação e histórico guardados.\n");
    } else if (
        result == PS_TRANSACTIONCOMMIT_PENDING
    ) {
        ps_style_write(output, PS_STYLE_WARNING, "A transação necessita de recuperação.\n"
            "Não inicie outra partida competitiva.\n");
    } else if (
        result == PS_TRANSACTIONCOMMIT_CONFLICT ||
        result == PS_TRANSACTIONCOMMIT_INVALID
    ) {
        ps_style_write(output, PS_STYLE_ERROR, "Foram detetados dados incompatíveis.\n"
            "A recuperação foi interrompida.\n");
    }
    fflush(output);
    free(transaction);
    free(disk_scores);
    return result;
}
PsTransactionCommitResult ps_transactioncommit_execute(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const PsScoreTransaction *transaction,
    const char *score_path,
    const char *history_path,
    const char *transaction_path
)
{
    PsScoreTransactionResult status;
    PsScores *disk_scores;
    PsScoreFileResult score_status;
    PsTransactionCommitResult result;
    int already_saved = 0;
    if (!valid_arguments(
            output,
            scores,
            history,
            score_path,
            history_path,
            transaction_path
        ) ||
        !ps_scoretransaction_validate(transaction)) {
        return PS_TRANSACTIONCOMMIT_INVALID;
    }
    result = inspect_history(
        history,
        &transaction->entry,
        history_path,
        &already_saved
    );
    if (result != PS_TRANSACTIONCOMMIT_DONE) {
        return result;
    }
    disk_scores = malloc(sizeof(*disk_scores));
    if (!disk_scores) {
        return PS_TRANSACTIONCOMMIT_ERROR;
    }
    ps_scores_init(disk_scores);
    score_status = ps_scores_load(
        disk_scores,
        score_path
    );
    if (score_status != PS_SCOREFILE_OK &&
        score_status != PS_SCOREFILE_NOT_FOUND) {
        free(disk_scores);
        return PS_TRANSACTIONCOMMIT_ERROR;
    }
    if (already_saved) {
        if (!ps_scoretransition_equal(
                disk_scores,
                &transaction->transition.after
            ) ||
            !ps_scoretransition_equal(
                scores,
                disk_scores
            )) {
            free(disk_scores);
            return PS_TRANSACTIONCOMMIT_CONFLICT;
        }
    } else if (
        !ps_scoretransition_equal(
            disk_scores,
            &transaction->transition.before
        ) ||
        !ps_scoretransition_equal(
            scores,
            disk_scores
        )
    ) {
        free(disk_scores);
        return PS_TRANSACTIONCOMMIT_CONFLICT;
    }
    free(disk_scores);
    status = ps_scoretransaction_save(
        transaction,
        transaction_path
    );
    if (status != PS_SCORETRANSACTION_OK) {
        if (status == PS_SCORETRANSACTION_EXISTS) {
            return PS_TRANSACTIONCOMMIT_CONFLICT;
        }
        if (status == PS_SCORETRANSACTION_INVALID) {
            return PS_TRANSACTIONCOMMIT_INVALID;
        }
        return PS_TRANSACTIONCOMMIT_ERROR;
    }
    return ps_transactioncommit_recover(
        output,
        scores,
        history,
        score_path,
        history_path,
        transaction_path
    );
}