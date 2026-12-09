
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "display.h"
static int passed = 0;
static int failed = 0;
static void check(int condition, const char *name)
{
    if (condition) {
        printf("PASS: %s\n", name);
        passed++;
    } else {
        printf("FAIL: %s\n", name);
        failed++;
    }
}
static FILE *new_stream(void)
{
    FILE *stream = tmpfile();
    if (!stream) {
        exit(EXIT_FAILURE);
    }
    return stream;
}
static void capture(
    FILE *stream,
    char *buffer,
    size_t capacity
)
{
    fflush(stream);
    rewind(stream);
    size_t n = fread(
        buffer, 1, capacity - 1, stream
    );
    buffer[n] = '\0';
}
static int configure(
    PsDisplay *display,
    const char *commands,
    char *buffer,
    size_t capacity
)
{
    FILE *input = new_stream();
    FILE *output = new_stream();
    fputs(commands, input);
    rewind(input);
    int result = ps_display_configure(
        input, output, display
    );
    capture(output, buffer, capacity);
    fclose(input);
    fclose(output);
    return result;
}
static void render(
    const PsDisplay *display,
    const PsGame *game,
    char *buffer,
    size_t capacity
)
{
    FILE *output = new_stream();
    ps_display_game(output, display, game);
    capture(output, buffer, capacity);
    fclose(output);
}
int main(void)
{
    PsDisplay display;
    PsGame game;
    char buffer[32768];
    ps_display_init(&display);
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Modo combinado predefinido"
    );
    check(
        ps_display_is_visual(&display),
        "Combinado ativa componente visual"
    );
    check(
        ps_display_is_accessible(&display),
        "Combinado ativa componente acessivel"
    );
    check(
        ps_display_set_mode(&display, PS_DISPLAY_VISUAL),
        "Selecionar modo visual"
    );
    check(
        ps_display_is_visual(&display),
        "Modo visual ativo"
    );
    check(
        !ps_display_is_accessible(&display),
        "Modo visual sem descricao detalhada"
    );
    check(
        ps_display_set_mode(&display, PS_DISPLAY_ACCESSIBLE),
        "Selecionar modo acessivel"
    );
    check(
        !ps_display_is_visual(&display),
        "Modo acessivel desativa desenho"
    );
    check(
        ps_display_is_accessible(&display),
        "Modo acessivel ativa descricao"
    );
    check(
        !ps_display_set_mode(&display, (PsDisplayMode)99),
        "Rejeitar modo invalido"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Modo preservado apos entrada invalida"
    );
    check(
        !ps_display_set_mode(NULL, PS_DISPLAY_VISUAL),
        "Rejeitar configuracao nula"
    );
    check(
        !ps_display_is_visual(NULL),
        "Tratar modo visual nulo"
    );
    check(
        !ps_display_is_accessible(NULL),
        "Tratar modo acessivel nulo"
    );
    check(
        strcmp(ps_display_name(PS_DISPLAY_VISUAL), "Visual") == 0,
        "Nome do modo visual"
    );
    check(
        strcmp(ps_display_name(PS_DISPLAY_ACCESSIBLE), "Acessível") == 0,
        "Nome do modo acessivel"
    );
    check(
        strcmp(ps_display_name(PS_DISPLAY_COMBINED), "Combinado") == 0,
        "Nome do modo combinado"
    );
    check(
        strcmp(ps_display_name((PsDisplayMode)99), "Desconhecido") == 0,
        "Nome de modo invalido"
    );
    FILE *output = new_stream();
    ps_display_menu(output, &display);
    capture(output, buffer, sizeof(buffer));
    check(
        strstr(buffer, "Modo atual: Acessível") != NULL,
        "Menu apresenta modo atual"
    );
    check(
        strstr(buffer, "1. Modo visual") != NULL,
        "Menu opcao visual"
    );
    check(
        strstr(buffer, "2. Modo acessível") != NULL,
        "Menu opcao acessivel"
    );
    check(
        strstr(buffer, "3. Modo combinado") != NULL,
        "Menu opcao combinada"
    );
    check(
        strstr(buffer, "0. Voltar") != NULL,
        "Menu permite voltar"
    );
    fclose(output);
    check(
        configure(&display, "1\n", buffer, sizeof(buffer)),
        "Configurar modo visual pelo menu"
    );
    check(
        display.mode == PS_DISPLAY_VISUAL,
        "Modo visual selecionado"
    );
    check(
        configure(&display, "2\n", buffer, sizeof(buffer)),
        "Configurar modo acessivel pelo menu"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Modo acessivel selecionado"
    );
    check(
        configure(&display, "3\n", buffer, sizeof(buffer)),
        "Configurar modo combinado pelo menu"
    );
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Modo combinado selecionado"
    );
    check(
        !configure(&display, "0\n", buffer, sizeof(buffer)),
        "Cancelar configuracao"
    );
    check(
        display.mode == PS_DISPLAY_COMBINED,
        "Cancelar preserva modo atual"
    );
    check(
        configure(&display, "99\n2\n", buffer, sizeof(buffer)),
        "Recuperar de opcao invalida"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Selecionar opcao corrigida"
    );
    check(
        !configure(&display, "", buffer, sizeof(buffer)),
        "Tratar fim de entrada"
    );
    check(
        display.mode == PS_DISPLAY_ACCESSIBLE,
        "Fim de entrada preserva modo"
    );
    if (!ps_game_init(&game, "coração", 6, 2, 0)) {
        return EXIT_FAILURE;
    }
    ps_game_guess_letter(&game, 'c');
    ps_game_guess_letter(&game, 0x00E3);
    ps_game_guess_letter(&game, 'x');
    ps_game_guess_letter(&game, 'z');
    unsigned int original_errors = game.errors;
    unsigned int original_attempts = game.attempts;
    unsigned int original_hints = game.hints_used;
    size_t original_revealed = game.revealed_count;
    PsGameState original_state = game.state;
    ps_display_set_mode(&display, PS_DISPLAY_VISUAL);
    render(&display, &game, buffer, sizeof(buffer));
    check(
        strstr(buffer, "+-------+") != NULL,
        "Visual apresenta forca"
    );
    check(
        strstr(buffer, "[c]") != NULL,
        "Visual apresenta letras"
    );
    check(
        strstr(buffer, "[ã]") != NULL,
        "Visual apresenta caracteres portugueses"
    );
    check(
        strstr(buffer, "Descrição do boneco") == NULL,
        "Visual omite descricao do boneco"
    );
    check(
        strstr(buffer, "Descrição da palavra") == NULL,
        "Visual omite descricao das posicoes"
    );
    check(
        strstr(buffer, "Erros restantes: 4") != NULL,
        "Visual apresenta erros restantes"
    );
    check(
        strstr(buffer, "Pistas disponíveis: 2") != NULL,
        "Visual apresenta pistas"
    );
    check(
        strstr(buffer, "coração") == NULL,
        "Visual protege palavra secreta"
    );
    ps_display_set_mode(&display, PS_DISPLAY_ACCESSIBLE);
    render(&display, &game, buffer, sizeof(buffer));
    check(
        strstr(buffer, "+-------+") == NULL,
        "Acessivel nao apresenta desenho"
    );
    check(
        strstr(buffer, "[_]") == NULL,
        "Acessivel nao apresenta caixas"
    );
    check(
        strstr(buffer, "Cabeça desenhada.") != NULL,
        "Acessivel descreve cabeca"
    );
    check(
        strstr(buffer, "Tronco desenhado.") != NULL,
        "Acessivel descreve tronco"
    );
    check(
        strstr(buffer, "Posição 1: letra c.") != NULL,
        "Acessivel descreve primeira letra"
    );
    check(
        strstr(buffer, "Posição 6: letra ã.") != NULL,
        "Acessivel descreve letra acentuada"
    );
    check(
        strstr(buffer, "Erros restantes: 4") != NULL,
        "Acessivel apresenta erros restantes"
    );
    check(
        strstr(buffer, "Pistas disponíveis: 2") != NULL,
        "Acessivel apresenta pistas"
    );
    check(
        strstr(buffer, "coração") == NULL,
        "Acessivel protege palavra secreta"
    );
    ps_display_set_mode(&display, PS_DISPLAY_COMBINED);
    render(&display, &game, buffer, sizeof(buffer));
    check(
        strstr(buffer, "+-------+") != NULL,
        "Combinado apresenta forca"
    );
    check(
        strstr(buffer, "[c]") != NULL,
        "Combinado apresenta caixas de letras"
    );
    check(
        strstr(buffer, "Descrição do boneco") != NULL,
        "Combinado descreve boneco"
    );
    check(
        strstr(buffer, "Descrição da palavra") != NULL,
        "Combinado descreve palavra"
    );
    check(
        strstr(buffer, "Tentativas realizadas:") != NULL,
        "Combinado apresenta tentativas"
    );
    check(
        strchr(buffer, '\x1b') == NULL,
        "Apresentacao sem dependencia de ANSI"
    );
    check(
        game.errors == original_errors &&
        game.attempts == original_attempts &&
        game.hints_used == original_hints &&
        game.revealed_count == original_revealed &&
        game.state == original_state,
        "Alterar apresentacao nao modifica partida"
    );
    if (!ps_game_init(&game, "casa", 5, 3, 1)) {
        return EXIT_FAILURE;
    }
    ps_game_guess_letter(&game, 'x');
    render(&display, &game, buffer, sizeof(buffer));
    check(
        strstr(buffer, "sem limite") != NULL,
        "Apresentacao suporta modo de treino"
    );
    check(
        strstr(buffer, "Erros restantes:") == NULL,
        "Treino nao apresenta limite de erros"
    );
    render(&display, NULL, buffer, sizeof(buffer));
    check(
        strlen(buffer) == 0,
        "Tratar jogo nulo"
    );
    render(NULL, &game, buffer, sizeof(buffer));
    check(
        strlen(buffer) == 0,
        "Tratar configuracao nula"
    );
    ps_display_game(NULL, &display, &game);
    check(1, "Tratar saida nula sem falha");
    printf("\n===== DEMONSTRACAO DOS TRES MODOS =====\n");
    if (!ps_game_init(&game, "coração", 6, 2, 0)) {
        return EXIT_FAILURE;
    }
    ps_game_guess_letter(&game, 'c');
    ps_game_guess_letter(&game, 'r');
    ps_game_guess_letter(&game, 0x00E3);
    ps_game_guess_letter(&game, 'x');
    ps_game_guess_letter(&game, 'z');
    ps_game_guess_letter(&game, 'b');
    for (int mode = 1; mode <= 3; mode++) {
        ps_display_set_mode(
            &display, (PsDisplayMode)mode
        );
        printf(
            "\n--- Modo %s ---\n",
            ps_display_name(display.mode)
        );
        ps_display_game(
            stdout, &display, &game
        );
    }
    printf("\n===== RESULTADOS DISPLAY =====\n");
    printf("Aprovados: %d\n", passed);
    printf("Reprovados: %d\n", failed);
    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}