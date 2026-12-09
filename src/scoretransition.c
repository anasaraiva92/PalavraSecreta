#include "scoretransition.h"
#include "input.h"
#include <limits.h>
#include <stdlib.h>
#include <string.h>
int ps_scoretransition_valid_scores(
    const PsScores *scores
)
{
    size_t i;
    if (!scores ||
        scores->count > PS_SCORE_MAX_PLAYERS) {
        return 0;
    }
    for (i = 0; i < scores->count; ++i) {
        const PsScoreEntry *entry =
            &scores->entries[i];
        if (!memchr(
                entry->name,
                '\0',
                sizeof(entry->name)
            ) ||
            !ps_validate_name(entry->name) ||
            strpbrk(entry->name, "\t\r\n") ||
            entry->wins >
                ULONG_MAX / PS_SCORE_WIN_POINTS ||
            entry->points !=
                entry->wins * PS_SCORE_WIN_POINTS) {
            return 0;
        }
    }
    for (i = 0; i < scores->count; ++i) {
        if (ps_scores_find(
                scores,
                scores->entries[i].name
            ) != &scores->entries[i]) {
            return 0;
        }
    }
    return 1;
}
int ps_scoretransition_equal(
    const PsScores *first,
    const PsScores *second
)
{
    size_t i;
    if (!ps_scoretransition_valid_scores(first) ||
        !ps_scoretransition_valid_scores(second) ||
        first->count != second->count) {
        return 0;
    }
    for (i = 0; i < first->count; ++i) {
        const PsScoreEntry *a =
            &first->entries[i];
        const PsScoreEntry *b =
            &second->entries[i];
        if (strcmp(a->name, b->name) != 0 ||
            a->points != b->points ||
            a->wins != b->wins) {
            return 0;
        }
    }
    return 1;
}
int ps_scoretransition_prepare(
    PsScoreTransition *transition,
    const PsScores *scores,
    const char *winner
)
{
    PsScoreTransition *temporary;
    if (!transition ||
        !ps_scoretransition_valid_scores(scores) ||
        !winner ||
        strlen(winner) >= PS_SCORE_NAME_CAPACITY ||
        !ps_validate_name(winner)) {
        return 0;
    }
    temporary = calloc(1, sizeof(*temporary));
    if (!temporary) {
        return 0;
    }
    temporary->before = *scores;
    temporary->after = *scores;
    strcpy(temporary->winner, winner);
    if (!ps_scores_record_win(
            &temporary->after,
            temporary->winner
        ) ||
        !ps_scoretransition_valid_scores(
            &temporary->after
        )) {
        free(temporary);
        return 0;
    }
    *transition = *temporary;
    free(temporary);
    return 1;
}
int ps_scoretransition_validate(
    const PsScoreTransition *transition
)
{
    PsScores *expected;
    int valid;
    if (!transition ||
        !memchr(
            transition->winner,
            '\0',
            sizeof(transition->winner)
        ) ||
        !ps_validate_name(transition->winner) ||
        !ps_scoretransition_valid_scores(
            &transition->before
        ) ||
        !ps_scoretransition_valid_scores(
            &transition->after
        )) {
        return 0;
    }
    expected = malloc(sizeof(*expected));
    if (!expected) {
        return 0;
    }
    *expected = transition->before;
    valid =
        ps_scores_record_win(
            expected,
            transition->winner
        ) &&
        ps_scoretransition_equal(
            expected,
            &transition->after
        );
    free(expected);
    return valid;
}
PsScoreTransitionState ps_scoretransition_state(
    const PsScoreTransition *transition,
    const PsScores *current
)
{
    if (!ps_scoretransition_validate(transition) ||
        !ps_scoretransition_valid_scores(current)) {
        return PS_SCORETRANSITION_INVALID;
    }
    if (ps_scoretransition_equal(
            current,
            &transition->before
        )) {
        return PS_SCORETRANSITION_BEFORE;
    }
    if (ps_scoretransition_equal(
            current,
            &transition->after
        )) {
        return PS_SCORETRANSITION_AFTER;
    }
    return PS_SCORETRANSITION_CONFLICT;
}