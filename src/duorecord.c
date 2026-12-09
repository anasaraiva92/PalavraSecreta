#include "pathguard.h"
#include "duorecord.h"
#include "duoplay.h"
#include "ui.h"
#include <string.h>
#include <time.h>
#include <limits.h>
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
static int valid_arguments(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path
)
{
    if (!input ||
        !output ||
        !session ||
        !display ||
        !scores ||
        !valid_history(history) ||
        !valid_path(score_path) ||
        !valid_path(history_path) ||
        !ps_pathguard_pair_safe(score_path, history_path) ||
        scores->count > PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return 0;
    }
    return 1;
}
PsHistoryRecordResult ps_duorecord_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path,
    PsCompetitionResult *competition_result
)
{
    char guesser[PS_SOLO_NAME_CAPACITY];
    char chooser[PS_SOLO_NAME_CAPACITY];
    PsUiDifficulty difficulty;
    PsHistoryEntry entry;
    char identifier[PS_MATCHID_CAPACITY];
    PsCompetitionResult result;
    unsigned int previous_rounds;
    unsigned long points = 0;
    time_t moment;
    if (competition_result) {
        *competition_result = PS_COMPETITION_ERROR;
    }
    if (!competition_result ||
        !valid_arguments(
            input,
            output,
            session,
            display,
            scores,
            score_path,
            history,
            history_path
        )) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (!session->configured ||
        !session->round_ready ||
        session->game.state != PS_GAME_PLAYING) {
        fputs(
            "Não existe uma nova ronda para registar.\n",
            output
        );
        return PS_HISTORYRECORD_NOT_PLAYED;
    }
    if (session->chooser >= 2 ||
        session->guesser >= 2 ||
        session->chooser == session->guesser ||
        session->game.training ||
        session->rounds_completed == UINT_MAX ||
        session->victories[0] == UINT_MAX ||
        session->victories[1] == UINT_MAX) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (!memchr(
            session->players[0],
            '\0',
            sizeof(session->players[0])
        ) ||
        !memchr(
            session->players[1],
            '\0',
            sizeof(session->players[1])
        ) ||
        !ps_duo_names_valid(
            session->players[0],
            session->players[1]
        )) {
        return PS_HISTORYRECORD_ERROR;
    }
    /*
     * Preservar os papeis antes de executar a ronda.
     * O modulo competitivo troca os papeis no final.
     */
    strcpy(
        guesser,
        session->players[session->guesser]
    );
    strcpy(
        chooser,
        session->players[session->chooser]
    );
    difficulty = session->difficulty;
    previous_rounds = session->rounds_completed;
    if (!ps_matchid_generate(
            identifier,
            sizeof(identifier)
        ) ||
        ps_history_find_id(
            history,
            identifier
        ) != NULL) {
        fputs(
            "Não foi possível identificar a ronda.\n",
            output
        );
        return PS_HISTORYRECORD_ERROR;
    }
    result = ps_duocompetition_round(
        input,
        output,
        session,
        display,
        scores,
        score_path
    );
    *competition_result = result;
    if (session->rounds_completed !=
            previous_rounds + 1 ||
        session->round_ready) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (session->game.state != PS_GAME_WON &&
        session->game.state != PS_GAME_LOST &&
        session->game.state != PS_GAME_ABANDONED) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (result == PS_COMPETITION_SAVED) {
        points = PS_SCORE_WIN_POINTS;
    }
    moment = time(NULL);
    if (moment == (time_t)-1 ||
        !ps_history_from_duo(
            &entry,
            &session->game,
            guesser,
            chooser,
            difficulty,
            moment,
            points
        )) {
        fputs(
            "Não foi possível construir o registo da ronda.\n",
            output
        );
        return PS_HISTORYRECORD_ERROR;
    }
    memcpy(
        entry.match_id,
        identifier,
        sizeof(identifier)
    );
    return ps_historyrecord_append(
        output,
        history,
        &entry,
        history_path
    );
}
int ps_duorecord_session(
    FILE *input,
    FILE *output,
    PsDuoSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path
)
{
    int option;
    PsCompetitionResult competition_result;
    PsHistoryRecordResult record_result;
    if (!valid_arguments(
            input,
            output,
            session,
            display,
            scores,
            score_path,
            history,
            history_path
        )) {
        return 0;
    }
    if (!ps_duo_prepare(
            input,
            output,
            session
        )) {
        return 0;
    }
    for (;;) {
        if (!ps_duo_prepare_round(
                input,
                output,
                session
            )) {
            break;
        }
        record_result = ps_duorecord_round(
            input,
            output,
            session,
            display,
            scores,
            score_path,
            history,
            history_path,
            &competition_result
        );
        if (record_result != PS_HISTORYRECORD_SAVED ||
            competition_result == PS_COMPETITION_ERROR) {
            fputs(
                "Sessão interrompida por erro de registo.\n",
                output
            );
            ps_duoplay_scoreboard(
                output,
                session
            );
            return 0;
        }
        fputs(
            "\n1. Jogar outra ronda.\n"
            "0. Terminar sessão.\n",
            output
        );
        if (!ps_ui_read_option(
                input,
                output,
                0,
                1,
                &option
            ) ||
            option == 0) {
            break;
        }
    }
    fputs(
        "\nSessão de dois jogadores terminada.\n",
        output
    );
    ps_duoplay_scoreboard(
        output,
        session
    );
    fputs(
        "Regresso ao menu principal.\n",
        output
    );
    fflush(output);
    return 1;
}