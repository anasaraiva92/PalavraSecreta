#ifndef PS_DUO_H
#define PS_DUO_H
#include <stdio.h>
#include <stddef.h>
#include "solo.h"
#include "game.h"
typedef struct {
    char players[2][PS_SOLO_NAME_CAPACITY];
    size_t chooser;
    size_t guesser;
    unsigned int rounds_completed;
    unsigned int victories[2];
    PsUiDifficulty difficulty;
    PsGame game;
    int configured;
    int round_ready;
} PsDuoSession;
int ps_duo_init(
    PsDuoSession *session,
    const char *player1,
    const char *player2,
    PsUiDifficulty difficulty
);
int ps_duo_names_valid(
    const char *player1,
    const char *player2
);
const char *ps_duo_chooser(
    const PsDuoSession *session
);
const char *ps_duo_guesser(
    const PsDuoSession *session
);
int ps_duo_start_round(
    PsDuoSession *session,
    const char *secret
);
int ps_duo_prepare(
    FILE *input,
    FILE *output,
    PsDuoSession *session
);
int ps_duo_prepare_round(
    FILE *input,
    FILE *output,
    PsDuoSession *session
);
#endif