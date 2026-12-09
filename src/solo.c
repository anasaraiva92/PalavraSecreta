#include "solo.h"
#include "input.h"
#include <string.h>
int ps_solo_difficulty(
    PsUiDifficulty difficulty,
    PsSoloDifficulty *config
)
{
    if (!config) return 0;
    switch (difficulty) {
        case PS_UI_EASY:
            *config = (PsSoloDifficulty){
                4, 6, 5, 3, "Fácil"
            };
            return 1;
        case PS_UI_MEDIUM:
            *config = (PsSoloDifficulty){
                7, 9, 6, 2, "Médio"
            };
            return 1;
        case PS_UI_HARD:
            *config = (PsSoloDifficulty){
                10, 64, 7, 1, "Difícil"
            };
            return 1;
        default:
            return 0;
    }
}
int ps_solo_start(
    PsSoloSession *session,
    const PsDictionary *dictionary,
    const char *player,
    PsCategory category,
    PsUiDifficulty difficulty
)
{
    PsSoloDifficulty config;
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
    if (!entry) return 0;
    PsSoloSession temporary = {0};
    if (!ps_game_init(
            &temporary.game,
            entry->word,
            config.max_errors,
            config.max_hints,
            0)) {
        return 0;
    }
    strcpy(temporary.player, player);
    temporary.category = category;
    temporary.difficulty = difficulty;
    *session = temporary;
    return 1;
}
int ps_solo_prepare(
    FILE *input,
    FILE *output,
    const PsDictionary *dictionary,
    PsSoloSession *session
)
{
    char player[PS_SOLO_NAME_CAPACITY];
    int category;
    int difficulty;
    if (!input || !output ||
        !dictionary || !session) {
        return 0;
    }
    fprintf(output, "\nModo individual\n");
    if (!ps_ui_read_name(
            input, output, player, sizeof(player))) {
        return 0;
    }
    ps_ui_category_menu(output);
    fprintf(output, "13. Voltar ao menu principal\n");
    if (!ps_ui_read_option(
            input,
            output,
            0,
            PS_CATEGORY_COUNT,
            &category)) {
        return 0;
    }
    if (category == PS_CATEGORY_COUNT) {
        fprintf(output, "Preparação cancelada.\n");
        return 0;
    }
    ps_ui_difficulty_menu(output);
    if (!ps_ui_read_option(
            input, output, 0, 3, &difficulty)) {
        return 0;
    }
    if (difficulty == 0) {
        fprintf(output, "Preparação cancelada.\n");
        return 0;
    }
    if (!ps_solo_start(
            session,
            dictionary,
            player,
            (PsCategory)category,
            (PsUiDifficulty)difficulty)) {
        fprintf(
            output,
            "Não foi possível preparar a partida.\n"
        );
        return 0;
    }
    PsSoloDifficulty config;
    if (!ps_solo_difficulty(
            session->difficulty, &config)) {
        return 0;
    }
    fprintf(output, "\nPartida preparada.\n");
    fprintf(output, "Jogador: %s\n", session->player);
    fprintf(
        output,
        "Categoria: %s\n",
        ps_category_name(session->category)
    );
    fprintf(output, "Dificuldade: %s\n", config.label);
    fprintf(
        output,
        "Comprimento da palavra: %zu letras.\n",
        session->game.length
    );
    fprintf(
        output,
        "Erros permitidos: %u\n",
        config.max_errors
    );
    fprintf(
        output,
        "Pistas disponíveis: %u\n",
        config.max_hints
    );
    return 1;
}