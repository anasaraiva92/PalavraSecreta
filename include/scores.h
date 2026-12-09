#ifndef PS_SCORES_H
#define PS_SCORES_H
#include <stddef.h>
#define PS_SCORE_NAME_CAPACITY 128
#define PS_SCORE_MAX_PLAYERS 1000
#define PS_SCORE_WIN_POINTS 10UL
#define PS_SCORE_TOP_LIMIT 10
typedef struct {
    char name[PS_SCORE_NAME_CAPACITY];
    unsigned long points;
    unsigned long wins;
} PsScoreEntry;
typedef struct {
    PsScoreEntry entries[PS_SCORE_MAX_PLAYERS];
    size_t count;
} PsScores;
void ps_scores_init(PsScores *scores);
size_t ps_scores_count(const PsScores *scores);
const PsScoreEntry *ps_scores_find(
    const PsScores *scores,
    const char *name
);
int ps_scores_register(
    PsScores *scores,
    const char *name
);
int ps_scores_record_win(
    PsScores *scores,
    const char *name
);
size_t ps_scores_top(
    const PsScores *scores,
    PsScoreEntry *output,
    size_t capacity
);
#endif