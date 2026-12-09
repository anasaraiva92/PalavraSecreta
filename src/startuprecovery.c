#include "style.h"
#include "startuprecovery.h"
#include "scorefile.h"
#include "historyfile.h"
#include "pathguard.h"
#include "matchid.h"
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif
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
static int valid_paths(
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path
)
{
    const char *paths[4] = {
        score_path,
        history_path,
        pending_path,
        transaction_path
    };
    size_t i;
    size_t j;
    for (i = 0; i < 4; ++i) {
        if (!paths[i] ||
            !paths[i][0] ||
            strlen(paths[i]) > 4096) {
            return 0;
        }
    }
    for (i = 0; i < 4; ++i) {
        for (j = i + 1; j < 4; ++j) {
            if (!ps_pathguard_pair_safe(
                    paths[i], paths[j])) {
                return 0;
            }
        }
    }
    return 1;
}
/*
 * Return 0 if the temporary file is absent.
 * Return 1 if present.
 * Return -1 if its state cannot be determined.
 */
static int temporary_status(const char *path)
{
#ifdef _WIN32
    char temporary[4101];
    DWORD attributes;
    DWORD error;
    size_t length = strlen(path);
    if (length > 4096) {
        return -1;
    }
    memcpy(temporary, path, length);
    memcpy(temporary + length, ".tmp", 5);
    attributes = GetFileAttributesA(temporary);
    if (attributes != INVALID_FILE_ATTRIBUTES) {
        return 1;
    }
    error = GetLastError();
    if (error == ERROR_FILE_NOT_FOUND) {
        return 0;
    }
    return -1;
#else
    (void)path;
    return -1;
#endif
}
static int needs_migration(const PsHistory *history)
{
    size_t i;
    for (i = 0; i < history->count; ++i) {
        if (!ps_matchid_validate(
                history->entries[i].match_id)) {
            return 1;
        }
    }
    return 0;
}
PsStartupRecoveryResult ps_startuprecovery_run(
    FILE *output,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path,
    PsStartupRecoveryReport *report
)
{
    PsScores *loaded_scores = NULL;
    PsScoreTransaction *transaction = NULL;
    PsHistory loaded_history;
    PsHistoryEntry pending;
    PsScoreFileResult score_status;
    PsHistoryFileResult history_status;
    PsPendingResult pending_status;
    PsScoreTransactionResult transaction_status;
    PsStartupRecoveryReport local_report = {0};
    PsStartupRecoveryResult result =
        PS_STARTUPRECOVERY_ERROR;
    if (report) {
        *report = local_report;
    }
    if (!output ||
        !scores ||
        !valid_history(history) ||
        !valid_paths(
            score_path,
            history_path,
            pending_path,
            transaction_path)) {
        return PS_STARTUPRECOVERY_INVALID;
    }
    ps_history_init(&loaded_history);
    loaded_scores = malloc(sizeof(*loaded_scores));
    transaction = malloc(sizeof(*transaction));
    if (!loaded_scores || !transaction) {
        goto cleanup;
    }
    ps_scores_init(loaded_scores);
    /*
     * Validate both journals before modifying
     * permanent files.
     */
    transaction_status = ps_scoretransaction_load(
        transaction,
        transaction_path
    );
    pending_status = ps_pending_load(
        &pending,
        pending_path
    );
    if ((transaction_status != PS_SCORETRANSACTION_OK &&
         transaction_status !=
             PS_SCORETRANSACTION_NOT_FOUND) ||
        (pending_status != PS_PENDING_OK &&
         pending_status != PS_PENDING_NOT_FOUND)) {
        ps_style_write(output, PS_STYLE_ERROR, "Existem operações pendentes inválidas "
            "ou inacessíveis.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    if (transaction_status == PS_SCORETRANSACTION_OK &&
        pending_status == PS_PENDING_OK) {
        ps_style_write(output, PS_STYLE_ERROR, "Foram encontradas duas operações "
            "pendentes em simultâneo.\n"
            "É necessária uma verificação dos dados.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    if (pending_status == PS_PENDING_OK &&
        pending.points != 0) {
        ps_style_write(output, PS_STYLE_ERROR, "O registo pendente contém pontos "
            "competitivos incompatíveis.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    /*
     * Do not discard temporary files left behind
     * during any persistence operation.
     */
    if (temporary_status(score_path) != 0 ||
        temporary_status(history_path) != 0 ||
        temporary_status(transaction_path) != 0 ||
        temporary_status(pending_path) != 0) {
        ps_style_write(output, PS_STYLE_WARNING, "Existem ficheiros temporários por verificar "
            "ou não foi possível verificar o seu estado.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    score_status = ps_scores_load(
        loaded_scores,
        score_path
    );
    if (score_status != PS_SCOREFILE_OK &&
        score_status != PS_SCOREFILE_NOT_FOUND) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível carregar as pontuações.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    history_status = ps_history_load(
        &loaded_history,
        history_path
    );
    if (history_status != PS_HISTORYFILE_OK &&
        history_status != PS_HISTORYFILE_NOT_FOUND) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível carregar o histórico.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    /*
     * Migration is only performed when there are
     * no unresolved operations.
     */
    if (needs_migration(&loaded_history)) {
        PsHistoryMigrationResult migration;
        if (transaction_status == PS_SCORETRANSACTION_OK ||
            pending_status == PS_PENDING_OK) {
            ps_style_write(output, PS_STYLE_WARNING, "O histórico necessita de migração "
                "e existem operações pendentes.\n");
            result = PS_STARTUPRECOVERY_BLOCKED;
            goto cleanup;
        }
        migration = ps_history_migrate(
            &loaded_history,
            history_path,
            &local_report.migrated
        );
        if (migration != PS_HISTORYMIGRATION_MIGRATED &&
            migration != PS_HISTORYMIGRATION_UNCHANGED) {
            ps_style_write(output, PS_STYLE_ERROR, "Não foi possível migrar o histórico.\n");
            result = PS_STARTUPRECOVERY_BLOCKED;
            goto cleanup;
        }
    }
    if (transaction_status == PS_SCORETRANSACTION_OK) {
        PsTransactionCommitResult recovered;
        recovered = ps_transactioncommit_recover(
            output,
            loaded_scores,
            &loaded_history,
            score_path,
            history_path,
            transaction_path
        );
        if (recovered != PS_TRANSACTIONCOMMIT_DONE) {
            result = PS_STARTUPRECOVERY_BLOCKED;
            goto cleanup;
        }
        local_report.transaction_recovered = 1;
    }
    if (pending_status == PS_PENDING_OK) {
        PsPendingResult recovered;
        recovered = ps_pending_recover(
            &loaded_history,
            pending_path,
            history_path
        );
        if (recovered != PS_PENDING_OK) {
            result = PS_STARTUPRECOVERY_BLOCKED;
            goto cleanup;
        }
        local_report.history_recovered = 1;
        ps_style_write(output, PS_STYLE_SUCCESS, "Partida pendente recuperada com sucesso.\n");
    }
    /*
     * Confirm that both journals have disappeared.
     */
    if (ps_scoretransaction_load(
            transaction,
            transaction_path) !=
            PS_SCORETRANSACTION_NOT_FOUND ||
        ps_pending_load(
            &pending,
            pending_path) !=
            PS_PENDING_NOT_FOUND) {
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    /*
     * Never delete leftover temporary files
     * automatically.
     */
    if (temporary_status(score_path) != 0 ||
        temporary_status(history_path) != 0 ||
        temporary_status(pending_path) != 0 ||
        temporary_status(transaction_path) != 0) {
        ps_style_write(output, PS_STYLE_WARNING, "Existem ficheiros temporários por verificar.\n");
        result = PS_STARTUPRECOVERY_BLOCKED;
        goto cleanup;
    }
    *scores = *loaded_scores;
    ps_history_free(history);
    *history = loaded_history;
    ps_history_init(&loaded_history);
    if (local_report.migrated != 0 ||
        local_report.transaction_recovered ||
        local_report.history_recovered) {
        result = PS_STARTUPRECOVERY_RECOVERED;
        ps_style_write(output, PS_STYLE_SUCCESS, "Recuperação inicial concluída.\n");
    } else {
        result = PS_STARTUPRECOVERY_READY;
    }
    ps_style_write(output, PS_STYLE_SUCCESS, "Dados carregados. Aplicação pronta.\n");
cleanup:
    if (result < 0) {
        ps_style_write(output, PS_STYLE_WARNING, "Não inicie novas partidas enquanto "
            "o problema não estiver resolvido.\n");
    }
    if (report) {
        *report = local_report;
    }
    fflush(output);
    ps_history_free(&loaded_history);
    free(loaded_scores);
    free(transaction);
    return result;
}