#ifndef PS_HISTORY_H
#define PS_HISTORY_H
#include <stddef.h>
#include <time.h>
#include "solo.h"
#include "duo.h"
#include "matchid.h"
#define PS_HISTORY_NAME_CAPACITY 128
#define PS_HISTORY_DATE_CAPACITY 32
#define PS_HISTORY_MAX_RECORDS 100000
typedef enum {
    PS_HISTORY_SOLO = 1,
    PS_HISTORY_DUO = 2,
    PS_HISTORY_TRAINING = 3
} PsHistoryMode;
typedef struct {
    char timestamp[PS_HISTORY_DATE_CAPACITY];
    PsHistoryMode mode;
    char player[PS_HISTORY_NAME_CAPACITY];
    char opponent[PS_HISTORY_NAME_CAPACITY];
    char winner[PS_HISTORY_NAME_CAPACITY];
    PsCategory category;
    PsUiDifficulty difficulty;
    char secret[PS_GAME_MAX_WORD_BYTES];
    PsGameState result;
    unsigned int errors;
    unsigned int attempts;
    unsigned int word_attempts;
    unsigned int hints;
    unsigned long points;
    char match_id[PS_MATCHID_CAPACITY];
} PsHistoryEntry;
typedef struct {
    PsHistoryEntry *entries;
    size_t count;
    size_t capacity;
} PsHistory;
void ps_history_init(PsHistory *history);
void ps_history_free(PsHistory *history);
size_t ps_history_count(const PsHistory *history);
const PsHistoryEntry *ps_history_at(
    const PsHistory *history,
    size_t index
);
int ps_history_timestamp(
    time_t moment,
    char *output,
    size_t capacity
);
const char *ps_history_mode_name(
    PsHistoryMode mode
);
const char *ps_history_result_name(
    PsGameState result
);
int ps_history_validate(
    const PsHistoryEntry *entry
);
int ps_history_add(
    PsHistory *history,
    const PsHistoryEntry *entry
);
int ps_history_from_solo(
    PsHistoryEntry *entry,
    const PsSoloSession *session,
    time_t moment,
    unsigned long points
);
int ps_history_from_duo(
    PsHistoryEntry *entry,
    const PsGame *game,
    const char *guesser,
    const char *chooser,
    PsUiDifficulty difficulty,
    time_t moment,
    unsigned long points
);
int ps_history_assign_id(
    PsHistoryEntry *entry
);
const PsHistoryEntry *ps_history_find_id(
    const PsHistory *history,
    const char *identifier
);
#endif