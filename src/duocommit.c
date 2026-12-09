#include "style.h"
#include "ui.h"
#include "duocommit.h"
#include "saveguard.h"
#include "duoplay.h"
#include <limits.h>
#include "round.h"
#include "input.h"
#include "pathguard.h"
#include "matchid.h"
#include "scorefile.h"
#include "historyfile.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int valid_history(const PsHistory *history)
{
    size_t i;
    if (!history ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS ||
        history->count >= PS_HISTORY_MAX_RECORDS ||
        (history->capacity == 0 && history->entries) ||
        (history->capacity != 0 && !history->entries)) {
        return 0;
    }
    for (i = 0; i < history->count; ++i) {
        if (!ps_history_validate(&history->entries[i]) ||
            !ps_matchid_validate(
                history->entries[i].match_id
            )) {
            return 0;
        }
    }
    return 1;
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
        for (j = i + 1; j < 4; ++j) {
            if (!ps_pathguard_pair_safe(
                    paths[i], paths[j]
                )) {
                return 0;
            }
        }
    }
    return 1;
}
static int scores_match_disk(
    const PsScores *scores,
    const char *path
)
{
    PsScores *disk;
    PsScoreFileResult status;
    int equal = 0;
    disk = malloc(sizeof(*disk));
    if (!disk) {
        return 0;
    }
    ps_scores_init(disk);
    status = ps_scores_load(disk, path);
    if (status == PS_SCOREFILE_OK ||
        status == PS_SCOREFILE_NOT_FOUND) {
        equal = ps_scoretransition_equal(
            scores, disk
        );
    }
    free(disk);
    return equal;
}
static int history_matches_disk(
    const PsHistory *history,
    const char *path
)
{
    PsHistory disk;
    PsHistoryFileResult status;
    size_t i;
    int equal = 0;
    ps_history_init(&disk);
    status = ps_history_load(&disk, path);
    if (status == PS_HISTORYFILE_NOT_FOUND) {
        equal = history->count == 0;
        goto cleanup;
    }
    if (status != PS_HISTORYFILE_OK ||
        disk.count != history->count) {
        goto cleanup;
    }
    for (i = 0; i < disk.count; ++i) {
        if (!ps_historyrecovery_equal(
                &disk.entries[i],
                &history->entries[i]
            )) {
            goto cleanup;
        }
    }
    equal = 1;
cleanup:
    ps_history_free(&disk);
    return equal;
}
PsDuoCommitResult ps_duocommit_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path, PsResultBuffer *buffer
)
{
    PsHistoryEntry entry;
    PsHistoryEntry existing;
    PsScoreTransaction *transaction;
    PsScoreTransactionResult transaction_status;
    PsTransactionCommitResult result;
    PsHistoryCommitResult history_result;
    PsDuoCommitResult final_result =
        PS_SOLOCOMMIT_ERROR;
    char identifier[PS_MATCHID_CAPACITY];
    unsigned long points = 0;
    if (!buffer) return PS_SOLOCOMMIT_INVALID;
    if (buffer->occupied) {
        ps_style_write(output ? output : stderr, PS_STYLE_WARNING, "Nova partida bloqueada: existe um resultado em memória por guardar.\n");
        return PS_SOLOCOMMIT_BLOCKED;
    }
    if (!input ||
        !output ||
        !session ||
        !display ||
        !ps_scoretransition_valid_scores(scores) ||
        !valid_history(history) ||
        !valid_paths(
            score_path,
            history_path,
            pending_path,
            transaction_path
        ) ||
        (!ps_display_is_visual(display) &&
         !ps_display_is_accessible(display))) {
        return PS_SOLOCOMMIT_INVALID;
    }
    if (!session->configured || !session->round_ready || session->game.training ||
        session->game.state != PS_GAME_PLAYING) {
        ps_style_write(output, PS_STYLE_WARNING, "Não existe uma nova partida competitiva.\n");
        return PS_SOLOCOMMIT_NOT_PLAYED;
    }
    if (session->chooser >= 2 ||
        session->guesser >= 2 ||
        session->chooser == session->guesser ||
        session->rounds_completed == UINT_MAX ||
        session->victories[0] == UINT_MAX ||
        session->victories[1] == UINT_MAX ||
        !memchr(session->players[0], '\0',
                sizeof(session->players[0])) ||
        !memchr(session->players[1], '\0',
                sizeof(session->players[1])) ||
        !ps_duo_names_valid(session->players[0],
                            session->players[1])) {
        return PS_SOLOCOMMIT_INVALID;
    }
    const char *chooser = ps_duo_chooser(session);
    const char *guesser = ps_duo_guesser(session);
    transaction = malloc(sizeof(*transaction));
    if (!transaction) {
        return PS_SOLOCOMMIT_ERROR;
    }
    transaction_status = ps_scoretransaction_load(
        transaction,
        transaction_path
    );
    if (transaction_status !=
            PS_SCORETRANSACTION_NOT_FOUND ||
        ps_pending_load(
            &existing,
            pending_path
        ) != PS_PENDING_NOT_FOUND) {
        ps_style_write(output, PS_STYLE_WARNING, "Existe uma situação pendente por resolver.\n"
            "Resolva a recuperação antes de jogar.\n");
        final_result = PS_SOLOCOMMIT_BLOCKED;
        goto cleanup;
    }
    if (!scores_match_disk(scores, score_path) ||
        !history_matches_disk(history, history_path)) {
        ps_style_write(output, PS_STYLE_ERROR, "Os dados em memória e em disco são incompatíveis.\n");
        final_result = PS_SOLOCOMMIT_INVALID;
        goto cleanup;
    }
    /*
     * Confirmar antecipadamente que uma eventual
     * vitoria pode ser registada.
     */
    if (!ps_scoretransition_prepare(
            &transaction->transition,
            scores,
            guesser
        )) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível preparar a pontuação competitiva.\n");
        goto cleanup;
    }
    if (!ps_scoretransition_prepare(
            &transaction->transition,
            scores,
            chooser
        )) {
        goto cleanup;
    }
    if (!ps_saveguard_check(output, history, score_path, history_path,
                            pending_path, transaction_path)) {
        final_result = PS_SOLOCOMMIT_BLOCKED;
        goto cleanup;
    }
    if (!ps_matchid_generate(
            identifier,
            sizeof(identifier)
        ) ||
        ps_history_find_id(
            history,
            identifier
        ) != NULL) {
        goto cleanup;
    }
    if (!ps_round_play_display(
            input,
            output,
            &session->game,
            display
        )) {
        goto cleanup;
    }
    if (session->game.state == PS_GAME_WON || session->game.state == PS_GAME_LOST) {
        points = PS_SCORE_WIN_POINTS;
    } else if (
        session->game.state != PS_GAME_LOST &&
        session->game.state != PS_GAME_ABANDONED
    ) {
        goto cleanup;
    }
    if (!ps_history_from_duo(
            &entry,
            &session->game, guesser, chooser, session->difficulty,
            time(NULL),
            points
        )) {
        goto cleanup;
    }
    memcpy(
        entry.match_id,
        identifier,
        sizeof(identifier)
    );
    if (!ps_duoplay_finish_round(session)) {
        goto cleanup;
    }
    if (entry.winner[0]) {
        ps_style_printf(output, PS_STYLE_SUCCESS, "Vencedor da partida: %s.\n",
                entry.winner);
        char winner_message[512];
        int winner_length = snprintf(
            winner_message,
            sizeof(winner_message),
            "Vencedor da partida: %s. ",
            entry.winner
        );
        if (winner_length > 0 &&
            (size_t)winner_length < sizeof(winner_message)) {
            (void)ps_ui_information_add(
                output,
                winner_message
            );
        }
    } else {
        (void)ps_ui_information_add(
            output,
            "Partida sem vencedor. "
        );
    }
    ps_duoplay_scoreboard(output, session);
    if (points != 0) {
        if (!ps_scoretransaction_prepare(
                transaction,
                &entry,
                scores
            )) {
            goto cleanup;
        }
        if (!ps_resultbuffer_store_transaction(buffer, transaction)) {
            goto cleanup;
        }
        result = ps_transactioncommit_execute(
            output,
            scores,
            history,
            transaction,
            score_path,
            history_path,
            transaction_path
        );
        if (result == PS_TRANSACTIONCOMMIT_DONE) {
            final_result = PS_SOLOCOMMIT_SAVED;
        } else if (
            result == PS_TRANSACTIONCOMMIT_PENDING
        ) {
            final_result = PS_SOLOCOMMIT_PENDING;
        } else if (
            result == PS_TRANSACTIONCOMMIT_CONFLICT ||
            result == PS_TRANSACTIONCOMMIT_INVALID
        ) {
            final_result = PS_SOLOCOMMIT_INVALID;
        }
    } else {
        fputs(
            "Não foram atribuídos pontos.\n",
            output
        );
        if (!ps_resultbuffer_store_history(buffer, &entry)) {
            goto cleanup;
        }
        history_result = ps_historycommit_save(
            output,
            history,
            &entry,
            pending_path,
            history_path
        );
        if (history_result == PS_HISTORYCOMMIT_SAVED) {
            final_result = PS_SOLOCOMMIT_SAVED;
        } else if (
            history_result == PS_HISTORYCOMMIT_PENDING
        ) {
            final_result = PS_SOLOCOMMIT_PENDING;
        } else if (
            history_result == PS_HISTORYCOMMIT_BLOCKED
        ) {
            final_result = PS_SOLOCOMMIT_BLOCKED;
        } else if (
            history_result == PS_HISTORYCOMMIT_INVALID
        ) {
            final_result = PS_SOLOCOMMIT_INVALID;
        }
    }
cleanup:
    if (final_result == PS_SOLOCOMMIT_SAVED) {
        ps_resultbuffer_clear(buffer);
    }
    if (buffer->occupied) {
        ps_resultbuffer_message(buffer, output, pending_path, transaction_path);
    }
    if (final_result == PS_SOLOCOMMIT_ERROR) {
        ps_style_write(output, PS_STYLE_ERROR, "Não foi possível concluir a operação competitiva.\n");
    }
    fflush(output);
    free(transaction);
    return final_result;
}