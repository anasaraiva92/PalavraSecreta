#include "display.h"
#include "hangman.h"
#include "wordview.h"
#include "ui.h"
#include "style.h"
#include "accessibility.h"
#include "unicode.h"
static void display_information(
    FILE *output,
    const PsGame *game
)
{
    char message[256];
    if (!output || !game) return;
    if (game->length == 0 ||
        game->length > PS_GAME_MAX_LETTERS) {
        return;
    }
    (void)ps_ui_information_add(
        output,
        "Estado da partida. "
    );
    (void)snprintf(
        message,
        sizeof(message),
        "Comprimento da palavra: %zu letras. ",
        game->length
    );
    (void)ps_ui_information_add(output, message);
    for (size_t i = 0; i < game->length; i++) {
        if (game->revealed[i]) {
            char letter[5] = {0};
            if (ps_utf8_encode(game->secret[i], letter)) {
                (void)snprintf(
                    message,
                    sizeof(message),
                    "Posição %zu: letra %s. ",
                    i + 1,
                    letter
                );
                (void)ps_ui_information_add(
                    output,
                    message
                );
            }
        } else {
            (void)snprintf(
                message,
                sizeof(message),
                "Posição %zu: letra oculta. ",
                i + 1
            );
            (void)ps_ui_information_add(
                output,
                message
            );
        }
    }
    (void)snprintf(
        message,
        sizeof(message),
        "Letras descobertas: %zu de %zu. ",
        game->revealed_count,
        game->length
    );
    (void)ps_ui_information_add(output, message);
    (void)snprintf(
        message,
        sizeof(message),
        "Erros cometidos: %u. ",
        game->errors
    );
    (void)ps_ui_information_add(output, message);
    if (game->training) {
        (void)ps_ui_information_add(
            output,
            "Modo de treino: sem limite de erros. "
        );
    } else {
        (void)snprintf(
            message,
            sizeof(message),
            "Erros restantes: %u. ",
            ps_game_errors_remaining(game)
        );
        (void)ps_ui_information_add(output, message);
    }
    (void)snprintf(
        message,
        sizeof(message),
        "Pistas disponíveis: %u. ",
        ps_game_hints_remaining(game)
    );
    (void)ps_ui_information_add(output, message);
    (void)snprintf(
        message,
        sizeof(message),
        "Tentativas realizadas: %u. ",
        game->attempts
    );
    (void)ps_ui_information_add(output, message);
    (void)snprintf(
        message,
        sizeof(message),
        "Tentativas de palavra completa: %u. ",
        game->word_attempts
    );
    (void)ps_ui_information_add(output, message);
}
void ps_display_init(
    PsDisplay *display
)
{
    if (!display) return;
    display->mode = PS_DISPLAY_COMBINED;
}
int ps_display_set_mode(
    PsDisplay *display,
    PsDisplayMode mode
)
{
    if (!display) return 0;
    if (mode != PS_DISPLAY_VISUAL &&
        mode != PS_DISPLAY_ACCESSIBLE &&
        mode != PS_DISPLAY_COMBINED) {
        return 0;
    }
    display->mode = mode;
    return 1;
}
const char *ps_display_name(
    PsDisplayMode mode
)
{
    switch (mode) {
        case PS_DISPLAY_VISUAL:
            return "Visual";
        case PS_DISPLAY_ACCESSIBLE:
            return "Acessível";
        case PS_DISPLAY_COMBINED:
            return "Combinado";
        default:
            return "Desconhecido";
    }
}
int ps_display_is_visual(
    const PsDisplay *display
)
{
    if (!display) return 0;
    return display->mode == PS_DISPLAY_VISUAL ||
           display->mode == PS_DISPLAY_COMBINED;
}
int ps_display_is_accessible(
    const PsDisplay *display
)
{
    if (!display) return 0;
    return display->mode == PS_DISPLAY_ACCESSIBLE ||
           display->mode == PS_DISPLAY_COMBINED;
}
void ps_display_menu(
    FILE *output,
    const PsDisplay *display
)
{
    char title[256];
    if (!output || !display) return;
    ps_style_write(
        output,
        PS_STYLE_TITLE,
        "\nConfiguração da apresentação\n"
    );
    ps_style_printf(
        output,
        PS_STYLE_TITLE,
        "Modo atual: %s\n\n",
        ps_display_name(display->mode)
    );
    (void)snprintf(
        title,
        sizeof(title),
        "Configuração da apresentação. "
        "Modo atual: %s. ",
        ps_display_name(display->mode)
    );
    ps_ui_menu_begin(output, title);
    fprintf(output, "1. Modo visual\n");
    ps_ui_menu_add(output, 1, "Modo visual");
    fprintf(output, "2. Modo acessível\n");
    ps_ui_menu_add(output, 2, "Modo acessível");
    fprintf(output, "3. Modo combinado\n");
    ps_ui_menu_add(output, 3, "Modo combinado");
    fprintf(output, "0. Voltar\n");
    ps_ui_menu_add(output, 0, "Voltar");
    if (output == stdout && ps_accessibility_available()) {
        fprintf(output, "R. Repetir menu\n");
    }
    ps_ui_menu_finish();
}
int ps_display_configure(
    FILE *input,
    FILE *output,
    PsDisplay *display
)
{
    int option;
    char message[256];
    if (!input || !output || !display) {
        return 0;
    }
    ps_display_menu(output, display);
    if (!ps_ui_read_option(
            input, output, 0, 3, &option)) {
        return 0;
    }
    if (option == 0) {
        fprintf(
            output,
            "Configuração mantida.\n"
        );
        (void)snprintf(
            message,
            sizeof(message),
            "Configuração mantida. "
            "Modo atual: %s. ",
            ps_display_name(display->mode)
        );
        (void)ps_ui_information_add(
            output,
            message
        );
        return 0;
    }
    if (!ps_display_set_mode(
            display, (PsDisplayMode)option)) {
        return 0;
    }
    fprintf(
        output,
        "Modo de apresentação selecionado: %s.\n",
        ps_display_name(display->mode)
    );
    (void)snprintf(
        message,
        sizeof(message),
        "Modo de apresentação selecionado: %s. ",
        ps_display_name(display->mode)
    );
    (void)ps_ui_information_add(
        output,
        message
    );
    return 1;
}

void ps_display_game(
    FILE *output,
    const PsDisplay *display,
    const PsGame *game
)
{
    if (!output || !display || !game) {
        return;
    }
    if (game->length == 0 ||
        game->length > PS_GAME_MAX_LETTERS) {
        return;
    }
    int visual = ps_display_is_visual(display);
    int accessible = ps_display_is_accessible(display);
    if (!visual && !accessible) {
        return;
    }
    ps_style_write(output, PS_STYLE_TITLE, "\nEstado da partida\n");
    ps_hangman_show(
        output,
        game->errors,
        game->max_errors,
        game->training,
        visual,
        accessible
    );
    ps_wordview_show(
        output,
        game,
        visual,
        accessible
    );
    unsigned int hints_remaining =
        ps_game_hints_remaining(game);
    ps_style_printf(
        output,
        hints_remaining > 0
            ? PS_STYLE_SUCCESS
            : PS_STYLE_WARNING,
        "Pistas disponíveis: %u.\n",
        hints_remaining
    );
    fprintf(
        output,
        "Tentativas realizadas: %u.\n",
        game->attempts
    );
    fprintf(
        output,
        "Tentativas de palavra completa: %u.\n",
        game->word_attempts
    );
    if (accessible) {
        display_information(output, game);
    }
    fflush(output);
}