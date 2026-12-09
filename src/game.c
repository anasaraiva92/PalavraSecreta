#include "game.h"
#include "unicode.h"
#include <string.h>
#include <stdio.h>
#include <limits.h>
static int ps_game_valid(const PsGame *game) {
    return game &&
           game->length > 0 &&
           game->length <= PS_GAME_MAX_LETTERS &&
           game->guess_count <= PS_GAME_MAX_GUESSES &&
           game->revealed_count <= game->length;
}
static void ps_increment(unsigned int *value) {
    if (*value < UINT_MAX) {
        (*value)++;
    }
}
static int ps_append(
    char *output,
    size_t capacity,
    size_t *used,
    const char *text
) {
    size_t count = strlen(text);
    if (*used >= capacity ||
        count >= capacity - *used) {
        return 0;
    }
    memcpy(output + *used, text, count);
    *used += count;
    output[*used] = '\0';
    return 1;
}
static size_t ps_reveal(
    PsGame *game,
    uint32_t letter
) {
    size_t count = 0;
    for (size_t i = 0; i < game->length; i++) {
        if (game->secret[i] == letter &&
            !game->revealed[i]) {
            game->revealed[i] = 1;
            game->revealed_count++;
            count++;
        }
    }
    return count;
}
static PsMoveResult ps_check_state(
    PsGame *game,
    PsMoveResult result
) {
    if (game->revealed_count == game->length) {
        game->state = PS_GAME_WON;
        return PS_MOVE_WON;
    }
    if (!game->training &&
        game->errors >= game->max_errors) {
        game->state = PS_GAME_LOST;
        return PS_MOVE_LOST;
    }
    return result;
}
int ps_game_init(
    PsGame *game,
    const char *word,
    unsigned int max_errors,
    unsigned int max_hints,
    int training
) {
    if (!game ||
        !ps_word_validate(word) ||
        max_errors == 0 ||
        max_errors > PS_GAME_MAX_ERRORS ||
        max_hints > PS_GAME_MAX_HINTS) {
        return 0;
    }
    size_t length = ps_utf8_length(word);
    if (length == SIZE_MAX ||
        length < 2 ||
        length > PS_GAME_MAX_LETTERS) {
        return 0;
    }
    PsGame next = {0};
    next.length = length;
    next.max_errors = max_errors;
    next.max_hints = max_hints;
    next.training = training != 0;
    next.state = PS_GAME_PLAYING;
    const char *cursor = word;
    for (size_t i = 0; i < length; i++) {
        uint32_t cp;
        if (ps_utf8_decode(&cursor, &cp) != 1) {
            return 0;
        }
        next.secret[i] = ps_to_lower(cp);
    }
    *game = next;
    return 1;
}
int ps_game_has_guessed(
    const PsGame *game,
    uint32_t letter
) {
    if (!ps_game_valid(game)) {
        return 0;
    }
    letter = ps_to_lower(letter);
    for (size_t i = 0; i < game->guess_count; i++) {
        if (game->guesses[i] == letter) {
            return 1;
        }
    }
    return 0;
}
PsMoveResult ps_game_guess_letter(
    PsGame *game,
    uint32_t letter
) {
    if (!ps_game_valid(game)) {
        return PS_MOVE_INVALID;
    }
    if (game->state != PS_GAME_PLAYING) {
        return PS_MOVE_FINISHED;
    }
    letter = ps_to_lower(letter);
    if (!ps_is_letter(letter)) {
        return PS_MOVE_INVALID;
    }
    if (ps_game_has_guessed(game, letter)) {
        return PS_MOVE_REPEATED;
    }
    if (game->guess_count >= PS_GAME_MAX_GUESSES) {
        return PS_MOVE_INVALID;
    }
    game->guesses[game->guess_count++] = letter;
    ps_increment(&game->attempts);
    size_t count = ps_reveal(game, letter);
    if (count > 0) {
        return ps_check_state(
            game,
            PS_MOVE_CORRECT
        );
    }
    ps_increment(&game->errors);
    return ps_check_state(
        game,
        PS_MOVE_WRONG
    );
}
PsMoveResult ps_game_guess_word(
    PsGame *game,
    const char *word
) {
    if (!ps_game_valid(game)) {
        return PS_MOVE_INVALID;
    }
    if (game->state != PS_GAME_PLAYING) {
        return PS_MOVE_FINISHED;
    }
    if (!ps_word_validate(word)) {
        return PS_MOVE_INVALID;
    }
    size_t length = ps_utf8_length(word);
    if (length < 2 ||
        length > PS_GAME_MAX_LETTERS) {
        return PS_MOVE_INVALID;
    }
    ps_increment(&game->attempts);
    ps_increment(&game->word_attempts);
    int correct = length == game->length;
    if (correct) {
        const char *cursor = word;
        for (size_t i = 0; i < length; i++) {
            uint32_t cp;
            if (ps_utf8_decode(&cursor, &cp) != 1 ||
                ps_to_lower(cp) != game->secret[i]) {
                correct = 0;
                break;
            }
        }
    }
    if (correct) {
        for (size_t i = 0; i < game->length; i++) {
            game->revealed[i] = 1;
        }
        game->revealed_count = game->length;
        return ps_check_state(
            game,
            PS_MOVE_CORRECT
        );
    }
    ps_increment(&game->errors);
    return ps_check_state(
        game,
        PS_MOVE_WRONG
    );
}
PsMoveResult ps_game_hint(PsGame *game) {
    if (!ps_game_valid(game)) {
        return PS_MOVE_INVALID;
    }
    if (game->state != PS_GAME_PLAYING) {
        return PS_MOVE_FINISHED;
    }
    if (game->hints_used >= game->max_hints) {
        return PS_MOVE_NO_HINTS;
    }
    for (size_t i = 0; i < game->length; i++) {
        if (!game->revealed[i]) {
            uint32_t letter = game->secret[i];
            if (!ps_game_has_guessed(game, letter)) {
                if (game->guess_count >=
                    PS_GAME_MAX_GUESSES) {
                    return PS_MOVE_INVALID;
                }
                game->guesses[
                    game->guess_count++
                ] = letter;
            }
            ps_reveal(game, letter);
            game->hints_used++;
            return ps_check_state(
                game,
                PS_MOVE_HINT
            );
        }
    }
    return PS_MOVE_INVALID;
}
int ps_game_abandon(PsGame *game) {
    if (!ps_game_valid(game) ||
        game->state != PS_GAME_PLAYING) {
        return 0;
    }
    game->state = PS_GAME_ABANDONED;
    return 1;
}
int ps_game_mask(
    const PsGame *game,
    char *output,
    size_t capacity
) {
    if (!output || capacity == 0) {
        return 0;
    }
    output[0] = '\0';
    if (!ps_game_valid(game)) {
        return 0;
    }
    size_t used = 0;
    for (size_t i = 0; i < game->length; i++) {
        if (i > 0 &&
            !ps_append(
                output, capacity, &used, " "
            )) {
            goto failure;
        }
        if (game->revealed[i]) {
            char encoded[5];
            if (!ps_utf8_encode(
                game->secret[i], encoded
            ) ||
                !ps_append(
                    output, capacity, &used, encoded
                )) {
                goto failure;
            }
        } else {
            if (!ps_append(
                output, capacity, &used, "_"
            )) {
                goto failure;
            }
        }
    }
    return 1;
failure:
    output[0] = '\0';
    return 0;
}
int ps_game_description(
    const PsGame *game,
    char *output,
    size_t capacity
) {
    if (!output || capacity == 0) {
        return 0;
    }
    output[0] = '\0';
    if (!ps_game_valid(game)) {
        return 0;
    }
    size_t used = 0;
    char prefix[96];
    int written = snprintf(
        prefix,
        sizeof(prefix),
        "Palavra com %zu letras: ",
        game->length
    );
    if (written < 0 ||
        (size_t)written >= sizeof(prefix) ||
        !ps_append(
            output, capacity, &used, prefix
        )) {
        goto failure;
    }
    for (size_t i = 0; i < game->length; i++) {
        if (i > 0 &&
            !ps_append(
                output, capacity, &used, ", "
            )) {
            goto failure;
        }
        if (game->revealed[i]) {
            char encoded[5];
            if (!ps_utf8_encode(
                game->secret[i], encoded
            ) ||
                !ps_append(
                    output, capacity, &used, encoded
                )) {
                goto failure;
            }
        } else {
            if (!ps_append(
                output,
                capacity,
                &used,
                "oculta"
            )) {
                goto failure;
            }
        }
    }
    return 1;
failure:
    output[0] = '\0';
    return 0;
}
int ps_game_secret(
    const PsGame *game,
    char *output,
    size_t capacity
) {
    if (!output || capacity == 0) {
        return 0;
    }
    output[0] = '\0';
    if (!ps_game_valid(game) ||
        game->state == PS_GAME_PLAYING) {
        return 0;
    }
    size_t used = 0;
    for (size_t i = 0; i < game->length; i++) {
        char encoded[5];
        if (!ps_utf8_encode(
            game->secret[i], encoded
        ) ||
            !ps_append(
                output, capacity, &used, encoded
            )) {
            output[0] = '\0';
            return 0;
        }
    }
    return 1;
}
unsigned int ps_game_errors_remaining(
    const PsGame *game
) {
    if (!ps_game_valid(game)) {
        return 0;
    }
    if (game->training) {
        return UINT_MAX;
    }
    if (game->errors >= game->max_errors) {
        return 0;
    }
    return game->max_errors - game->errors;
}
unsigned int ps_game_hints_remaining(
    const PsGame *game
) {
    if (!ps_game_valid(game) ||
        game->hints_used >= game->max_hints) {
        return 0;
    }
    return game->max_hints - game->hints_used;
}