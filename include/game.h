#ifndef PS_GAME_H
#define PS_GAME_H
#include <stddef.h>
#include <stdint.h>
#define PS_GAME_MAX_LETTERS 64
#define PS_GAME_MAX_WORD_BYTES 257
#define PS_GAME_MAX_GUESSES 64
#define PS_GAME_MAX_ERRORS 100
#define PS_GAME_MAX_HINTS 64
typedef enum {
    PS_GAME_PLAYING = 0,
    PS_GAME_WON,
    PS_GAME_LOST,
    PS_GAME_ABANDONED
} PsGameState;
typedef enum {
    PS_MOVE_INVALID = 0,
    PS_MOVE_CORRECT,
    PS_MOVE_WRONG,
    PS_MOVE_REPEATED,
    PS_MOVE_WON,
    PS_MOVE_LOST,
    PS_MOVE_HINT,
    PS_MOVE_NO_HINTS,
    PS_MOVE_FINISHED
} PsMoveResult;
typedef struct {
    uint32_t secret[PS_GAME_MAX_LETTERS];
    unsigned char revealed[PS_GAME_MAX_LETTERS];
    uint32_t guesses[PS_GAME_MAX_GUESSES];
    size_t length;
    size_t guess_count;
    size_t revealed_count;
    unsigned int errors;
    unsigned int max_errors;
    unsigned int hints_used;
    unsigned int max_hints;
    unsigned int attempts;
    unsigned int word_attempts;
    int training;
    PsGameState state;
} PsGame;
int ps_game_init(
    PsGame *game,
    const char *word,
    unsigned int max_errors,
    unsigned int max_hints,
    int training
);
PsMoveResult ps_game_guess_letter(
    PsGame *game,
    uint32_t letter
);
PsMoveResult ps_game_guess_word(
    PsGame *game,
    const char *word
);
PsMoveResult ps_game_hint(PsGame *game);
int ps_game_abandon(PsGame *game);
int ps_game_mask(
    const PsGame *game,
    char *output,
    size_t capacity
);
int ps_game_description(
    const PsGame *game,
    char *output,
    size_t capacity
);
int ps_game_secret(
    const PsGame *game,
    char *output,
    size_t capacity
);
unsigned int ps_game_errors_remaining(
    const PsGame *game
);
unsigned int ps_game_hints_remaining(
    const PsGame *game
);
int ps_game_has_guessed(
    const PsGame *game,
    uint32_t letter
);
#endif