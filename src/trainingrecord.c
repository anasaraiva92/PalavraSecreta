#include "trainingrecord.h"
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
PsHistoryRecordResult ps_trainingrecord_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display,
    PsHistory *history,
    const char *history_path
)
{
    PsHistoryEntry entry;
    char identifier[PS_MATCHID_CAPACITY];
    time_t moment;
    if (!input ||
        !output ||
        !session ||
        !display ||
        !valid_history(history) ||
        !history_path ||
        history_path[0] == '\0' ||
        strlen(history_path) > 4096) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (!session->game.training ||
        session->game.state != PS_GAME_PLAYING) {
        fputs(
            "Não existe uma nova partida de treino para registar.\n",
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
            "Não foi possível identificar o treino.\n",
            output
        );
        return PS_HISTORYRECORD_ERROR;
    }
    if (!ps_training_play(
            input,
            output,
            session,
            display
        )) {
        return PS_HISTORYRECORD_ERROR;
    }
    if (session->game.state != PS_GAME_WON &&
        session->game.state != PS_GAME_ABANDONED) {
        return PS_HISTORYRECORD_ERROR;
    }
    moment = time(NULL);
    if (moment == (time_t)-1 ||
        !ps_history_from_solo(
            &entry,
            session,
            moment,
            0
        )) {
        fputs(
            "Não foi possível construir o registo do treino.\n",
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