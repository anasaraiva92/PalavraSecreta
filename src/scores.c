#include "scores.h"
#include "input.h"
#include "unicode.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
static int valid_name(const char *name)
{
    if (!name) {
        return 0;
    }
    if (strlen(name) >= PS_SCORE_NAME_CAPACITY) {
        return 0;
    }
    return ps_validate_name(name);
}
static int same_name(
    const char *first,
    const char *second
)
{
    char a[PS_SCORE_NAME_CAPACITY];
    char b[PS_SCORE_NAME_CAPACITY];
    if (!ps_utf8_lower(first, a, sizeof(a))) {
        return 0;
    }
    if (!ps_utf8_lower(second, b, sizeof(b))) {
        return 0;
    }
    return strcmp(a, b) == 0;
}
static size_t find_index(
    const PsScores *scores,
    const char *name
)
{
    size_t i;
    if (!scores || !valid_name(name)) {
        return PS_SCORE_MAX_PLAYERS;
    }
    if (scores->count > PS_SCORE_MAX_PLAYERS) {
        return PS_SCORE_MAX_PLAYERS;
    }
    for (i = 0; i < scores->count; ++i) {
        if (same_name(scores->entries[i].name, name)) {
            return i;
        }
    }
    return PS_SCORE_MAX_PLAYERS;
}
void ps_scores_init(PsScores *scores)
{
    if (scores) {
        memset(scores, 0, sizeof(*scores));
    }
}
size_t ps_scores_count(const PsScores *scores)
{
    if (!scores) {
        return 0;
    }
    if (scores->count > PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    return scores->count;
}
const PsScoreEntry *ps_scores_find(
    const PsScores *scores,
    const char *name
)
{
    size_t index = find_index(scores, name);
    if (index == PS_SCORE_MAX_PLAYERS) {
        return NULL;
    }
    return &scores->entries[index];
}
int ps_scores_register(
    PsScores *scores,
    const char *name
)
{
    PsScoreEntry *entry;
    if (!scores || !valid_name(name)) {
        return 0;
    }
    if (scores->count > PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    if (ps_scores_find(scores, name)) {
        return 1;
    }
    if (scores->count >= PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    entry = &scores->entries[scores->count];
    memset(entry, 0, sizeof(*entry));
    strcpy(entry->name, name);
    scores->count++;
    return 1;
}
int ps_scores_record_win(
    PsScores *scores,
    const char *name
)
{
    size_t index;
    PsScoreEntry *entry;
    if (!ps_scores_register(scores, name)) {
        return 0;
    }
    index = find_index(scores, name);
    if (index == PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    entry = &scores->entries[index];
    if (entry->points > ULONG_MAX - PS_SCORE_WIN_POINTS) {
        return 0;
    }
    if (entry->wins == ULONG_MAX) {
        return 0;
    }
    entry->points += PS_SCORE_WIN_POINTS;
    entry->wins++;
    return 1;
}
static int compare_entries(
    const void *left,
    const void *right
)
{
    const PsScoreEntry *a = left;
    const PsScoreEntry *b = right;
    char name_a[PS_SCORE_NAME_CAPACITY];
    char name_b[PS_SCORE_NAME_CAPACITY];
    if (a->points > b->points) {
        return -1;
    }
    if (a->points < b->points) {
        return 1;
    }
    if (
        ps_utf8_lower(a->name, name_a, sizeof(name_a)) &&
        ps_utf8_lower(b->name, name_b, sizeof(name_b))
    ) {
        return strcmp(name_a, name_b);
    }
    return strcmp(a->name, b->name);
}
size_t ps_scores_top(
    const PsScores *scores,
    PsScoreEntry *output,
    size_t capacity
)
{
    PsScoreEntry *copy;
    size_t count;
    size_t result;
    if (!scores || !output || capacity == 0) {
        return 0;
    }
    count = ps_scores_count(scores);
    if (count == 0) {
        return 0;
    }
    copy = malloc(count * sizeof(*copy));
    if (!copy) {
        return 0;
    }
    memcpy(
        copy,
        scores->entries,
        count * sizeof(*copy)
    );
    qsort(
        copy,
        count,
        sizeof(*copy),
        compare_entries
    );
    result = count;
    if (result > capacity) {
        result = capacity;
    }
    if (result > PS_SCORE_TOP_LIMIT) {
        result = PS_SCORE_TOP_LIMIT;
    }
    memcpy(
        output,
        copy,
        result * sizeof(*output)
    );
    free(copy);
    return result;
}