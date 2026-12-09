#ifndef PS_SOLO_H
#define PS_SOLO_H
#include <stdio.h>
#include <stddef.h>
#include "dictionary.h"
#include "game.h"
#include "ui.h"
#define PS_SOLO_NAME_CAPACITY 128
typedef struct {
    size_t minimum;
    size_t maximum;
    unsigned int max_errors;
    unsigned int max_hints;
    const char *label;
} PsSoloDifficulty;
typedef struct {
    char player[PS_SOLO_NAME_CAPACITY];
    PsCategory category;
    PsUiDifficulty difficulty;
    PsGame game;
} PsSoloSession;
int ps_solo_difficulty(
    PsUiDifficulty difficulty,
    PsSoloDifficulty *config
);
int ps_solo_start(
    PsSoloSession *session,
    const PsDictionary *dictionary,
    const char *player,
    PsCategory category,
    PsUiDifficulty difficulty
);
int ps_solo_prepare(
    FILE *input,
    FILE *output,
    const PsDictionary *dictionary,
    PsSoloSession *session
);
#endif