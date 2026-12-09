#include "duosession.h"
#include "duoplay.h"
#include "pathguard.h"
#include "pending.h"
#include "scoretransaction.h"
#include "matchid.h"
#include "ui.h"
#include <stdlib.h>
#include <string.h>
static int valid_paths(const char *paths[4])
{
    for (size_t i = 0; i < 4; i++) {
        if (!paths[i] || !paths[i][0] ||
            strlen(paths[i]) > 4096) {
            return 0;
        }
        for (size_t j = i + 1; j < 4; j++) {
            if (!paths[j] ||
                !ps_pathguard_pair_safe(paths[i], paths[j])) {
                return 0;
            }
        }
    }
    return 1;
}
static int valid_history(const PsHistory *history)
{
    if (!history ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS ||
        history->count >= PS_HISTORY_MAX_RECORDS ||
        (history->capacity == 0 && history->entries) ||
        (history->capacity != 0 && !history->entries)) {
        return 0;
    }
    for (size_t i = 0; i < history->count; i++) {
        if (!ps_history_validate(&history->entries[i]) ||
            !ps_matchid_validate(history->entries[i].match_id)) {
            return 0;
        }
    }
    return 1;
}
static PsDuoSessionResult check_pending(
    const char *pending_path,
    const char *transaction_path)
{
    PsHistoryEntry pending;
    PsScoreTransaction *transaction =
        malloc(sizeof(*transaction));
    if (!transaction) {
        return PS_DUOSESSION_INTERRUPTED;
    }
    PsScoreTransactionResult status =
        ps_scoretransaction_load(transaction, transaction_path);
    free(transaction);
    if (status != PS_SCORETRANSACTION_NOT_FOUND ||
        ps_pending_load(&pending, pending_path) !=
            PS_PENDING_NOT_FOUND) {
        return PS_DUOSESSION_BLOCKED;
    }
    return PS_DUOSESSION_FINISHED;
}
PsDuoSessionResult ps_duosession_run(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    PsHistory *history,
    const char *score_path,
    const char *history_path,
    const char *pending_path,
    const char *transaction_path, PsResultBuffer *buffer)
{
    const char *paths[4] = {
        score_path, history_path,
        pending_path, transaction_path
    };
    if (!buffer) return PS_DUOSESSION_INVALID;
    if (buffer->occupied) {
        fputs("Existe um resultado em memória por guardar.\n", output ? output : stderr);
        return PS_DUOSESSION_BLOCKED;
    }
    if (!input || !output || !session ||
        !display ||
        (!ps_display_is_visual(display) &&
         !ps_display_is_accessible(display)) ||
        !ps_scoretransition_valid_scores(scores) ||
        !valid_history(history) ||
        !valid_paths(paths)) {
        return PS_DUOSESSION_INVALID;
    }
    PsDuoSessionResult status =
        check_pending(pending_path, transaction_path);
    if (status != PS_DUOSESSION_FINISHED) {
        fputs(
            "Não é possível iniciar a sessão.\n"
            "Verifique as operações pendentes.\n",
            output);
        fflush(output);
        return status;
    }
    if (!ps_duo_prepare(input, output, session)) {
        fputs("Preparação da sessão cancelada.\n", output);
        fflush(output);
        return PS_DUOSESSION_CANCELLED;
    }
    for (;;) {
        status = check_pending(
            pending_path, transaction_path);
        if (status != PS_DUOSESSION_FINISHED) {
            fputs("Sessão interrompida.\n", output);
            ps_duoplay_scoreboard(output, session);
            fflush(output);
            return status;
        }
        if (!ps_duo_prepare_round(input, output, session)) {
            fputs("Preparação da partida cancelada.\n", output);
            break;
        }
        PsDuoCommitResult result = ps_duocommit_round(
            input, output, session, display,
            scores, history, score_path,
            history_path, pending_path, transaction_path, buffer);
        if (result != PS_SOLOCOMMIT_SAVED) {
            fputs(
                "Sessão interrompida por falha de registo.\n"
                "Não serão iniciadas novas partidas.\n",
                output);
            if (result == PS_SOLOCOMMIT_PENDING) {
                fputs(
                    "Existe uma operação pendente de recuperação.\n",
                    output);
            }
            ps_duoplay_scoreboard(output, session);
            fflush(output);
            if (result == PS_SOLOCOMMIT_BLOCKED ||
                result == PS_SOLOCOMMIT_PENDING) {
                return PS_DUOSESSION_BLOCKED;
            }
            return PS_DUOSESSION_INTERRUPTED;
        }
        fprintf(output,
            "\nFunções trocadas para a próxima partida.\n"
            "Quem escolhe: %s.\n"
            "Quem tenta descobrir: %s.\n",
            ps_duo_chooser(session),
            ps_duo_guesser(session));
        fputs(
            "\nContinuar a sessão?\n"
            "1. Jogar outra partida.\n"
            "0. Terminar sessão.\n",
            output);
        char transition_message[512];
        int transition_length = snprintf(
            transition_message,
            sizeof(transition_message),
            "Funções trocadas para a próxima partida. "
            "Quem escolhe: %s. "
            "Quem tenta descobrir: %s. ",
            ps_duo_chooser(session),
            ps_duo_guesser(session)
        );
        if (transition_length > 0 &&
            (size_t)transition_length <
                sizeof(transition_message)) {
            (void)ps_ui_information_add(
                output,
                transition_message
            );
        }
        ps_ui_menu_begin(
            output,
            "Continuar a sessão? "
        );
        ps_ui_menu_add(
            output, 1, "Jogar outra partida"
        );
        ps_ui_menu_add(
            output, 0, "Terminar sessão"
        );
        ps_ui_menu_finish();
        int option;
        if (!ps_ui_read_option(
                input, output, 0, 1, &option) ||
            option == 0) {
            break;
        }
    }
    fputs("\nSessão de dois jogadores terminada.\n", output);
    ps_duoplay_scoreboard(output, session);
    fputs("Regresso ao menu principal.\n", output);
    fflush(output);
    return PS_DUOSESSION_FINISHED;
}