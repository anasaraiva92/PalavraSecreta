#include "historyfilter.h"
#include "input.h"
#include "unicode.h"
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
static int same_name(
    const char *first,
    const char *second
)
{
    char a[PS_HISTORY_NAME_CAPACITY];
    char b[PS_HISTORY_NAME_CAPACITY];
    if (first == NULL || second == NULL) {
        return 0;
    }
    if (!ps_utf8_lower(first, a, sizeof(a)) ||
        !ps_utf8_lower(second, b, sizeof(b))) {
        return 0;
    }
    ps_trim(a);
    ps_trim(b);
    return strcmp(a, b) == 0;
}
void ps_history_filter_init(
    PsHistoryFilter *filter
)
{
    if (filter == NULL) {
        return;
    }
    memset(filter, 0, sizeof(*filter));
    filter->mode = PS_HISTORY_FILTER_ANY;
    filter->result = PS_HISTORY_FILTER_ANY;
    filter->difficulty = PS_HISTORY_FILTER_ANY;
    filter->category = PS_HISTORY_FILTER_ANY;
    filter->newest_first = 1;
}
int ps_history_filter_valid(
    const PsHistoryFilter *filter
)
{
    if (filter == NULL) {
        return 0;
    }
    if (memchr(
            filter->player,
            '\0',
            sizeof(filter->player)
        ) == NULL) {
        return 0;
    }
    if (filter->player[0] != '\0' &&
        !ps_validate_name(filter->player)) {
        return 0;
    }
    if (filter->mode != PS_HISTORY_FILTER_ANY &&
        filter->mode != PS_HISTORY_SOLO &&
        filter->mode != PS_HISTORY_DUO &&
        filter->mode != PS_HISTORY_TRAINING) {
        return 0;
    }
    if (filter->result != PS_HISTORY_FILTER_ANY &&
        filter->result != PS_GAME_WON &&
        filter->result != PS_GAME_LOST &&
        filter->result != PS_GAME_ABANDONED) {
        return 0;
    }
    if (filter->difficulty != PS_HISTORY_FILTER_ANY &&
        filter->difficulty != PS_UI_EASY &&
        filter->difficulty != PS_UI_MEDIUM &&
        filter->difficulty != PS_UI_HARD) {
        return 0;
    }
    if (filter->category != PS_HISTORY_FILTER_ANY &&
        (filter->category < PS_CATEGORY_ALL ||
         filter->category >= PS_CATEGORY_COUNT)) {
        return 0;
    }
    return filter->newest_first == 0 ||
           filter->newest_first == 1;
}
int ps_history_filter_player(
    PsHistoryFilter *filter,
    const char *player
)
{
    char temporary[PS_HISTORY_NAME_CAPACITY];
    if (filter == NULL ||
        player == NULL ||
        strlen(player) >= sizeof(temporary)) {
        return 0;
    }
    strcpy(temporary, player);
    ps_trim(temporary);
    if (temporary[0] != '\0' &&
        !ps_validate_name(temporary)) {
        return 0;
    }
    strcpy(filter->player, temporary);
    return 1;
}
static int matches_valid(
    const PsHistoryFilter *filter,
    const PsHistoryEntry *entry
)
{
    if (entry == NULL ||
        !ps_history_validate(entry)) {
        return 0;
    }
    if (filter->player[0] != '\0') {
        if (!same_name(
                filter->player,
                entry->player
            ) &&
            !same_name(
                filter->player,
                entry->opponent
            )) {
            return 0;
        }
    }
    if (filter->mode != PS_HISTORY_FILTER_ANY &&
        filter->mode != (int)entry->mode) {
        return 0;
    }
    if (filter->result != PS_HISTORY_FILTER_ANY &&
        filter->result != (int)entry->result) {
        return 0;
    }
    if (filter->difficulty != PS_HISTORY_FILTER_ANY &&
        filter->difficulty != (int)entry->difficulty) {
        return 0;
    }
    if (filter->category != PS_HISTORY_FILTER_ANY &&
        filter->category != (int)entry->category) {
        return 0;
    }
    return 1;
}
int ps_history_filter_matches(
    const PsHistoryFilter *filter,
    const PsHistoryEntry *entry
)
{
    if (!ps_history_filter_valid(filter)) {
        return 0;
    }
    return matches_valid(filter, entry);
}
size_t ps_history_filter_count(
    const PsHistory *history,
    const PsHistoryFilter *filter
)
{
    size_t i;
    size_t matches = 0;
    size_t count;
    if (!ps_history_filter_valid(filter)) {
        return 0;
    }
    count = ps_history_count(history);
    for (i = 0; i < count; ++i) {
        if (matches_valid(
                filter,
                ps_history_at(history, i)
            )) {
            matches++;
        }
    }
    return matches;
}
typedef struct {
    size_t index;
    const char *timestamp;
} PsHistorySortItem;
static int compare_oldest_first(
    const void *left,
    const void *right
)
{
    const PsHistorySortItem *a = left;
    const PsHistorySortItem *b = right;
    int order = strcmp(a->timestamp, b->timestamp);
    if (order < 0) {
        return -1;
    }
    if (order > 0) {
        return 1;
    }
    /*
     * Preserve insertion order when timestamps
     * are identical.
     */
    if (a->index < b->index) {
        return -1;
    }
    if (a->index > b->index) {
        return 1;
    }
    return 0;
}
static int compare_newest_first(
    const void *left,
    const void *right
)
{
    return compare_oldest_first(right, left);
}
size_t ps_history_filter_collect(
    const PsHistory *history,
    const PsHistoryFilter *filter,
    size_t *indices,
    size_t capacity
)
{
    size_t count;
    size_t position;
    size_t matched = 0;
    size_t written;
    PsHistorySortItem *items;
    if (!ps_history_filter_valid(filter) ||
        indices == NULL ||
        capacity == 0) {
        return 0;
    }
    count = ps_history_count(history);
    if (count == 0 ||
        count > SIZE_MAX / sizeof(*items)) {
        return 0;
    }
    items = malloc(count * sizeof(*items));
    if (items == NULL) {
        return 0;
    }
    /*
     * Collect every matching record before sorting.
     * Capacity limits the returned results, not the
     * set of records considered for chronological order.
     */
    for (position = 0; position < count; ++position) {
        const PsHistoryEntry *entry =
            ps_history_at(history, position);
        if (matches_valid(filter, entry)) {
            items[matched].index = position;
            items[matched].timestamp = entry->timestamp;
            matched++;
        }
    }
    if (matched > 1) {
        qsort(
            items,
            matched,
            sizeof(*items),
            filter->newest_first
                ? compare_newest_first
                : compare_oldest_first
        );
    }
    written = matched < capacity
        ? matched
        : capacity;
    for (position = 0; position < written; ++position) {
        indices[position] = items[position].index;
    }
    free(items);
    return written;
}