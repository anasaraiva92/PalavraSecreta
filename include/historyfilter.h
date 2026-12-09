#ifndef PS_HISTORYFILTER_H
#define PS_HISTORYFILTER_H
#include "history.h"
#define PS_HISTORY_FILTER_ANY (-1)
typedef struct {
    char player[PS_HISTORY_NAME_CAPACITY];
    int mode;
    int result;
    int difficulty;
    int category;
    int newest_first;
} PsHistoryFilter;
void ps_history_filter_init(
    PsHistoryFilter *filter
);
int ps_history_filter_valid(
    const PsHistoryFilter *filter
);
int ps_history_filter_player(
    PsHistoryFilter *filter,
    const char *player
);
int ps_history_filter_matches(
    const PsHistoryFilter *filter,
    const PsHistoryEntry *entry
);
size_t ps_history_filter_count(
    const PsHistory *history,
    const PsHistoryFilter *filter
);
size_t ps_history_filter_collect(
    const PsHistory *history,
    const PsHistoryFilter *filter,
    size_t *indices,
    size_t capacity
);
#endif