#ifndef PS_SCORETRANSITION_H
#define PS_SCORETRANSITION_H
#include "scores.h"
typedef enum {
    PS_SCORETRANSITION_INVALID = -2,
    PS_SCORETRANSITION_CONFLICT = -1,
    PS_SCORETRANSITION_BEFORE = 0,
    PS_SCORETRANSITION_AFTER = 1
} PsScoreTransitionState;
typedef struct {
    PsScores before;
    PsScores after;
    char winner[PS_SCORE_NAME_CAPACITY];
} PsScoreTransition;
int ps_scoretransition_valid_scores(
    const PsScores *scores
);
int ps_scoretransition_equal(
    const PsScores *first,
    const PsScores *second
);
int ps_scoretransition_prepare(
    PsScoreTransition *transition,
    const PsScores *scores,
    const char *winner
);
int ps_scoretransition_validate(
    const PsScoreTransition *transition
);
PsScoreTransitionState ps_scoretransition_state(
    const PsScoreTransition *transition,
    const PsScores *current
);
#endif