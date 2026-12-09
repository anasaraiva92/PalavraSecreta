#include "round.h"
#include "ui.h"
#include "style.h"
#include "input.h"
#include "unicode.h"
#include <stdarg.h>
#include <stdlib.h>
static void round_information(
    FILE *output,
    const char *format,
    ...
)
{
    va_list args;
    va_list copy;
    int length;
    char *text;
    if (!output || !format) return;
    va_start(args, format);
    va_copy(copy, args);
    vfprintf(output, format, args);
    va_end(args);
    length = vsnprintf(NULL, 0, format, copy);
    va_end(copy);
    if (length <= 0) return;
    text = malloc((size_t)length + 1);
    if (!text) return;
    va_start(args, format);
    vsnprintf(text, (size_t)length + 1, format, args);
    va_end(args);
    (void)ps_ui_information_add(output, text);
    free(text);
}
static void round_title(
    FILE *output,
    const char *text
)
{
    if (!output || !text) return;
    (void)ps_style_write(
        output,
        PS_STYLE_TITLE,
        text
    );
    (void)ps_ui_information_add(output, text);
}

void ps_round_menu(FILE *output)
{
    if (!output) return;
    fprintf(output, "\nOpções da partida\n");
    ps_ui_menu_begin(output, "Opções da partida. ");
    fprintf(output, "1. Tentar uma letra\n");
    ps_ui_menu_add(output, 1, "Tentar uma letra");
    fprintf(output, "2. Tentar a palavra completa\n");
    ps_ui_menu_add(output, 2, "Tentar a palavra completa");
    fprintf(output, "3. Pedir uma pista\n");
    ps_ui_menu_add(output, 3, "Pedir uma pista");
    fprintf(output, "4. Consultar o estado da partida\n");
    ps_ui_menu_add(output, 4, "Consultar o estado da partida");
    fprintf(output, "5. Consultar as letras tentadas\n");
    ps_ui_menu_add(output, 5, "Consultar as letras tentadas");
    fprintf(output, "6. Consultar as instruções\n");
    ps_ui_menu_add(output, 6, "Consultar as instruções");
    fprintf(output, "0. Abandonar a partida\n");
    ps_ui_menu_add(output, 0, "Abandonar a partida");
    ps_ui_menu_finish();
}
void ps_round_status(
    FILE *output,
    const PsGame *game
)
{
    if (!output || !game) return;
    round_title(output, "\nEstado da partida\n");
    round_information(
        output,
        "Comprimento da palavra: %zu letras.\n",
        game->length
    );
    for (size_t i = 0; i < game->length; i++) {
        if (game->revealed[i]) {
            char letter[5] = {0};
            if (ps_utf8_encode(game->secret[i], letter)) {
                round_information(
                    output,
                    "Posição %zu: letra %s.\n",
                    i + 1,
                    letter
                );
            }
        } else {
            round_information(
                output,
                "Posição %zu: letra oculta.\n",
                i + 1
            );
        }
    }
    round_information(
        output,
        "Letras descobertas: %zu de %zu.\n",
        game->revealed_count,
        game->length
    );
    round_information(
        output,
        "Erros cometidos: %u.\n",
        game->errors
    );
    if (game->training) {
        round_information(
            output,
            "Modo de treino: sem limite de erros.\n"
        );
    } else {
        round_information(
            output,
            "Erros restantes: %u.\n",
            ps_game_errors_remaining(game)
        );
    }
    round_information(
        output,
        "Pistas disponíveis: %u.\n",
        ps_game_hints_remaining(game)
    );
    round_information(
        output,
        "Tentativas realizadas: %u.\n",
        game->attempts
    );
    round_information(
        output,
        "Tentativas de palavra completa: %u.\n",
        game->word_attempts
    );
}
void ps_round_guesses(
    FILE *output,
    const PsGame *game
)
{
    if (!output || !game) return;
    round_title(output, "\nLetras tentadas\n");
    if (game->guess_count == 0) {
        round_information(output, "Ainda não tentaste nenhuma letra.\n");
        return;
    }
    for (size_t i = 0; i < game->guess_count; i++) {
        char letter[5] = {0};
        if (ps_utf8_encode(game->guesses[i], letter)) {
            round_information(
                output,
                "Letra %zu: %s.\n",
                i + 1,
                letter
            );
        }
    }
}
void ps_round_help(FILE *output)
{
    if (!output) return;
    round_title(output, "\nInstruções da partida\n");
    round_information(output, "Escolhe uma opção numérica.\n");
    round_information(output, "Carrega em Enter para confirmar.\n");
    round_information(output, "\n1. Tentar uma letra.\n");
    round_information(output, "Podes tentar uma letra de cada vez.\n");
    round_information(output, "Uma letra correta revela todas as suas ocorrências na palavra.\n");
    round_information(output, "Uma letra incorreta acrescenta um erro.\n");
    round_information(output, "As letras repetidas não contam como erro.\n");
    round_information(output, "Também não contam como nova tentativa.\n");
    round_information(output, "\n2. Tentar a palavra completa.\n");
    round_information(output, "Podes tentar descobrir a palavra completa.\n");
    round_information(output, "Escreve a palavra que pensas ser a palavra secreta.\n");
    round_information(output, "Uma resposta correta permite ganhar a partida.\n");
    round_information(output, "Uma resposta válida, mas incorreta, acrescenta um erro.\n");
    round_information(output, "\n3. Pedir uma pista.\n");
    round_information(output, "Uma pista ajuda a descobrir a palavra.\n");
    round_information(output, "Revela a primeira letra ainda oculta e todas as suas ocorrências.\n");
    round_information(output, "Uma pista não acrescenta erros nem tentativas.\n");
    round_information(output, "Cada pista utilizada reduz o número de pistas disponíveis.\n");
    round_information(output, "\n4. Consultar o estado da partida.\n");
    round_information(output, "Podes consultar o estado sem gastar tentativas.\n");
    round_information(output, "Consulta a palavra parcialmente descoberta, os erros, as tentativas e as pistas disponíveis.\n");
    round_information(output, "\n5. Consultar as letras tentadas.\n");
    round_information(output, "Podes consultar as letras já tentadas.\n");
    round_information(output, "A lista inclui as letras reveladas através de pistas.\n");
    round_information(output, "\n6. Consultar as instruções.\n");
    round_information(output, "Podes voltar a consultar estas instruções sempre que necessário.\n");
    round_information(output, "\n0. Abandonar a partida.\n");
    round_information(output, "A opção zero permite abandonar a partida.\n");
    round_information(output, "Para abandonar, escreve sim quando for pedida a confirmação.\n");
    round_information(output, "Para continuar a jogar, escreve não.\n");
    round_information(output, "\nConsultar informações não gasta tentativas nem altera o estado da partida.\n");
    round_information(output, "Fim das instruções da partida.\n");
}
static void round_feedback_styled(
    FILE *output,
    PsStyle style,
    const char *text
)
{
    if (!output || !text) return;
    (void)ps_style_write(output, style, text);
    (void)ps_ui_information_add(output, text);
}

void ps_round_feedback(
    FILE *output,
    PsMoveResult result
)
{
    if (!output) return;
    switch (result) {
        case PS_MOVE_CORRECT:
            round_feedback_styled(output, PS_STYLE_SUCCESS, "Resposta correta.\n");
            break;
        case PS_MOVE_WRONG:
            round_feedback_styled(output, PS_STYLE_ERROR, "Resposta incorreta.\n");
            break;
        case PS_MOVE_REPEATED:
            round_feedback_styled(output, PS_STYLE_WARNING, "Já tentaste essa letra.\n");
            break;
        case PS_MOVE_WON:
            round_feedback_styled(output, PS_STYLE_SUCCESS, "Resposta correta. Descobriste a palavra!\n");
            break;
        case PS_MOVE_LOST:
            round_feedback_styled(output, PS_STYLE_ERROR, "Resposta incorreta. Esgotaste os erros permitidos.\n");
            break;
        case PS_MOVE_HINT:
            round_feedback_styled(output, PS_STYLE_SUCCESS, "Pista utilizada com sucesso.\n");
            break;
        case PS_MOVE_NO_HINTS:
            round_feedback_styled(output, PS_STYLE_WARNING, "Não tens mais pistas disponíveis.\n");
            break;
        case PS_MOVE_FINISHED:
            round_feedback_styled(output, PS_STYLE_WARNING, "A partida já terminou.\n");
            break;
        case PS_MOVE_INVALID:
        default:
            round_feedback_styled(output, PS_STYLE_WARNING, "Entrada inválida.\n");
            break;
    }
}
static int read_value(
    FILE *input,
    FILE *output,
    const char *prompt,
    char *buffer,
    size_t capacity
)
{
    for (;;) {
        fprintf(output, "%s", prompt);
        fflush(output);
        PsInputResult result = ps_read_line(
            input, buffer, capacity
        );
        if (result == PS_INPUT_EOF ||
            result == PS_INPUT_ERROR) {
            return 0;
        }
        if (result == PS_INPUT_OK) {
            ps_trim(buffer);
            return 1;
        }
        fprintf(
            output,
            "Entrada inválida ou demasiado longa.\n"
        );
    }
}
static int confirm_abandon(
    FILE *input,
    FILE *output
)
{
    char buffer[32];
    int answer;
    for (;;) {
        if (!read_value(
                input,
                output,
                "Confirmas o abandono? Escreve sim ou não: ",
                buffer,
                sizeof(buffer))) {
            return -1;
        }
        if (ps_parse_yes_no(buffer, &answer)) {
            return answer ? 1 : 0;
        }
        fprintf(
            output,
            "Resposta inválida. Escreve sim ou não.\n"
        );
    }
}
static void show_final(
    FILE *output,
    const PsGame *game
)
{
    if (!output || !game) return;
    if (game->state != PS_GAME_WON &&
        game->state != PS_GAME_LOST &&
        game->state != PS_GAME_ABANDONED) {
        return;
    }
    char secret[PS_GAME_MAX_WORD_BYTES];
    round_title(output, "\nResultado da partida\n");
    switch (game->state) {
        case PS_GAME_WON:
            round_feedback_styled(output, PS_STYLE_SUCCESS, "Vitória! Parabéns!\n");
            break;
        case PS_GAME_LOST:
            round_feedback_styled(output, PS_STYLE_ERROR, "Derrota. Fim da partida.\n");
            break;
        case PS_GAME_ABANDONED:
            round_feedback_styled(output, PS_STYLE_WARNING, "Partida abandonada.\n");
            break;
        default:
            return;
    }
    if (ps_game_secret(
            game, secret, sizeof(secret))) {
        round_information(
            output,
            "A palavra secreta era: %s.\n",
            secret
        );
    }
    char errors_message[64];
    int errors_length = snprintf(
        errors_message,
        sizeof(errors_message),
        "Erros cometidos: %u.\n",
        game->errors
    );
    if (errors_length >= 0 &&
        (size_t)errors_length < sizeof(errors_message)) {
        round_feedback_styled(
            output,
            game->errors == 0
                ? PS_STYLE_SUCCESS
                : PS_STYLE_WARNING,
            errors_message
        );
    } else {
        round_information(
            output,
            "Erros cometidos: %u.\n",
            game->errors
        );
    }
    round_information(
        output,
        "Tentativas realizadas: %u.\n",
        game->attempts
    );
    round_information(
        output,
        "Pistas utilizadas: %u.\n",
        game->hints_used
    );
    fflush(output);
}
void ps_round_menu_display(FILE *output)
{
    if (!output) return;
    fprintf(output, "\nOpções da partida\n");
    ps_ui_menu_begin(output, "Opções da partida. ");
    fprintf(output, "1. Tentar uma letra\n");
    ps_ui_menu_add(output, 1, "Tentar uma letra");
    fprintf(output, "2. Tentar a palavra completa\n");
    ps_ui_menu_add(output, 2, "Tentar a palavra completa");
    fprintf(output, "3. Pedir uma pista\n");
    ps_ui_menu_add(output, 3, "Pedir uma pista");
    fprintf(output, "4. Consultar o estado da partida\n");
    ps_ui_menu_add(output, 4, "Consultar o estado da partida");
    fprintf(output, "5. Consultar as letras tentadas\n");
    ps_ui_menu_add(output, 5, "Consultar as letras tentadas");
    fprintf(output, "6. Consultar as instruções\n");
    ps_ui_menu_add(output, 6, "Consultar as instruções");
    fprintf(output, "7. Alterar o modo de apresentação\n");
    ps_ui_menu_add(output, 7, "Alterar o modo de apresentação");
    fprintf(output, "0. Abandonar a partida\n");
    ps_ui_menu_add(output, 0, "Abandonar a partida");
    ps_ui_menu_finish();
}
static void render_round(
    FILE *output,
    const PsGame *game,
    const PsDisplay *display
)
{
    if (display) {
        ps_display_game(output, display, game);
    } else {
        ps_round_status(output, game);
    }
}
static int round_play_internal(
    FILE *input,
    FILE *output,
    PsGame *game,
    PsDisplay *display
)
{
    if (!input || !output || !game) {
        return 0;
    }
    if (game->state != PS_GAME_PLAYING) {
        return 0;
    }
    ps_ui_information_clear();
    round_title(output, "\nInício da partida.\n");
    render_round(output, game, display);
    while (game->state == PS_GAME_PLAYING) {
        int option;
        if (display) {
            ps_round_menu_display(output);
        } else {
            ps_round_menu(output);
        }
        if (!ps_ui_read_option(
                input, output, 0, display ? 7 : 6, &option)) {
            ps_game_abandon(game);
            break;
        }
        if (option == 0) {
            int answer = confirm_abandon(
                input, output
            );
            if (answer != 0) {
                ps_game_abandon(game);
            } else {
                round_information(
                    output,
                    "Abandono cancelado. A partida continua.\n"
                );
            }
        } else if (option == 1) {
            char buffer[128];
            uint32_t letter;
            if (!read_value(
                    input,
                    output,
                    "Introduz uma letra: ",
                    buffer,
                    sizeof(buffer))) {
                ps_game_abandon(game);
                break;
            }
            if (!ps_parse_letter(buffer, &letter)) {
                ps_round_feedback(
                    output, PS_MOVE_INVALID
                );
                continue;
            }
            PsMoveResult result =
                ps_game_guess_letter(game, letter);
            ps_round_feedback(output, result);
            if (game->state == PS_GAME_PLAYING) {
                render_round(output, game, display);
            }
        } else if (option == 2) {
            char word[PS_GAME_MAX_WORD_BYTES];
            if (!read_value(
                    input,
                    output,
                    "Introduz a palavra completa: ",
                    word,
                    sizeof(word))) {
                ps_game_abandon(game);
                break;
            }
            PsMoveResult result =
                ps_game_guess_word(game, word);
            ps_round_feedback(output, result);
            if (game->state == PS_GAME_PLAYING) {
                render_round(output, game, display);
            }
        } else if (option == 3) {
            PsMoveResult result = ps_game_hint(game);
            ps_round_feedback(output, result);
            if (game->state == PS_GAME_PLAYING) {
                render_round(output, game, display);
            }
        } else if (option == 4) {
            render_round(output, game, display);
        } else if (option == 5) {
            ps_round_guesses(output, game);
        } else if (option == 6) {
            ps_round_help(output);
            if (display) {
                round_information(
                    output,
                    "A opção sete altera a apresentação.\n"
                );
            }
        } else if (option == 7 && display) {
            ps_display_configure(input, output, display);
            render_round(output, game, display);
        }
    }
    if (display) {
        render_round(output, game, display);
    }
    show_final(output, game);
    return 1;
}
int ps_round_play(
    FILE *input,
    FILE *output,
    PsGame *game
)
{
    return round_play_internal(
        input, output, game, NULL
    );
}
int ps_round_play_display(
    FILE *input,
    FILE *output,
    PsGame *game,
    PsDisplay *display
)
{
    if (!display) return 0;
    if (!ps_display_is_visual(display) &&
        !ps_display_is_accessible(display)) {
        return 0;
    }
    return round_play_internal(
        input, output, game, display
    );
}