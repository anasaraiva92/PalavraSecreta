#include <string.h>
#include "training.h"
#include "input.h"
#include "round.h"
int ps_training_start(
    PsSoloSession *session,
    const PsDictionary *dictionary,
    const char *player,
    PsCategory category,
    PsUiDifficulty difficulty
)
{
    if (!session || !dictionary || !player) {
        return 0;
    }
    if (category < PS_CATEGORY_ALL ||
        category >= PS_CATEGORY_COUNT) {
        return 0;
    }
    if (strlen(player) >= PS_SOLO_NAME_CAPACITY ||
        !ps_validate_name(player)) {
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(difficulty, &config)) {
        return 0;
    }
    const PsDictionaryEntry *entry =
        ps_dictionary_random(
            dictionary,
            category,
            config.minimum,
            config.maximum
        );
    if (!entry) {
        return 0;
    }
    PsSoloSession temporary = {0};
    if (!ps_game_init(
            &temporary.game,
            entry->word,
            config.max_errors,
            (unsigned int)entry->length,
            1)) {
        return 0;
    }
    strcpy(temporary.player, player);
    temporary.category = category;
    temporary.difficulty = difficulty;
    *session = temporary;
    return 1;
}
int ps_training_prepare(
    FILE *input,
    FILE *output,
    const PsDictionary *dictionary,
    PsSoloSession *session
)
{
    if (!input || !output ||
        !dictionary || !session) {
        return 0;
    }
    char player[PS_SOLO_NAME_CAPACITY];
    int category;
    int difficulty;
    fprintf(output, "\nModo de treino\n");
    fprintf(
        output,
        "Podes praticar sem limite de erros.\n"
    );
    fprintf(
        output,
        "O treino não atribui pontuação competitiva.\n"
    );
    if (!ps_ui_read_name(
            input, output, player, sizeof(player))) {
        return 0;
    }
    ps_ui_category_menu(output);
    fprintf(
        output,
        "%d. Voltar ao menu principal\n",
        PS_CATEGORY_COUNT
    );
    if (!ps_ui_read_option(
            input,
            output,
            0,
            PS_CATEGORY_COUNT,
            &category)) {
        return 0;
    }
    if (category == PS_CATEGORY_COUNT) {
        fprintf(output, "Treino cancelado.\n");
        return 0;
    }
    ps_ui_difficulty_menu(output);
    if (!ps_ui_read_option(
            input, output, 0, 3, &difficulty)) {
        return 0;
    }
    if (difficulty == 0) {
        fprintf(output, "Treino cancelado.\n");
        return 0;
    }
    if (!ps_training_start(
            session,
            dictionary,
            player,
            (PsCategory)category,
            (PsUiDifficulty)difficulty)) {
        fprintf(
            output,
            "Não foi possível preparar o treino.\n"
        );
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(
            session->difficulty, &config)) {
        return 0;
    }
    fprintf(output, "\nTreino preparado.\n");
    fprintf(
        output,
        "Jogador: %s.\n",
        session->player
    );
    fprintf(
        output,
        "Categoria: %s.\n",
        ps_category_name(session->category)
    );
    fprintf(
        output,
        "Dificuldade: %s.\n",
        config.label
    );
    fprintf(
        output,
        "Comprimento da palavra: %zu letras.\n",
        session->game.length
    );
    fprintf(output, "Erros: sem limite.\n");
    fprintf(
        output,
        "Pistas disponíveis: %u.\n",
        ps_game_hints_remaining(&session->game)
    );
    return 1;
}
int ps_training_play(
    FILE *input,
    FILE *output,
    PsSoloSession *session,
    PsDisplay *display
)
{
    if (!input || !output ||
        !session || !display) {
        return 0;
    }
    if (!session->game.training ||
        session->game.state != PS_GAME_PLAYING) {
        return 0;
    }
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return 0;
    }
    fprintf(output, "\nSessão de treino\n");
    fprintf(
        output,
        "Jogador: %s.\n",
        session->player
    );
    fprintf(
        output,
        "Sem limite de erros e sem pontuação competitiva.\n"
    );
    int result = ps_round_play_display(
        input,
        output,
        &session->game,
        display
    );
    if (result) {
        fprintf(output, "\nTreino terminado.\n");
        fprintf(
            output,
            "Esta sessão não atribui pontos competitivos.\n"
        );
    }
    return result;
}