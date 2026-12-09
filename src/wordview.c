#include "wordview.h"
#include "style.h"
#include "unicode.h"
#define PS_WORDVIEW_COLUMNS 12
static int valid_game(const PsGame *game)
{
    return game &&
           game->length > 0 &&
           game->length <= PS_GAME_MAX_LETTERS;
}
void ps_wordview_visual(
    FILE *output,
    const PsGame *game
)
{
    if (!output || !valid_game(game)) {
        return;
    }
    ps_style_write(output, PS_STYLE_TITLE, "\nPalavra secreta:\n");
    for (size_t i = 0; i < game->length; i++) {
        if (game->revealed[i]) {
            char letter[5] = {0};
            if (ps_utf8_encode(
                    game->secret[i], letter)) {
                ps_style_printf(output, PS_STYLE_SUCCESS, "[%s]", letter);
            } else {
                ps_style_write(output, PS_STYLE_WARNING, "[?]");
            }
        } else {
            ps_style_write(output, PS_STYLE_NORMAL, "[_]");
        }
        if ((i + 1) % PS_WORDVIEW_COLUMNS == 0 ||
            i + 1 == game->length) {
            fprintf(output, "\n");
        } else {
            fprintf(output, " ");
        }
    }
    fprintf(
        output,
        "Letras descobertas: %zu de %zu.\n",
        game->revealed_count,
        game->length
    );
}
void ps_wordview_accessible(
    FILE *output,
    const PsGame *game
)
{
    if (!output || !valid_game(game)) {
        return;
    }
    ps_style_write(output, PS_STYLE_TITLE, "\nDescrição da palavra:\n");
    fprintf(
        output,
        "A palavra tem %zu letras.\n",
        game->length
    );
    for (size_t i = 0; i < game->length; i++) {
        if (game->revealed[i]) {
            char letter[5] = {0};
            if (ps_utf8_encode(
                    game->secret[i], letter)) {
                fprintf(
                    output,
                    "Posição %zu: letra %s.\n",
                    i + 1,
                    letter
                );
            } else {
                fprintf(
                    output,
                    "Posição %zu: letra indisponível.\n",
                    i + 1
                );
            }
        } else {
            fprintf(
                output,
                "Posição %zu: letra oculta.\n",
                i + 1
            );
        }
    }
    fprintf(
        output,
        "Letras descobertas: %zu de %zu.\n",
        game->revealed_count,
        game->length
    );
}
void ps_wordview_show(
    FILE *output,
    const PsGame *game,
    int visual,
    int accessible
)
{
    if (!output || !valid_game(game)) {
        return;
    }
    if (visual) {
        ps_wordview_visual(output, game);
    }
    if (accessible) {
        ps_wordview_accessible(output, game);
    }
}