#include "style.h"
#include "trainingcommit.h"
#include "saveguard.h"
#include "pathguard.h"
#include "input.h"
#include "matchid.h"
#include <string.h>
#include <stdlib.h>
#include "scoretransaction.h"
#include <time.h>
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
PsTrainingCommitResult ps_trainingcommit_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsHistory *history,
    const char *pending_path,
    const char *history_path,
    const char *score_path,
    const char *transaction_path, PsResultBuffer *buffer
)
{
    PsHistoryEntry entry;
    PsHistoryEntry existing;
    PsPendingResult pending_status;
    PsHistoryCommitResult result;
    PsScoreTransaction *transaction;
    PsScoreTransactionResult transaction_status;
    char identifier[PS_MATCHID_CAPACITY];
    size_t i;
    if (!buffer) return PS_TRAININGCOMMIT_INVALID;
    if (buffer->occupied) {
        ps_style_write(output ? output : stderr, PS_STYLE_WARNING, "Nova partida bloqueada: existe um resultado em memória por guardar.\n");
        return PS_TRAININGCOMMIT_BLOCKED;
    }
    if (!input ||
        !output ||
        !session ||
        !display ||
        !valid_history(history) ||
        !valid_path(pending_path) ||
        !valid_path(history_path) ||
        !valid_path(score_path) ||
        !valid_path(transaction_path) ||
        !ps_pathguard_pair_safe(pending_path, history_path) ||
        !ps_pathguard_pair_safe(pending_path, score_path) ||
        !ps_pathguard_pair_safe(pending_path, transaction_path) ||
        !ps_pathguard_pair_safe(history_path, score_path) ||
        !ps_pathguard_pair_safe(history_path, transaction_path) ||
        !ps_pathguard_pair_safe(score_path, transaction_path) ||
        (!ps_display_is_visual(display) &&
         !ps_display_is_accessible(display))) {
        return PS_TRAININGCOMMIT_INVALID;
    }
    if (!session->game.training ||
        session->game.state != PS_GAME_PLAYING) {
        ps_style_write(output, PS_STYLE_WARNING, "Não existe um novo treino para realizar.\n");
        return PS_TRAININGCOMMIT_NOT_PLAYED;
    }
    if (!memchr(
            session->player,
            '\0',
            sizeof(session->player)
        ) ||
        !ps_validate_name(session->player)) {
        return PS_TRAININGCOMMIT_INVALID;
    }
    for (i = 0; i < history->count; ++i) {
        if (!ps_history_validate(
                &history->entries[i]
            ) ||
            !ps_matchid_validate(
                history->entries[i].match_id
            )) {
            ps_style_write(output, PS_STYLE_WARNING, "O histórico necessita de migração ou validação.\n");
            return PS_TRAININGCOMMIT_INVALID;
        }
    }
    transaction = malloc(sizeof(*transaction));
    if (!transaction) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    transaction_status = ps_scoretransaction_load(
        transaction, transaction_path
    );
    free(transaction);
    if (transaction_status != PS_SCORETRANSACTION_NOT_FOUND) {
        ps_style_write(output, PS_STYLE_WARNING, "Existe uma transação competitiva por resolver.\n"
              "Resolva a recuperação antes de iniciar outro treino.\n");
        fflush(output);
        return PS_TRAININGCOMMIT_BLOCKED;
    }
    pending_status = ps_pending_load(
        &existing,
        pending_path
    );
    if (pending_status != PS_PENDING_NOT_FOUND) {
        ps_style_write(output, PS_STYLE_WARNING, "Existe uma situação pendente por resolver.\n");
        ps_style_write(output, PS_STYLE_WARNING, "Resolva a recuperação antes de iniciar outro treino.\n");
        fflush(output);
        return PS_TRAININGCOMMIT_BLOCKED;
    }
    if (!ps_saveguard_check(output, history, score_path, history_path,
                            pending_path, transaction_path)) {
        return PS_TRAININGCOMMIT_BLOCKED;
    }
    if (!ps_matchid_generate(
            identifier,
            sizeof(identifier)
        ) ||
        ps_history_find_id(
            history,
            identifier
        ) != NULL) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    if (!ps_training_play(
            input,
            output,
            session,
            display
        )) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    if (session->game.state != PS_GAME_WON &&
        session->game.state != PS_GAME_ABANDONED) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    if (!ps_history_from_solo(
            &entry,
            session,
            time(NULL),
            0
        )) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    memcpy(
        entry.match_id,
        identifier,
        sizeof(identifier)
    );
    if (!ps_resultbuffer_store_history(buffer, &entry)) {
        return PS_TRAININGCOMMIT_ERROR;
    }
    result = ps_historycommit_save(
        output,
        history,
        &entry,
        pending_path,
        history_path
    );
    if (result == PS_HISTORYCOMMIT_SAVED) {
        ps_resultbuffer_clear(buffer);
        return PS_TRAININGCOMMIT_SAVED;
    }
    ps_resultbuffer_message(buffer, output, pending_path, transaction_path);
    if (result == PS_HISTORYCOMMIT_PENDING) {
        return PS_TRAININGCOMMIT_PENDING;
    }
    if (result == PS_HISTORYCOMMIT_BLOCKED) {
        return PS_TRAININGCOMMIT_BLOCKED;
    }
    if (result == PS_HISTORYCOMMIT_INVALID) {
        return PS_TRAININGCOMMIT_INVALID;
    }
    return PS_TRAININGCOMMIT_ERROR;
}