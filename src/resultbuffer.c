#include "style.h"
#include "resultbuffer.h"
#include "matchid.h"
#include <string.h>
void ps_resultbuffer_init(PsResultBuffer *buffer)
{
    if (buffer) memset(buffer, 0, sizeof(*buffer));
}
void ps_resultbuffer_clear(PsResultBuffer *buffer)
{
    ps_resultbuffer_init(buffer);
}
int ps_resultbuffer_store_history(PsResultBuffer *buffer, const PsHistoryEntry *entry)
{
    if (!buffer || buffer->occupied || !entry || entry->points != 0 ||
        !ps_history_validate(entry) || !ps_matchid_validate(entry->match_id)) return 0;
    buffer->entry = *entry;
    buffer->competitive = 0;
    buffer->occupied = 1;
    return 1;
}
int ps_resultbuffer_store_transaction(PsResultBuffer *buffer, const PsScoreTransaction *transaction)
{
    if (!buffer || buffer->occupied || !transaction ||
        !ps_scoretransaction_validate(transaction)) return 0;
    buffer->transaction = *transaction;
    buffer->entry = transaction->entry;
    buffer->competitive = 1;
    buffer->occupied = 1;
    return 1;
}
#include "transactioncommit.h"
#include "historycommit.h"
#include "historyrecovery.h"
#include "pending.h"
#include "pathguard.h"
#include <stdlib.h>
int ps_resultbuffer_retry(PsResultBuffer *buffer, FILE *output,
    PsScores *scores, PsHistory *history, const char *score_path,
    const char *history_path, const char *pending_path,
    const char *transaction_path)
{
    const char *paths[] = {score_path, history_path, pending_path, transaction_path};
    PsScoreTransaction *journal;
    PsHistoryEntry pending;
    PsScoreTransactionResult ts;
    PsPendingResult ps;
    size_t i, j;
    int saved = 0;
    if (!buffer || !buffer->occupied || !output || !scores || !history) return 0;
    if (!ps_history_validate(&buffer->entry) || !ps_matchid_validate(buffer->entry.match_id)) return 0;
    for (i = 0; i < 4; ++i) {
        if (!paths[i] || !paths[i][0] || strlen(paths[i]) > PS_PATHGUARD_LIMIT - 4) return 0;
        for (j = 0; j < i; ++j) if (!ps_pathguard_pair_safe(paths[i], paths[j])) return 0;
    }
    journal = malloc(sizeof(*journal));
    if (!journal) return 0;
    ts = ps_scoretransaction_load(journal, transaction_path);
    ps = ps_pending_load(&pending, pending_path);
    if (buffer->competitive) {
        if (ps != PS_PENDING_NOT_FOUND || !ps_scoretransaction_validate(&buffer->transaction) ||
            !ps_historyrecovery_equal(&buffer->entry, &buffer->transaction.entry)) goto cleanup;
        if (ts == PS_SCORETRANSACTION_OK && ps_scoretransaction_equal(journal, &buffer->transaction)) {
            saved = ps_transactioncommit_recover(output, scores, history, score_path,
                history_path, transaction_path) == PS_TRANSACTIONCOMMIT_DONE;
        } else if (ts == PS_SCORETRANSACTION_NOT_FOUND) {
            saved = ps_transactioncommit_execute(output, scores, history, &buffer->transaction,
                score_path, history_path, transaction_path) == PS_TRANSACTIONCOMMIT_DONE;
        }
    } else {
        if (ts != PS_SCORETRANSACTION_NOT_FOUND || buffer->entry.points != 0) goto cleanup;
        if (ps == PS_PENDING_OK && ps_historyrecovery_equal(&pending, &buffer->entry)) {
            saved = ps_pending_recover(history, pending_path, history_path) == PS_PENDING_OK;
        } else if (ps == PS_PENDING_NOT_FOUND) {
            saved = ps_historycommit_save(output, history, &buffer->entry, pending_path,
                history_path) == PS_HISTORYCOMMIT_SAVED;
        }
    }
cleanup:
    free(journal);
    if (saved) {
        ps_resultbuffer_clear(buffer);
        ps_style_write(output, PS_STYLE_SUCCESS, "Nova tentativa concluída. Resultado guardado.\n");
    } else {
        ps_style_write(output, PS_STYLE_WARNING, "Nova tentativa sem confirmação de gravação.\n");
        ps_resultbuffer_message(buffer, output, pending_path, transaction_path);
    }
    fflush(output);
    return saved;
}

void ps_resultbuffer_message(const PsResultBuffer *buffer, FILE *output,
    const char *pending_path, const char *transaction_path)
{
    PsHistoryEntry pending;
    PsScoreTransaction *journal;
    int confirmed = 0;
    if (!buffer || !buffer->occupied || !output) return;
    if (pending_path && transaction_path &&
        ps_pathguard_pair_safe(pending_path, transaction_path)) {
        if (buffer->competitive) {
            journal = malloc(sizeof(*journal));
            if (journal) {
                confirmed = ps_scoretransaction_load(journal, transaction_path) ==
                    PS_SCORETRANSACTION_OK &&
                    ps_scoretransaction_equal(journal, &buffer->transaction);
                free(journal);
            }
        } else {
            confirmed = ps_pending_load(&pending, pending_path) == PS_PENDING_OK &&
                ps_historyrecovery_equal(&pending, &buffer->entry);
        }
    }
    if (confirmed) {
        ps_style_write(output, PS_STYLE_WARNING, "Resultado em memória e registo de recuperação confirmado em disco.\n"
              "A gravação definitiva ainda não está confirmada.\n");
    } else {
        ps_style_write(output, PS_STYLE_ERROR, "Resultado conservado em memória. Proteção em disco não confirmada.\n"
              "Não encerre a aplicação antes de tentar recuperar o resultado.\n");
    }
    ps_style_write(output, PS_STYLE_WARNING, "Resolva a gravação antes de iniciar outra partida.\n");
    fflush(output);
}