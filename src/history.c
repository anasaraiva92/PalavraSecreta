#include "history.h"
#include "input.h"
#include "unicode.h"
#include "scores.h"
#include <stdlib.h>
#include <string.h>
static int terminal_result(PsGameState result)
{
    return result == PS_GAME_WON ||
           result == PS_GAME_LOST ||
           result == PS_GAME_ABANDONED;
}
static int valid_mode(PsHistoryMode mode)
{
    return mode == PS_HISTORY_SOLO ||
           mode == PS_HISTORY_DUO ||
           mode == PS_HISTORY_TRAINING;
}
static int valid_name(const char *name)
{
    return name != NULL &&
           strlen(name) < PS_HISTORY_NAME_CAPACITY &&
           ps_validate_name(name);
}
static int valid_date(const char *date)
{
    size_t i;
    unsigned int year;
    unsigned int month;
    unsigned int day;
    unsigned int hour;
    unsigned int minute;
    unsigned int second;
    unsigned int maximum;
    static const unsigned int days[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };
    if (date == NULL || strlen(date) != 19) {
        return 0;
    }
    for (i = 0; i < 19; ++i) {
        if (i == 4 || i == 7) {
            if (date[i] != '-') {
                return 0;
            }
        } else if (i == 10) {
            if (date[i] != ' ') {
                return 0;
            }
        } else if (i == 13 || i == 16) {
            if (date[i] != ':') {
                return 0;
            }
        } else if (date[i] < '0' || date[i] > '9') {
            return 0;
        }
    }
    year = (unsigned int)(
        (date[0] - '0') * 1000 +
        (date[1] - '0') * 100 +
        (date[2] - '0') * 10 +
        (date[3] - '0')
    );
    month = (unsigned int)(
        (date[5] - '0') * 10 +
        (date[6] - '0')
    );
    day = (unsigned int)(
        (date[8] - '0') * 10 +
        (date[9] - '0')
    );
    hour = (unsigned int)(
        (date[11] - '0') * 10 +
        (date[12] - '0')
    );
    minute = (unsigned int)(
        (date[14] - '0') * 10 +
        (date[15] - '0')
    );
    second = (unsigned int)(
        (date[17] - '0') * 10 +
        (date[18] - '0')
    );
    if (year == 0 ||
        month < 1 || month > 12 ||
        hour > 23 ||
        minute > 59 ||
        second > 60) {
        return 0;
    }
    maximum = days[month - 1];
    if (month == 2 &&
        year % 4 == 0 &&
        (year % 100 != 0 || year % 400 == 0)) {
        maximum = 29;
    }
    return day >= 1 && day <= maximum;
}
static int terminated(
    const char *text,
    size_t capacity
)
{
    return memchr(text, '\0', capacity) != NULL;
}
static int valid_history(const PsHistory *history)
{
    if (history == NULL ||
        history->count > history->capacity ||
        history->capacity > PS_HISTORY_MAX_RECORDS) {
        return 0;
    }
    if (history->capacity == 0) {
        return history->entries == NULL;
    }
    return history->entries != NULL;
}
void ps_history_init(PsHistory *history)
{
    if (history != NULL) {
        history->entries = NULL;
        history->count = 0;
        history->capacity = 0;
    }
}
void ps_history_free(PsHistory *history)
{
    if (history != NULL) {
        free(history->entries);
        ps_history_init(history);
    }
}
size_t ps_history_count(const PsHistory *history)
{
    if (!valid_history(history)) {
        return 0;
    }
    return history->count;
}
const PsHistoryEntry *ps_history_at(
    const PsHistory *history,
    size_t index
)
{
    if (!valid_history(history) ||
        index >= history->count) {
        return NULL;
    }
    return &history->entries[index];
}
int ps_history_timestamp(
    time_t moment,
    char *output,
    size_t capacity
)
{
    struct tm *local;
    if (output == NULL || capacity == 0) {
        return 0;
    }
    output[0] = '\0';
    if (capacity < 20) {
        return 0;
    }
    local = localtime(&moment);
    if (local == NULL) {
        return 0;
    }
    if (strftime(
            output,
            capacity,
            "%Y-%m-%d %H:%M:%S",
            local
        ) != 19 ||
        !valid_date(output)) {
        output[0] = '\0';
        return 0;
    }
    return 1;
}
const char *ps_history_mode_name(
    PsHistoryMode mode
)
{
    switch (mode) {
        case PS_HISTORY_SOLO:
            return "Individual";
        case PS_HISTORY_DUO:
            return "Dois jogadores";
        case PS_HISTORY_TRAINING:
            return "Treino";
        default:
            return "Desconhecido";
    }
}
const char *ps_history_result_name(
    PsGameState result
)
{
    switch (result) {
        case PS_GAME_WON:
            return "Vitória";
        case PS_GAME_LOST:
            return "Derrota";
        case PS_GAME_ABANDONED:
            return "Abandono";
        case PS_GAME_PLAYING:
            return "Em curso";
        default:
            return "Desconhecido";
    }
}
int ps_history_validate(
    const PsHistoryEntry *entry
)
{
    PsSoloDifficulty config;
    size_t length;
    const char *expected_winner = "";
    if (entry == NULL) {
        return 0;
    }
    if (!terminated(
            entry->timestamp,
            sizeof(entry->timestamp)
        ) ||
        !terminated(
            entry->player,
            sizeof(entry->player)
        ) ||
        !terminated(
            entry->opponent,
            sizeof(entry->opponent)
        ) ||
        !terminated(
            entry->winner,
            sizeof(entry->winner)
        ) ||
        !terminated(
            entry->secret,
            sizeof(entry->secret)
        )) {
        return 0;
    }
    if (!terminated(
            entry->match_id,
            sizeof(entry->match_id)
        )) {
        return 0;
    }
    if (entry->match_id[0] != '\0' &&
        !ps_matchid_validate(entry->match_id)) {
        return 0;
    }
    if (!valid_date(entry->timestamp) ||
        !valid_mode(entry->mode) ||
        !terminal_result(entry->result) ||
        !valid_name(entry->player) ||
        !ps_solo_difficulty(
            entry->difficulty,
            &config
        )) {
        return 0;
    }
    if (entry->category < PS_CATEGORY_ALL ||
        entry->category >= PS_CATEGORY_COUNT) {
        return 0;
    }
    if (!ps_validate_secret(
            entry->secret,
            config.minimum,
            config.maximum
        )) {
        return 0;
    }
    length = ps_utf8_length(entry->secret);
    if (entry->word_attempts > entry->attempts ||
        entry->errors > entry->attempts) {
        return 0;
    }
    if (entry->mode == PS_HISTORY_TRAINING) {
        if (entry->points != 0 ||
            entry->hints > length) {
            return 0;
        }
    } else {
        if (entry->errors > config.max_errors ||
            entry->hints > config.max_hints) {
            return 0;
        }
        if (entry->result == PS_GAME_LOST &&
            entry->errors != config.max_errors) {
            return 0;
        }
        if (entry->result != PS_GAME_LOST &&
            entry->errors >= config.max_errors) {
            return 0;
        }
    }
    if (entry->mode == PS_HISTORY_DUO) {
        if (!valid_name(entry->opponent) ||
            !ps_duo_names_valid(
                entry->player,
                entry->opponent
            ) ||
            entry->category != PS_CATEGORY_ALL) {
            return 0;
        }
        if (entry->result == PS_GAME_WON) {
            expected_winner = entry->player;
        } else if (entry->result == PS_GAME_LOST) {
            expected_winner = entry->opponent;
        }
    } else {
        if (entry->opponent[0] != '\0') {
            return 0;
        }
        if (entry->result == PS_GAME_WON) {
            expected_winner = entry->player;
        }
    }
    if (entry->mode == PS_HISTORY_TRAINING &&
        entry->result == PS_GAME_LOST) {
        return 0;
    }
    if (strcmp(entry->winner, expected_winner) != 0) {
        return 0;
    }
    if (entry->points != 0) {
        if (entry->points != PS_SCORE_WIN_POINTS ||
            expected_winner[0] == '\0' ||
            entry->mode == PS_HISTORY_TRAINING) {
            return 0;
        }
    }
    return 1;
}
int ps_history_add(
    PsHistory *history,
    const PsHistoryEntry *entry
)
{
    PsHistoryEntry copy;
    PsHistoryEntry *new_entries;
    size_t new_capacity;
    if (!valid_history(history) ||
        !ps_history_validate(entry) ||
        history->count >= PS_HISTORY_MAX_RECORDS) {
        return 0;
    }
    if (entry->match_id[0] != '\0' &&
        ps_history_find_id(
            history,
            entry->match_id
        ) != NULL) {
        return 0;
    }
    copy = *entry;
    if (history->count == history->capacity) {
        new_capacity = history->capacity == 0
            ? 16
            : history->capacity * 2;
        if (new_capacity > PS_HISTORY_MAX_RECORDS) {
            new_capacity = PS_HISTORY_MAX_RECORDS;
        }
        new_entries = realloc(
            history->entries,
            new_capacity * sizeof(*new_entries)
        );
        if (new_entries == NULL) {
            return 0;
        }
        history->entries = new_entries;
        history->capacity = new_capacity;
    }
    history->entries[history->count] = copy;
    history->count++;
    return 1;
}
static int fill_game(
    PsHistoryEntry *entry,
    const PsGame *game,
    time_t moment
)
{
    if (game == NULL ||
        !terminal_result(game->state) ||
        game->length == 0 ||
        game->length > PS_GAME_MAX_LETTERS ||
        !ps_history_timestamp(
            moment,
            entry->timestamp,
            sizeof(entry->timestamp)
        ) ||
        !ps_game_secret(
            game,
            entry->secret,
            sizeof(entry->secret)
        )) {
        return 0;
    }
    entry->result = game->state;
    entry->errors = game->errors;
    entry->attempts = game->attempts;
    entry->word_attempts = game->word_attempts;
    entry->hints = game->hints_used;
    return 1;
}
int ps_history_from_solo(
    PsHistoryEntry *entry,
    const PsSoloSession *session,
    time_t moment,
    unsigned long points
)
{
    PsHistoryEntry temporary = {0};
    if (entry == NULL ||
        session == NULL ||
        !terminated(
            session->player,
            sizeof(session->player)
        ) ||
        !valid_name(session->player)) {
        return 0;
    }
    temporary.mode = session->game.training
        ? PS_HISTORY_TRAINING
        : PS_HISTORY_SOLO;
    temporary.category = session->category;
    temporary.difficulty = session->difficulty;
    temporary.points = points;
    strcpy(temporary.player, session->player);
    if (!fill_game(
            &temporary,
            &session->game,
            moment
        )) {
        return 0;
    }
    if (temporary.result == PS_GAME_WON) {
        strcpy(
            temporary.winner,
            temporary.player
        );
    }
    if (!ps_history_validate(&temporary)) {
        return 0;
    }
    *entry = temporary;
    return 1;
}
int ps_history_from_duo(
    PsHistoryEntry *entry,
    const PsGame *game,
    const char *guesser,
    const char *chooser,
    PsUiDifficulty difficulty,
    time_t moment,
    unsigned long points
)
{
    PsHistoryEntry temporary = {0};
    if (entry == NULL ||
        game == NULL ||
        game->training ||
        !valid_name(guesser) ||
        !valid_name(chooser) ||
        !ps_duo_names_valid(guesser, chooser)) {
        return 0;
    }
    temporary.mode = PS_HISTORY_DUO;
    temporary.category = PS_CATEGORY_ALL;
    temporary.difficulty = difficulty;
    temporary.points = points;
    strcpy(temporary.player, guesser);
    strcpy(temporary.opponent, chooser);
    if (!fill_game(
            &temporary,
            game,
            moment
        )) {
        return 0;
    }
    if (temporary.result == PS_GAME_WON) {
        strcpy(temporary.winner, guesser);
    } else if (temporary.result == PS_GAME_LOST) {
        strcpy(temporary.winner, chooser);
    }
    if (!ps_history_validate(&temporary)) {
        return 0;
    }
    *entry = temporary;
    return 1;
}
int ps_history_assign_id(PsHistoryEntry *entry)
{
    char identifier[PS_MATCHID_CAPACITY];
    if (entry == NULL ||
        !ps_history_validate(entry)) {
        return 0;
    }
    /*
     * Preserve an existing valid identifier.
     * Repeated calls must not change identity.
     */
    if (entry->match_id[0] != '\0') {
        return 1;
    }
    if (!ps_matchid_generate(
            identifier,
            sizeof(identifier)
        )) {
        return 0;
    }
    memcpy(
        entry->match_id,
        identifier,
        sizeof(identifier)
    );
    return 1;
}
const PsHistoryEntry *ps_history_find_id(
    const PsHistory *history,
    const char *identifier
)
{
    size_t i;
    if (!valid_history(history) ||
        !ps_matchid_validate(identifier)) {
        return NULL;
    }
    for (i = 0; i < history->count; ++i) {
        const PsHistoryEntry *entry =
            &history->entries[i];
        if (!terminated(
                entry->match_id,
                sizeof(entry->match_id)
            )) {
            continue;
        }
        if (ps_matchid_equal(
                entry->match_id,
                identifier
            )) {
            return entry;
        }
    }
    return NULL;
}
