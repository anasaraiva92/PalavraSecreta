#include "pathguard.h"
#include "historyrecord.h"
#include "input.h"
#include <string.h>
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
static int terminal(PsGameState state)
{
    return state == PS_GAME_WON ||
           state == PS_GAME_LOST ||
           state == PS_GAME_ABANDONED;
}
PsHistoryRecordResult ps_historyrecord_append(
    FILE *output,
    PsHistory *history,
    const PsHistoryEntry *entry,
    const char *history_path
)
{
    size_t previous_count;
    if (!output ||
        !valid_history(history) ||
        !valid_path(history_path) ||
        !ps_history_validate(entry)) {
        return PS_HISTORYRECORD_ERROR;
    }
    previous_count = history->count;
    if (!ps_history_add(history, entry)) {
        fputs(
            "Não foi possível preparar o registo do histórico.\n",
            output
        );
        return PS_HISTORYRECORD_ERROR;
    }
    if (ps_history_save(history, history_path) !=
        PS_HISTORYFILE_OK) {
        history->count = previous_count;
        fputs(
            "Não foi possível guardar o histórico.\n",
            output
        );
        fputs(
            "Os registos anteriores foram preservados.\n",
            output
        );
        fflush(output);
        return PS_HISTORYRECORD_ERROR;
    }
    fputs(
        "Partida registada no histórico.\n",
        output
    );
    fflush(output);
    return PS_HISTORYRECORD_SAVED;
}
PsHistoryRecordResult ps_historyrecord_solo(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsScores *scores,
    const char *score_path,
    PsHistory *history,
    const char *history_path,
    PsCompetitionResult *competition_result
)
{
    PsHistoryEntry entry;
    char identifier[PS_MATCHID_CAPACITY];
    PsCompetitionResult result;
    unsigned long points = 0;
    time_t moment;
    if (competition_result) {
        *competition_result = PS_COMPETITION_ERROR;
    }
    if (!input ||
        !output ||
        !session ||
        !display ||
        !scores ||
        !competition_result ||
        !valid_history(history) ||
        !valid_path(score_path) ||
        !valid_path(history_path) ||
        !ps_pathguard_pair_safe(score_path, history_path) ||
        scores->count > PS_SCORE_MAX_PLAYERS) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (session->game.training ||
        session->game.state != PS_GAME_PLAYING) {
        fputs(
            "Não existe uma nova partida individual para registar.\n",
            output
        );
        return PS_HISTORYRECORD_NOT_PLAYED;
    }
    if (!ps_matchid_generate(
            identifier,
            sizeof(identifier)
        ) ||
        ps_history_find_id(
            history,
            identifier
        ) != NULL) {
        fputs(
            "Não foi possível identificar a partida.\n",
            output
        );
        return PS_HISTORYRECORD_ERROR;
    }
    result = ps_competition_solo(
        input,
        output,
        session,
        display,
        scores,
        score_path
    );
    *competition_result = result;
    if (!terminal(session->game.state)) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (result == PS_COMPETITION_SAVED) {
        points = PS_SCORE_WIN_POINTS;
    }
    moment = time(NULL);
    if (moment == (time_t)-1 ||
        !ps_history_from_solo(
            &entry,
            session,
            moment,
            points
        )) {
        fputs(
            "Não foi possível construir o registo da partida.\n",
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